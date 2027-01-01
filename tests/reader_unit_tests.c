/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file reader_unit_tests.c
 * @brief The tests of the reader, which takes a text piece by piece.
 */

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <allocator_counter_failures.h>
#include <prng.h>
#include <test.h>
#include "../include/str_number.h"
#include "../include/str_reader.h"
#include "../include/str_status_codes.h"
#include "reader_unit_tests.h"

/**
 * Room for the name of a check: a few words, and two texts of a test.
 */
#define NAME_SIZE 256

/**
 * Room for a piece that a reader gives, and for each text of these tests.
 */
#define TEXT_SIZE 64

/**
 * The value that stands in the caller's variable before each call. A refusal must leave
 * it there.
 */
#define UNTOUCHED 4711.25

/**
 * The number of random texts, and the length of the longest one.
 */
#define RANDOM_TEXT_COUNT 20000
#define RANDOM_TEXT_LENGTH 24

/**
 * The start of the random numbers. It draws the same texts in every run.
 */
#define RANDOM_SEED 1

/**
 * The functions that take a piece.
 */
enum taker {
  TAKE_BETWEEN,
  TAKE_CHARACTERS,
  TAKE_TEXT,
  TAKE_DOUBLE,
};

/**
 * One call of a function that takes a piece. Each function looks only at its own
 * arguments here.
 */
struct take_call {

  /**
   * The function.
   *
   * @var enum taker taker.
   */
  enum taker taker;

  /**
   * The marks around the part, for TAKE_BETWEEN.
   *
   * @var char first_mark.
   */
  char first_mark;

  /**
   * The mark behind the part.
   *
   * @var char last_mark.
   */
  char last_mark;

  /**
   * The number of characters, for TAKE_CHARACTERS.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * The text that has to come, for TAKE_TEXT.
   *
   * @var const char *wanted.
   */
  const char *wanted;
};

/**
 * One call, and what has to come out.
 */
struct take_case {

  /**
   * What the case is about.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text that is read.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The call.
   *
   * @var struct take_call call.
   */
  struct take_call call;

  /**
   * What the call takes; a number as st_write_short_double() writes it. NULL when the
   * call is refused.
   *
   * @var const char *piece.
   */
  const char *piece;

  /**
   * What is left then. Without a piece, nothing may be taken, so it isn't looked at.
   *
   * @var const char *rest.
   */
  const char *rest;
};

/**
 * A text from which st_reader_take_double() takes no number, and why.
 */
struct refused_number {

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The reason.
   *
   * @var enum st_status reason.
   */
  enum st_status reason;
};

/**
 * Every function, with what it takes and with each reason of a refusal but two: the
 * missing memory follows from the cases that take something, and check_refused_numbers()
 * has the numbers that are too large.
 */
