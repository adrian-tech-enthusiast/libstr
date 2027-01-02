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
 * @file copy_into_unit_tests.c
 * @brief The tests of the copies into an array, and of texts that somebody else wrote into one.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <num.h>
#include <test.h>
#include "../include/str_copy.h"
#include "../include/str_status_codes.h"
#include "copy_into_unit_tests.h"

/**
 * What every byte of a buffer holds before a test writes to it.
 */
#define UNTOUCHED_BYTE '#'

/**
 * The most bytes of a text that is cut, and one more length.
 */
#define CUT_LENGTH_COUNT 8

/**
 * The room for a text that is much shorter.
 */
#define ROOM_SIZE 160

/**
 * A text, and what is left of it for each length.
 */
struct cut_case {

  /**
   * What the text holds.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * For each length, from 0 to one more than the text has: how long the start is.
   *
   * @var size_t places[CUT_LENGTH_COUNT].
   */
  size_t places[CUT_LENGTH_COUNT];
};

/**
 * Texts whose characters have one byte to four bytes, and how long each start is. Even the whole
 * of the text that was cut before ends in the middle of a character. What isn't UTF-8 is counted
 * as it is.
 */
static const struct cut_case start_cases[] = {
  {"an empty text", "", {0, 0}},
  {"characters of one byte", "a/bc", {0, 1, 2, 3, 4, 4}},
  {"a character of two bytes", "a\xC3\xA9" "b", {0, 1, 1, 3, 4, 4}},
  {"a character of three bytes", "a\xE2\x82\xAC" "b", {0, 1, 1, 1, 4, 5, 5}},
  {"a character of four bytes", "a\xF0\x9F\x98\x80" "b", {0, 1, 1, 1, 1, 5, 6, 6}},
  {"two characters of several bytes, the first without room", "\xC3\xA9\xE2\x82\xAC", {0, 0, 2, 2, 2, 5, 5}},
  {"a text that was cut before", "a\xE2\x82", {0, 1, 1, 1, 1}},
  {"a text of Latin-1, whose last letter begins a character of UTF-8", "caf\xE9", {0, 1, 2, 3, 3, 3}},
  {"a text that begins with following bytes", "\xA9\xA9" "b", {0, 1, 2, 3, 3}},
  {"a following byte behind a whole character", "a\xA9", {0, 1, 2, 2}},
};

/**
 * Copy a text or its start, with the function for a whole text when the closing zero byte is among
 * the bytes that may be read.
 *
 * @param const char *text
 *   The text.
 * @param size_t length
 *   How many of its bytes may be read.
 * @param size_t whole_length
 *   How many bytes stand in front of its closing zero byte.
 * @param char *copy
 *   Receives the copy.
 * @param size_t size
 *   The size of the copy.
 */
static void copy_start(const char *text, size_t length, size_t whole_length, char *copy, size_t size) {
  if (length > whole_length) {
    str_copy_text_into(text, copy, size);
  } else {
    str_copy_characters_into(text, length, copy, size);
  }
}

/**
 * Tell whether a text or its start is copied right, from a block that ends with the last byte
 * which may be read into one that ends with the last byte which may be written.
 *
 * @param const struct cut_case *expected
 *   The text, and how long each start is.
 * @param size_t length
 *   How many bytes of the text the function gets, at most one more than it has.
 * @param size_t size
 *   The size of the copy, at least 1.
 *
 * @return bool
 *   True when the copy is right.
 */
static bool is_start_copied(const struct cut_case *expected, size_t length, size_t size) {
  size_t whole_length = strlen(expected->text);
  size_t text_length = num_smaller_size(length, whole_length);

  // Whatever fits is copied whole, also when it ends in the middle of a character.
  size_t start_length = (text_length < size) ? text_length : expected->places[size - 1];
  char *text = allocator_allocate(length + 1, sizeof(*text));
  char *copy = allocator_allocate(size, sizeof(*copy));
  bool is_right = false;
  if (text != NULL && copy != NULL) {
    memcpy(&text[1], expected->text, length);
    memset(copy, UNTOUCHED_BYTE, size);
    copy_start(&text[1], length, whole_length, copy, size);
    is_right = memcmp(copy, expected->text, start_length) == 0 && copy[start_length] == '\0';
  }
  allocator_free(text);
  allocator_free(copy);
  return is_right;
}