static const struct take_case take_cases[] = {
  {"a part between quotes", "\"key\":1", {TAKE_BETWEEN, '"', '"', 0, NULL}, "key", ":1"},
  {"a part up to the first last mark", "(a)b)", {TAKE_BETWEEN, '(', ')', 0, NULL}, "a", "b)"},
  {"an empty part", "()x", {TAKE_BETWEEN, '(', ')', 0, NULL}, "", "x"},
  {"a part at the end of the text", "(a)", {TAKE_BETWEEN, '(', ')', 0, NULL}, "a", ""},
  {"a part up to the end of the text", "=all of it", {TAKE_BETWEEN, '=', '\0', 0, NULL}, "all of it", ""},
  {"marks above 127", "\xABhola\xBB!", {TAKE_BETWEEN, '\xAB', '\xBB', 0, NULL}, "hola", "!"},
  {"no first mark", "key\"", {TAKE_BETWEEN, '"', '"', 0, NULL}, NULL, NULL},
  {"a first mark further on", " (a)", {TAKE_BETWEEN, '(', ')', 0, NULL}, NULL, NULL},
  {"no last mark", "\"key", {TAKE_BETWEEN, '"', '"', 0, NULL}, NULL, NULL},
  {"marks at the end of the text", "", {TAKE_BETWEEN, '"', '"', 0, NULL}, NULL, NULL},
  {"the closing zero byte as the first mark", "", {TAKE_BETWEEN, '\0', '\0', 0, NULL}, NULL, NULL},
  {"some characters", "abcdef", {TAKE_CHARACTERS, 0, 0, 2, NULL}, "ab", "cdef"},
  {"all characters", "abc", {TAKE_CHARACTERS, 0, 0, 3, NULL}, "abc", ""},
  {"no characters", "abc", {TAKE_CHARACTERS, 0, 0, 0, NULL}, "", "abc"},
  {"one character too many", "abc", {TAKE_CHARACTERS, 0, 0, 4, NULL}, NULL, NULL},
  {"as many characters as a size_t can say", "abc", {TAKE_CHARACTERS, 0, 0, SIZE_MAX, NULL}, NULL, NULL},
  {"a character at the end of the text", "", {TAKE_CHARACTERS, 0, 0, 1, NULL}, NULL, NULL},
  {"a text", "true,", {TAKE_TEXT, 0, 0, 0, "true"}, "true", ","},
  {"a text at the start of a longer word", "trueish", {TAKE_TEXT, 0, 0, 0, "true"}, "true", "ish"},
  {"a text at the end", "null", {TAKE_TEXT, 0, 0, 0, "null"}, "null", ""},
  {"an empty text", "abc", {TAKE_TEXT, 0, 0, 0, ""}, "", "abc"},
  {"another text", "false", {TAKE_TEXT, 0, 0, 0, "true"}, NULL, NULL},
  {"a text in capitals", "TRUE", {TAKE_TEXT, 0, 0, 0, "true"}, NULL, NULL},
  {"the start of a text", "tru", {TAKE_TEXT, 0, 0, 0, "true"}, NULL, NULL},
  {"a text behind the end", "", {TAKE_TEXT, 0, 0, 0, "true"}, NULL, NULL},
  {"a number", "-12.5e3;", {TAKE_DOUBLE, 0, 0, 0, NULL}, "-12500", ";"},
  {"a number with a capital E and two signs", "+2E+3 ", {TAKE_DOUBLE, 0, 0, 0, NULL}, "2000", " "},
  {"a number at the end", "7", {TAKE_DOUBLE, 0, 0, 0, NULL}, "7", ""},
  {"a number before a letter", ".5x", {TAKE_DOUBLE, 0, 0, 0, NULL}, "0.5", "x"},
  {"a number that is too small", "1e-400,", {TAKE_DOUBLE, 0, 0, 0, NULL}, "0", ","},
  {"no number", "x1", {TAKE_DOUBLE, 0, 0, 0, NULL}, NULL, NULL},
  {"a blank before a number", " 1", {TAKE_DOUBLE, 0, 0, 0, NULL}, NULL, NULL},
  {"two numbers without anything between them", "10-20", {TAKE_DOUBLE, 0, 0, 0, NULL}, NULL, NULL},
  {"a unit that starts like an exponent", "5em", {TAKE_DOUBLE, 0, 0, 0, NULL}, NULL, NULL},
  {"a number with two points", "1.2.3", {TAKE_DOUBLE, 0, 0, 0, NULL}, NULL, NULL},
  {"a sign alone", "-", {TAKE_DOUBLE, 0, 0, 0, NULL}, NULL, NULL},
  {"a number behind the end", "", {TAKE_DOUBLE, 0, 0, 0, NULL}, NULL, NULL},
};

/**
 * Keep a piece that a reader gave, and free it.
 *
 * @param char *piece
 *   The piece, or NULL.
 * @param char *copy
 *   Receives it; TEXT_SIZE bytes fit.
 *
 * @return enum st_status
 *   ST_OK when there is a piece; otherwise ST_WRONG_FORM, whatever the reason is.
 */
static enum st_status keep_piece(char *piece, char *copy) {
  if (piece == NULL) {
    return ST_WRONG_FORM;
  }
  (void)snprintf(copy, TEXT_SIZE, "%s", piece);
  allocator_free(piece);
  return ST_OK;
}

/**
 * Take a text, and copy it.
 *
 * @param struct st_reader *reader
 *   The reader.
 * @param const char *wanted
 *   The text.
 * @param char *piece
 *   Receives the text on success; TEXT_SIZE bytes fit.
 *
 * @return enum st_status
 *   What st_reader_take_text() gives.
 */
static enum st_status take_text(struct st_reader *reader, const char *wanted, char *piece) {
  enum st_status status = st_reader_take_text(reader, wanted);
  if (status == ST_OK) {
    (void)snprintf(piece, TEXT_SIZE, "%s", wanted);
  }
  return status;
}

/**
 * Take a number, and write it as a text.
 *
 * @param struct st_reader *reader
 *   The reader.
 * @param char *piece
 *   Receives the text of the number, or of what stands in the place for it after a
 *   refusal; TEXT_SIZE bytes fit.
 *
 * @return enum st_status
 *   What st_reader_take_double() gives.
 */
static enum st_status take_double(struct st_reader *reader, char *piece) {
  double number = UNTOUCHED;
  enum st_status status = st_reader_take_double(reader, &number);

  // After a refusal, the number must be the one that was there.
  if (status == ST_OK || number != UNTOUCHED) {
    (void)st_write_short_double(number, piece, TEXT_SIZE);
  }
  return status;
}

/**
 * Make one call.
 *
 * @param const struct take_call *call
 *   The call.
 * @param struct st_reader *reader
 *   The reader.
 * @param char *piece
 *   Receives what was taken; TEXT_SIZE bytes fit. After a refusal it stays as it is.
 *
 * @return enum st_status
 *   ST_OK when a piece was taken; otherwise what take_double() or keep_piece() says, or
 *   st_reader_take_text().
 */
static enum st_status take(const struct take_call *call, struct st_reader *reader, char *piece) {
  char *block = NULL;
  switch (call->taker) {
    case TAKE_BETWEEN:
      block = st_reader_take_between(reader, call->first_mark, call->last_mark);
      return keep_piece(block, piece);
    case TAKE_CHARACTERS:
      block = st_reader_take_characters(reader, call->count);
      return keep_piece(block, piece);
    case TAKE_TEXT:
      return take_text(reader, call->wanted, piece);
    case TAKE_DOUBLE:
    default:
      return take_double(reader, piece);
  }
}