/**
 * Check the copies of the starts of one text, with every length and every size.
 *
 * @param const struct cut_case *expected
 *   The text, and how long each start is.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_copied_start(const struct cut_case *expected) {
  size_t text_length = strlen(expected->text);
  int wrong_count = 0;
  for (size_t length = 0; length <= text_length + 1; length++) {
    for (size_t size = 1; size <= text_length + 2; size++) {
      if (!is_start_copied(expected, length, size)) {
        printf("  %zu bytes into %zu are copied in the wrong way.\n", length, size);
        wrong_count++;
      }
    }
  }
  return unit_test_report("str_copy_characters_into()", expected->name, wrong_count == 0);
}

/**
 * Check the copies of all starts.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_copied_starts(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(start_cases) / sizeof(start_cases[0]); i++) {
    failure_count += check_copied_start(&start_cases[i]);
  }
  return failure_count;
}

/**
 * Check a copy of the whole text, calls without a text or without room, and a text that stands in
 * the array itself.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_special_starts(void) {
  char copy[] = "########";
  str_copy_characters_into("caf\xC3\xA9", SIZE_MAX, copy, sizeof(copy));
  size_t failure_count = unit_test_text("str_copy_characters_into(): the largest length stands for the whole text", copy, "caf\xC3\xA9");
  str_copy_text_into("caf\xE9", copy, sizeof(copy));
  failure_count += unit_test_text("str_copy_text_into(): a name of Latin-1 that fits is whole", copy, "caf\xE9");
  str_copy_characters_into(NULL, 3, copy, sizeof(copy));
  failure_count += unit_test_text("str_copy_characters_into(): no text gives an empty copy", copy, "");
  copy[0] = UNTOUCHED_BYTE;
  str_copy_text_into(NULL, copy, sizeof(copy));
  failure_count += unit_test_text("str_copy_text_into(): no text gives an empty copy", copy, "");
  copy[0] = UNTOUCHED_BYTE;
  str_copy_characters_into("abc", 3, copy, 0);
  str_copy_text_into("abc", copy, 0);
  failure_count += unit_test_report("str_copy_text_into()", "with a size of 0, nothing is written", copy[0] == UNTOUCHED_BYTE);

  // It may not crash.
  str_copy_characters_into("abc", 3, NULL, 4);
  str_copy_text_into("abc", NULL, 4);

  char text[] = "one-two-three";
  str_copy_text_into(&text[4], text, sizeof(text));
  failure_count += unit_test_text("str_copy_text_into(): a text that stands in the array, behind its place", text, "two-three");
  size_t room = sizeof(text) - 4;
  str_copy_text_into(text, &text[4], room);
  return failure_count + unit_test_text("str_copy_text_into(): a text that stands in the array, in front of its place", text, "two-two-three");
}

/**
 * Check the question that a caller asks before the copy when it has to know whether something is
 * missing, with a text that just fits and one that is a byte too long.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_question_before_copy(void) {
  static const char text[] = "caf\xC3\xA9 au lait";
  int wrong_count = 0;
  for (size_t size = 1; size <= sizeof(text) + 2; size++) {
    char copy[sizeof(text) + 2];
    bool is_missing = (strlen(text) >= size);
    str_copy_text_into(text, copy, size);
    bool is_whole = (strcmp(copy, text) == 0);
    wrong_count += (is_missing == is_whole) ? 1 : 0;
  }
  size_t failure_count = unit_test_report("str_copy_text_into()", "strlen(text) >= size says for every size whether something is missing", wrong_count == 0);
  char fitting[sizeof(text)] = "";
  str_copy_text_into(text, fitting, sizeof(fitting));
  failure_count += unit_test_text("str_copy_text_into(): a text that just fits is whole", fitting, text);
  char shorter[sizeof(text) - 1] = "";
  str_copy_text_into(text, shorter, sizeof(shorter));
  failure_count += unit_test_text("str_copy_text_into(): a text that is one byte too long loses its last character", shorter, "caf\xC3\xA9 au lai");
  char small[5] = "";
  str_copy_text_into(text, small, sizeof(small));
  return failure_count + unit_test_text("str_copy_text_into(): a character that doesn't fit whole is left away", small, "caf");
}

/**
 * The most bytes that a line has before a text is appended to it.
 */