/**
 * Check that a case is refused, and that the reader is where it was.
 *
 * @param const struct take_case *expected
 *   The case.
 * @param const char *reason
 *   Why it is refused, for the name of the check.
 * @param enum st_status expected_status
 *   What the function has to give.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refusal(const struct take_case *expected, const char *reason, enum st_status expected_status) {
  struct st_reader reader;
  (void)st_reader_start(&reader, expected->text);
  char piece[TEXT_SIZE] = "";
  enum st_status status = take(&expected->call, &reader, piece);
  const char *rest = st_reader_rest(&reader);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%s is refused%s, and nothing is taken", expected->name, reason);
  return unit_test_report("st_reader_take_...()", status == expected_status && rest == expected->text && piece[0] == '\0', name);
}

/**
 * Check that a case takes its piece, and leaves the reader behind it.
 *
 * @param const struct take_case *expected
 *   The case.
 * @param const char *condition
 *   What is particular to this call, for the names of the checks; "" for nothing.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_piece(const struct take_case *expected, const char *condition) {
  struct st_reader reader;
  (void)st_reader_start(&reader, expected->text);
  char piece[TEXT_SIZE] = "(nothing)";
  enum st_status status = take(&expected->call, &reader, piece);
  const char *rest = st_reader_rest(&reader);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%s is taken%s", expected->name, condition);
  int failure_count = unit_test_report("st_reader_take_...()", status == ST_OK, name);
  (void)snprintf(name, sizeof(name), "%s%s: the piece", expected->name, condition);
  failure_count += unit_test_text(name, piece, expected->piece);
  (void)snprintf(name, sizeof(name), "%s%s: what is left", expected->name, condition);
  failure_count += unit_test_text(name, rest, expected->rest);

  // Behind the closing zero byte, an empty text can stand too, so the place itself is compared.
  size_t place = strlen(expected->text) - strlen(expected->rest);
  (void)snprintf(name, sizeof(name), "%s%s: the place behind it is %zu", expected->name, condition, place);
  failure_count += unit_test_report("st_reader_take_...()", rest == &expected->text[place], name);
  return failure_count;
}

/**
 * Check that a case which takes its piece is refused when the memory is missing. A text
 * that comes next is taken without any memory.
 *
 * @param const struct take_case *expected
 *   The case.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_missing_memory(const struct take_case *expected) {
  struct allocator_counter *counter = allocator_counter_of_program();
  allocator_counter_fail_once(counter, 1);
  int failure_count = 0;
  if (expected->call.taker == TAKE_TEXT) {
    failure_count = check_piece(expected, " without memory");
  } else {
    enum st_status status = (expected->call.taker == TAKE_DOUBLE) ? ST_NO_MEMORY : ST_WRONG_FORM;
    failure_count = check_refusal(expected, " without memory", status);
  }
  allocator_counter_fail_none(counter);
  return failure_count;
}

/**
 * Check each case of the table.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_take_cases(void) {
  size_t case_count = sizeof(take_cases) / sizeof(take_cases[0]);
  int failure_count = 0;
  for (size_t i = 0; i < case_count; i++) {
    const struct take_case *expected = &take_cases[i];
    if (expected->piece == NULL) {
      failure_count += check_refusal(expected, "", ST_WRONG_FORM);
    } else {
      failure_count += check_piece(expected, "");
      failure_count += check_missing_memory(expected);
    }
  }
  return failure_count;
}

/**
 * Check that st_reader_take_double() says why it takes no number, and stays where it is.
 *
 * @param const struct refused_number *expected
 *   The text and the reason.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_number(const struct refused_number *expected) {
  struct st_reader reader;
  (void)st_reader_start(&reader, expected->text);
  double number = UNTOUCHED;
  enum st_status status = st_reader_take_double(&reader, &number);
  const char *rest = st_reader_rest(&reader);
  bool is_untouched = rest == expected->text && number == UNTOUCHED;
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "it says why it takes nothing from \"%s\" (%d)", expected->text, (int)status);
  return unit_test_report("st_reader_take_double()", status == expected->reason && is_untouched, name);
}

/**
 * Check texts from which st_reader_take_double() takes no number, for each reason but the
 * missing memory.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_numbers(void) {
  static const struct refused_number cases[] = {
    {"", ST_WRONG_FORM},
    {"x1", ST_WRONG_FORM},
    {"1e,", ST_WRONG_FORM},
    {"1e999-1", ST_WRONG_FORM},
    {"1e999", ST_TOO_LARGE},
    {"-1e999,8", ST_TOO_LARGE},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_refused_number(&cases[i]);
  }
  return failure_count;
}

/**
 * Check how a reader starts.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_start(void) {
  const char text[] = "abc";
  struct st_reader reader;
  enum st_status status = st_reader_start(&reader, text);
  const char *rest = st_reader_rest(&reader);
  char character = st_reader_character(&reader);
  int failure_count = unit_test_report("st_reader_start()", status == ST_OK && rest == text && character == 'a', "the reader is at the start of the caller's own text");
  status = st_reader_start(&reader, "");
  character = st_reader_character(&reader);
  failure_count += unit_test_report("st_reader_start()", status == ST_OK && character == '\0', "an empty text is a text, at its end");

  // Something is left of an earlier text, and must be gone.
  (void)st_reader_start(&reader, text);
  status = st_reader_start(&reader, NULL);
  rest = st_reader_rest(&reader);
  failure_count += unit_test_report("st_reader_start()", status == ST_BAD_ARGUMENT && rest[0] == '\0', "no text is refused, and the reader has an empty one");
  status = st_reader_start(NULL, text);
  failure_count += unit_test_report("st_reader_start()", status == ST_BAD_ARGUMENT, "no reader is refused");
  return failure_count;
}

/**
 * Check the functions that take nothing, without a reader.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_looks_without_reader(void) {
  // Neither of the two may crash.
  st_reader_step(NULL);
  st_reader_skip_blanks(NULL);
  char character = st_reader_character(NULL);
  int failure_count = unit_test_report("st_reader_character()", character == '\0', "it gives the zero byte without a reader");
  const char *rest = st_reader_rest(NULL);
  failure_count += unit_test_text("st_reader_rest(): it gives an empty text without a reader", rest, "");
  return failure_count;
}

/**
 * Check that each function that takes something is refused without a reader.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_takes_without_reader(void) {
  static const struct take_case cases[] = {
    {.name = "st_reader_take_between()", .call = {TAKE_BETWEEN, '(', ')', 0, NULL}},
    {.name = "st_reader_take_characters()", .call = {TAKE_CHARACTERS, 0, 0, 0, NULL}},
    {.name = "st_reader_take_text()", .call = {TAKE_TEXT, 0, 0, 0, ""}},
    {.name = "st_reader_take_double()", .call = {TAKE_DOUBLE, 0, 0, 0, NULL}},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    char piece[TEXT_SIZE] = "";
    enum st_status status = take(&cases[i].call, NULL, piece);

    // The two that give a block give NULL, and no reason.
    bool gives_block = cases[i].call.taker == TAKE_BETWEEN || cases[i].call.taker == TAKE_CHARACTERS;
    enum st_status expected_status = gives_block ? ST_WRONG_FORM : ST_BAD_ARGUMENT;
    failure_count += unit_test_report(cases[i].name, status == expected_status, "it is refused without a reader");
  }
  return failure_count;
}

/**
 * Check that a reader which was never started has an empty text, for every function.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_reader_without_start(void) {
  struct st_reader reader = {.rest = NULL};
  char character = st_reader_character(&reader);
  int failure_count = unit_test_report("st_reader_character()", character == '\0', "it gives the zero byte for a reader that was never started");
  const char *rest = st_reader_rest(&reader);
  failure_count += unit_test_text("st_reader_rest(): it gives an empty text for such a reader", rest, "");

  // Neither of the two may crash.
  st_reader_step(&reader);
  st_reader_skip_blanks(&reader);
  rest = st_reader_rest(&reader);
  failure_count += unit_test_text("st_reader_rest(): after both kinds of steps, the text is still empty", rest, "");
  for (size_t i = 0; i < sizeof(take_cases) / sizeof(take_cases[0]); i++) {
    const struct take_case *expected = &take_cases[i];
    if (expected->text[0] != '\0') {
      continue;
    }
    reader.rest = NULL;
    char piece[TEXT_SIZE] = "";
    enum st_status status = take(&expected->call, &reader, piece);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "%s is refused without a start too", expected->name);
    failure_count += unit_test_report("st_reader_take_...()", status == ST_WRONG_FORM && piece[0] == '\0', name);
  }
  return failure_count;
}

/**
 * Check what the functions do without their other pointer.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_missing_arguments(void) {
  const char text[] = "1";
  struct st_reader reader;
  (void)st_reader_start(&reader, text);
  enum st_status status = st_reader_take_text(&reader, NULL);
  const char *rest = st_reader_rest(&reader);
  int failure_count = unit_test_report("st_reader_take_text()", status == ST_BAD_ARGUMENT && rest == text, "no text is refused, and nothing is taken");
  enum st_status number_status = st_reader_take_double(&reader, NULL);
  rest = st_reader_rest(&reader);
  failure_count += unit_test_report("st_reader_take_double()", number_status == ST_BAD_ARGUMENT && rest == text, "no place for the number is refused, and nothing is taken");
  return failure_count;
}

/**
 * Check that a wrong call of st_reader_take_double() gets the same answer without memory:
 * a program tries again when the memory is missing, and a wrong call stays wrong.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_missing_arguments_without_memory(void) {
  struct allocator_counter *counter = allocator_counter_of_program();
  struct st_reader reader;
  (void)st_reader_start(&reader, "1");
  allocator_counter_fail_once(counter, 1);
  enum st_status status = st_reader_take_double(&reader, NULL);
  int failure_count = unit_test_report("st_reader_take_double()", status == ST_BAD_ARGUMENT, "no place for the number is refused for the same reason without memory");
  double number = UNTOUCHED;
  status = st_reader_take_double(NULL, &number);
  failure_count += unit_test_report("st_reader_take_double()", status == ST_BAD_ARGUMENT && number == UNTOUCHED, "no reader is refused for the same reason without memory");
  allocator_counter_fail_none(counter);
  return failure_count;
}

/**
 * Check that a text without a number at its start gets the same answer without memory: such a
 * text stays wrong, however much memory there is later.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_no_number_without_memory(void) {
  static const char *const texts[] = {"", "hello", " 1", ",2"};
  struct allocator_counter *counter = allocator_counter_of_program();
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    struct st_reader reader;
    (void)st_reader_start(&reader, texts[i]);
    double number = UNTOUCHED;
    allocator_counter_fail_once(counter, 1);
    enum st_status status = st_reader_take_double(&reader, &number);
    allocator_counter_fail_none(counter);
    const char *rest = st_reader_rest(&reader);
    bool is_untouched = rest == texts[i] && number == UNTOUCHED;
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "no number at the start of \"%s\", also without memory (%d)", texts[i], (int)status);
    failure_count += unit_test_report("st_reader_take_double()", status == ST_WRONG_FORM && is_untouched, name);
  }
  return failure_count;
}

/**
 * Check for every character whether it is a blank: the ones from 1 to 32 are.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_blanks(void) {
  int wrong_count = 0;
  for (int i = 1; i <= UINT8_MAX; i++) {
    const char text[] = {(char)i, (char)i, 'b', '\0'};
    struct st_reader reader;
    (void)st_reader_start(&reader, text);
    st_reader_skip_blanks(&reader);
    const char *rest = st_reader_rest(&reader);
    const char *expected = (i <= 32) ? &text[2] : text;
    if (rest != expected) {
      printf("  The character %d is taken for the wrong kind.\n", i);
      wrong_count++;
    }
  }
  return unit_test_report("st_reader_skip_blanks()", wrong_count == 0, "it skips the characters from 1 to 32, and no other one");
}

/**
 * Walk through a text step by step, and then on at its end.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_steps(void) {
  const char text[] = "a \xC3\xA9";
  struct st_reader reader;
  (void)st_reader_start(&reader, text);
  int wrong_count = 0;
  for (size_t i = 0; i < sizeof(text) + 2; i++) {
    // Behind the end, the reader stays on the closing zero byte.
    size_t place = (i < sizeof(text)) ? i : sizeof(text) - 1;
    char character = st_reader_character(&reader);
    const char *rest = st_reader_rest(&reader);
    wrong_count += (character != text[place] || rest != &text[place]);
    st_reader_step(&reader);
  }
  st_reader_skip_blanks(&reader);
  const char *rest = st_reader_rest(&reader);
  int failure_count = unit_test_report("st_reader_step()", wrong_count == 0, "it gives each byte of a text, and stays at the end");
  failure_count += unit_test_report("st_reader_skip_blanks()", *rest == '\0', "it stays at the end");
  return failure_count;
}

/**
 * Read a list of numbers as a program does it: number, comma, number, until no more
 * comes.
 *
 * @param const char *text
 *   The list.
 * @param double expected_sum
 *   The sum of the numbers up to the end, or up to the first mistake.
 * @param const char *expected_rest
 *   What is left then: an empty text when the whole list is right.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_list(const char *text, double expected_sum, const char *expected_rest) {
  struct st_reader reader;
  (void)st_reader_start(&reader, text);
  double sum = 0.0;
  double number = 0.0;
  while (st_reader_take_double(&reader, &number) == ST_OK) {
    sum += number;
    (void)st_reader_take_text(&reader, ",");
    st_reader_skip_blanks(&reader);
  }
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "the sum of \"%s\"", text);
  int failure_count = unit_test_value(name, sum, expected_sum, 0.0);
  (void)snprintf(name, sizeof(name), "what is left of \"%s\"", text);
  const char *rest = st_reader_rest(&reader);
  failure_count += unit_test_text(name, rest, expected_rest);
  return failure_count;
}

/**
 * Check lists with and without a mistake.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_lists(void) {
  int failure_count = check_list("3.5,-20, 8", -8.5, "");
  failure_count += check_list("3.5,-20,1e999,8", -16.5, "1e999,8");
  failure_count += check_list("3.5,x,8", 3.5, "x,8");
  failure_count += check_list("", 0.0, "");
  return failure_count;
}

/**
 * Draw a random text of the characters that mean something to the reader.
 *
 * @param struct prng *prng
 *   The generator.
 * @param char *text
 *   Receives the text; RANDOM_TEXT_LENGTH + 1 bytes fit.
 */
static void draw_text(struct prng *prng, char *text) {
  const char alphabet[] = "((()))1234.-e,x ";
  size_t length = (size_t)prng_next_below(prng, RANDOM_TEXT_LENGTH + 1);
  for (size_t i = 0; i < length; i++) {
    uint64_t letter = prng_next_below(prng, sizeof(alphabet) - 1);
    text[i] = alphabet[letter];
  }
  text[length] = '\0';
}

/**
 * Find the length of a part with its two marks, by looking at each character.
 *
 * @param const struct take_call *call
 *   The call, with the marks.
 * @param const char *text
 *   What the reader has left. It isn't empty.
 *
 * @return size_t
 *   The number of characters; 0 when a mark is missing.
 */
static size_t find_part_length(const struct take_call *call, const char *text) {
  if (text[0] != call->first_mark) {
    return 0;
  }
  for (size_t i = 1; text[i] != '\0'; i++) {
    if (text[i] == call->last_mark) {
      return i + 1;
    }
  }
  return 0;
}

/**
 * Tell whether a character can be in a number, among those of the random texts.
 *
 * @param char character
 *   The character.
 *
 * @return bool
 *   True when it can.
 */
static bool is_number_character(char character) {
  const char *place = strchr("0123456789.-e", character);
  return character != '\0' && place != NULL;
}