#define LINE_LENGTH_LIMIT 3

/**
 * Fill an array with a line and what follows it.
 *
 * @param char *array
 *   The array.
 * @param size_t size
 *   Its size. Each byte behind the closing zero byte is UNTOUCHED_BYTE.
 * @param size_t line_length
 *   How many bytes the line has.
 * @param const char *text
 *   What follows.
 * @param size_t length
 *   How many of its bytes follow. The array has room for them.
 */
static void fill_line(char *array, size_t size, size_t line_length, const char *text, size_t length) {
  memset(array, UNTOUCHED_BYTE, size);
  memset(array, '-', line_length);
  memcpy(&array[line_length], text, length);
  array[line_length + length] = '\0';
}

/**
 * Tell whether a text is appended right, from a block that ends with its closing zero byte to a
 * line in a block that ends with the last byte of the array.
 *
 * @param const struct cut_case *expected
 *   The text, and how long each start is.
 * @param size_t line_length
 *   How many bytes the line has before, at most LINE_LENGTH_LIMIT.
 * @param size_t size
 *   The size of the array, above line_length.
 *
 * @return bool
 *   True when the answer is right, and each byte of the array.
 */
static bool is_text_appended(const struct cut_case *expected, size_t line_length, size_t size) {
  size_t text_length = strlen(expected->text);
  size_t room = size - line_length;
  bool is_whole = (text_length < room);
  size_t added_length = is_whole ? text_length : expected->places[room - 1];
  enum str_status expected_status = is_whole ? STR_OK : STR_TOO_LARGE;
  char expected_line[ROOM_SIZE];
  fill_line(expected_line, size, line_length, expected->text, added_length);
  char *text = str_copy_text(expected->text);
  char *line = allocator_allocate(size, sizeof(*line));
  bool is_right = false;
  if (text != NULL && line != NULL) {
    fill_line(line, size, line_length, "", 0);
    enum str_status status = str_append_text_into(text, line, size);
    is_right = status == expected_status && memcmp(line, expected_line, size) == 0;
  }
  allocator_free(text);
  allocator_free(line);
  return is_right;
}

/**
 * Count the wrong ways in which one text is appended, to lines of several lengths and in arrays of
 * each size.
 *
 * @param const struct cut_case *expected
 *   The text, and how long each start is.
 *
 * @return size_t
 *   How many calls were wrong. Each one has a line of its own.
 */
static size_t count_wrong_appends(const struct cut_case *expected) {
  size_t text_length = strlen(expected->text);
  size_t wrong_count = 0;
  for (size_t line_length = 0; line_length <= LINE_LENGTH_LIMIT; line_length++) {
    for (size_t room = 1; room <= text_length + 2; room++) {
      if (!is_text_appended(expected, line_length, line_length + room)) {
        printf("  Behind %zu bytes, with room for %zu, it is appended in the wrong way.\n", line_length, room);
        wrong_count++;
      }
    }
  }
  return wrong_count;
}