/**
 * Find the length of a number, by looking at each character and with strtod().
 *
 * @param const char *text
 *   What the reader has left.
 *
 * @return size_t
 *   The number of characters; 0 when they aren't one number, or one that is too large.
 */
static size_t find_number_length(const char *text) {
  char number[RANDOM_TEXT_LENGTH + 1] = "";
  size_t length = 0;
  while (is_number_character(text[length])) {
    number[length] = text[length];
    length++;
  }

  // These characters alone make none of the other forms that strtod() reads.
  char *end = NULL;
  double value = strtod(number, &end);
  return (*end == '\0' && isfinite(value)) ? length : 0;
}

/**
 * Find out how many characters a call has to take, in another way than the library.
 *
 * @param const struct take_call *call
 *   The call.
 * @param const char *text
 *   What the reader has left. It isn't empty.
 *
 * @return size_t
 *   The number of characters; 0 when the call is refused.
 */
static size_t find_taken_length(const struct take_call *call, const char *text) {
  size_t text_length = strlen(text);
  switch (call->taker) {
    case TAKE_BETWEEN:
      return find_part_length(call, text);
    case TAKE_CHARACTERS:
      return (call->count <= text_length) ? call->count : 0;
    case TAKE_TEXT:
      return (text[0] == call->wanted[0]) ? 1 : 0;
    case TAKE_DOUBLE:
    default:
      return find_number_length(text);
  }
}

/**
 * Draw one of the four calls. Two of them have an argument that is drawn too.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return struct take_call
 *   The call.
 */
static struct take_call draw_call(struct prng *prng) {
  static const enum taker takers[] = {TAKE_BETWEEN, TAKE_CHARACTERS, TAKE_TEXT, TAKE_DOUBLE};
  uint64_t place = prng_next_below(prng, sizeof(takers) / sizeof(takers[0]));
  size_t count = (size_t)prng_next_below(prng, 4);
  return (struct take_call){.taker = takers[place], .first_mark = '(', .last_mark = ')', .count = count, .wanted = ","};
}

/**
 * Tell whether a call takes as many characters as it has to.
 *
 * @param const struct take_call *call
 *   The call.
 * @param struct st_reader *reader
 *   The reader, which isn't at the end of its text.
 *
 * @return bool
 *   True when it does.
 */
static bool is_piece_right(const struct take_call *call, struct st_reader *reader) {
  const char *before = st_reader_rest(reader);
  size_t length = find_taken_length(call, before);
  char piece[TEXT_SIZE] = "";
  (void)take(call, reader, piece);
  const char *after = st_reader_rest(reader);
  if (after == &before[length]) {
    return true;
  }
  printf("  The function %d takes another number of characters than %zu from \"%s\".\n", (int)call->taker, length, before);
  return false;
}