/**
 * Check what is appended of each text.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_appended_texts(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(start_cases) / sizeof(start_cases[0]); i++) {
    size_t wrong_count = count_wrong_appends(&start_cases[i]);
    failure_count += unit_test_report("str_append_text_into()", start_cases[i].name, wrong_count == 0);
  }
  return failure_count;
}

/**
 * Check the calls that are refused: a pointer that is NULL, and an array without a closing zero
 * byte.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_appends(void) {
  char line[] = "ab";
  enum str_status status = str_append_text_into(NULL, line, sizeof(line));
  size_t failure_count = unit_test_report("str_append_text_into()", "no text is refused", status == STR_BAD_ARGUMENT);
  failure_count += unit_test_text("str_append_text_into(): the line after a call without a text", line, "ab");
  status = str_append_text_into("c", NULL, 4);
  failure_count += unit_test_report("str_append_text_into()", "no array is refused", status == STR_BAD_ARGUMENT);
  char empty[] = "";
  status = str_append_text_into("c", empty, 0);
  failure_count += unit_test_report("str_append_text_into()", "a size of 0 is refused, and nothing is written", status == STR_BAD_ARGUMENT && empty[0] == '\0');

  // The zero byte stands behind the size that the call names.
  status = str_append_text_into("", line, 2);
  failure_count += unit_test_report("str_append_text_into()", "an array without an end is refused", status == STR_BAD_ARGUMENT);
  return failure_count + unit_test_text("str_append_text_into(): an array without an end stays as it is", line, "ab");
}

/**
 * Check a line of several pieces, the ways of a caller when one is too long, and a text that stands
 * in the array itself.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_lines_of_pieces(void) {
  char line[12] = "";
  enum str_status status = str_append_text_into("caf\xC3\xA9", line, sizeof(line));
  status = (status == STR_OK) ? str_append_text_into(" au", line, sizeof(line)) : status;
  size_t failure_count = unit_test_report("str_append_text_into()", "two pieces that fit", status == STR_OK);
  failure_count += unit_test_text("str_append_text_into(): a line of two pieces", line, "caf\xC3\xA9 au");

  // A caller that wants a whole text or none ends the line where it ended before.
  size_t length = strlen(line);
  status = str_append_text_into(" lait", line, sizeof(line));
  failure_count += unit_test_report("str_append_text_into()", "a third piece that is too long", status == STR_TOO_LARGE);
  failure_count += unit_test_text("str_append_text_into(): what fits of the third piece", line, "caf\xC3\xA9 au la");
  line[length] = '\0';
  failure_count += unit_test_text("str_append_text_into(): the line without the third piece", line, "caf\xC3\xA9 au");

  char twice[8] = "one";
  status = str_append_text_into(twice, twice, sizeof(twice));
  failure_count += unit_test_report("str_append_text_into()", "a line that is appended to itself fits", status == STR_OK);
  failure_count += unit_test_text("str_append_text_into(): a line behind itself", twice, "oneone");
  char parts[] = "one\0two";
  status = str_append_text_into(&parts[4], parts, sizeof(parts));
  failure_count += unit_test_report("str_append_text_into()", "a text that stands behind the line in the array fits", status == STR_OK);
  return failure_count + unit_test_text("str_append_text_into(): a text that stands behind the line in the array", parts, "onetwo");
}

/**
 * Print a text into a block of its size, and let str_end_cut_text() end it.
 *
 * @param const struct cut_case *expected
 *   The text, and how long each start is.
 * @param size_t size
 *   The size, at least 2: gcc refuses a print that has room for the zero byte only.
 *
 * @return bool
 *   True when the text is right.
 */
static bool is_cut_ended(const struct cut_case *expected, size_t size) {
  char *text = allocator_allocate(size, sizeof(*text));
  if (text == NULL) {
    return false;
  }
  int length = snprintf(text, size, "%s", expected->text);
  str_end_cut_text(text, size, length);
  size_t text_length = strlen(expected->text);

  // A whole text stays as it is, also when it ends in the middle of a character.
  bool is_whole = (text_length < size);
  size_t right_length = (is_whole) ? text_length : expected->places[size - 1];
  bool has_bytes = memcmp(text, expected->text, right_length) == 0 && text[right_length] == '\0';
  allocator_free(text);
  return has_bytes;
}

/**
 * Check texts that snprintf() has cut, with every size, and what it leaves after an error.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_cut_texts(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(start_cases) / sizeof(start_cases[0]); i++) {
    size_t text_length = strlen(start_cases[i].text);
    int wrong_count = 0;
    for (size_t size = 2; size <= text_length + 2; size++) {
      if (!is_cut_ended(&start_cases[i], size)) {
        printf("  A size of %zu is ended in the wrong way.\n", size);
        wrong_count++;
      }
    }
    failure_count += unit_test_report("str_end_cut_text()", start_cases[i].name, wrong_count == 0);
  }

  // Without a closing zero byte, as C allows it after an error.
  char text[3] = {'a', 'b', 'c'};
  str_end_cut_text(text, sizeof(text), -1);
  failure_count += unit_test_report("str_end_cut_text()", "after an error of snprintf(), the text is empty", text[0] == '\0');
  text[0] = '\0';
  str_end_cut_text(text, 1, 5);
  failure_count += unit_test_report("str_end_cut_text()", "with a size of 1, there is room for the zero byte only", text[0] == '\0');
  char first_byte[] = "\xC3";
  str_end_cut_text(first_byte, 0, 5);
  failure_count += unit_test_report("str_end_cut_text()", "with a size of 0, nothing is written", first_byte[0] == '\xC3');

  // It may not crash.
  str_end_cut_text(NULL, 3, 5);
  return failure_count;
}

/**
 * Tell whether a text in an array is ended right, in a block that ends with the last byte of the
 * array.
 *
 * @param const struct cut_case *expected
 *   The text, and how long each start is.
 * @param size_t size
 *   The size of the array, at least 1.
 * @param bool has_zero_byte
 *   True for a text that was cut with a zero byte at its end, as snprintf() does it. False for one
 *   that fills the whole array, as strncpy() leaves it. A text that fits has its zero byte anyway.
 *
 * @return bool
 *   True when the text and its length are right, and the bytes behind its zero byte as they were.
 */