/**
 * Take random pieces out of a random text until nothing is left.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return int
 *   The number of calls that took too much or too little.
 */
static int count_wrong_pieces(struct prng *prng) {
  char text[RANDOM_TEXT_LENGTH + 1];
  draw_text(prng, text);
  struct st_reader reader;
  (void)st_reader_start(&reader, text);
  int wrong_count = 0;
  while (st_reader_character(&reader) != '\0') {
    struct take_call call = draw_call(prng);
    if (!is_piece_right(&call, &reader)) {
      wrong_count++;
    }

    // A call can take nothing, and the text must come to its end.
    st_reader_step(&reader);
  }
  return wrong_count;
}

/**
 * Check random pieces of random texts.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_random_texts(void) {
  struct prng *prng = prng_create(RANDOM_SEED);
  if (prng == NULL) {
    return unit_test_report("prng_create()", 0, "there is a generator");
  }
  int wrong_count = 0;
  for (int i = 0; i < RANDOM_TEXT_COUNT; i++) {
    wrong_count += count_wrong_pieces(prng);
  }
  prng_destroy(prng);
  return unit_test_report("st_reader_take_...()", wrong_count == 0, "random pieces of random texts have the right length");
}

/** {@inheritdoc} */
int run_reader_unit_tests(void) {
  int failure_count = check_start();
  failure_count += check_steps();
  failure_count += check_blanks();
  failure_count += check_take_cases();
  failure_count += check_refused_numbers();
  failure_count += check_looks_without_reader();
  failure_count += check_takes_without_reader();
  failure_count += check_reader_without_start();
  failure_count += check_missing_arguments();
  failure_count += check_missing_arguments_without_memory();
  failure_count += check_no_number_without_memory();
  failure_count += check_lists();
  failure_count += check_random_texts();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