static bool is_text_ended(const struct cut_case *expected, size_t size, bool has_zero_byte) {
  char *text = allocator_allocate(size, sizeof(*text));
  if (text == NULL) {
    return false;
  }
  memset(text, UNTOUCHED_BYTE, size);
  size_t text_length = strlen(expected->text);
  size_t copied_length = num_smaller_size(text_length + 1, size);
  memcpy(text, expected->text, copied_length);
  if (has_zero_byte && text_length >= size) {
    text[size - 1] = '\0';
  }

  // Only a text that ends before the last place is whole for sure.
  bool is_whole = (text_length + 1 < size);
  size_t right_length = is_whole ? text_length : expected->places[size - 1];
  size_t length = str_end_text(text, size);
  bool is_right = length == right_length && memcmp(text, expected->text, right_length) == 0 && text[right_length] == '\0';
  if (is_whole) {
    is_right = is_right && text[size - 1] == UNTOUCHED_BYTE;
  }
  allocator_free(text);
  return is_right;
}

/**
 * Check texts that somebody else wrote into an array, with every size.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_ended_texts(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(start_cases) / sizeof(start_cases[0]); i++) {
    size_t text_length = strlen(start_cases[i].text);
    int wrong_count = 0;
    for (size_t size = 1; size <= text_length + 2; size++) {
      bool is_right_without = is_text_ended(&start_cases[i], size, false);
      bool is_right_with = is_text_ended(&start_cases[i], size, true);
      if (!is_right_without || !is_right_with) {
        printf("  A size of %zu is ended in the wrong way.\n", size);
        wrong_count++;
      }
    }
    failure_count += unit_test_report("str_end_text()", start_cases[i].name, wrong_count == 0);
  }
  char letter[] = "x";
  size_t length = str_end_text(letter, 1);
  failure_count += unit_test_report("str_end_text()", "with a size of 1, there is room for the zero byte only", length == 0 && letter[0] == '\0');
  char first_byte[] = "\xC3";
  length = str_end_text(first_byte, 0);
  failure_count += unit_test_report("str_end_text()", "with a size of 0, nothing is written", length == 0 && first_byte[0] == '\xC3');
  length = str_end_text(NULL, 0);
  failure_count += unit_test_size("str_end_text(): no text and no room", length, 0);
  length = str_end_text(NULL, 3);
  return failure_count + unit_test_size("str_end_text(): no text", length, 0);
}

/**
 * Check what is left of a text whose array isn't set behind its zero byte: the memory checks see
 * who reads there.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_unset_bytes(void) {
  char *text = allocator_allocate(ROOM_SIZE, sizeof(*text));
  if (text == NULL) {
    return unit_test_report("allocator_allocate()", "the room for a text", false);
  }
  text[0] = 'a';
  text[1] = '\0';
  size_t length = str_end_text(text, ROOM_SIZE);
  bool is_right = length == 1 && strcmp(text, "a") == 0;
  allocator_free(text);
  return unit_test_report("str_end_text()", "nothing is read behind the zero byte", is_right);
}

/** {@inheritdoc} */
size_t run_copy_into_unit_tests(void) {
  size_t failure_count = check_copied_starts();
  failure_count += check_special_starts();
  failure_count += check_question_before_copy();
  failure_count += check_appended_texts();
  failure_count += check_refused_appends();
  failure_count += check_lines_of_pieces();
  failure_count += check_cut_texts();
  failure_count += check_ended_texts();
  failure_count += check_unset_bytes();
  return failure_count;
}
