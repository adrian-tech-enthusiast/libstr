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
 * @file number_language_unit_tests.c
 * @brief The tests of the functions that read and write decimal numbers, in several languages.
 */

#include <errno.h>
#include <float.h>
#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <prng.h>
#include <test.h>
#include <test_long_double.h>
#include <test_surroundings.h>
#include "../include/str.h"
#include "../include/str_long_double.h"
#include "number_language_unit_tests.h"

/**
 * The value that stands in the caller's variable before each call. A refused
 * text must leave it there.
 */
#define UNTOUCHED_DOUBLE 4711.25

/**
 * The number of random values that are written and read back in each language.
 */
#define RANDOM_VALUE_COUNT 20000

/**
 * The start of the random numbers. It draws the same values in every run and in
 * every language.
 */
#define RANDOM_SEED 1

/**
 * The number of digits in the long text of a number, more than any buffer on the
 * stack would hold.
 */
#define LONG_TEXT_DIGIT_COUNT 100000

/**
 * The room for a short text that a check writes, and for the name of a check: a few
 * words, and the text of a number.
 */
#define TEXT_SIZE 64
#define NAME_SIZE 160

/**
 * The decimal sign of Pashto and Persian, a character with two bytes in UTF-8.
 */
#define ARABIC_DECIMAL_SIGN "\xD9\xAB"

/**
 * The largest whole number that str_write_short_double() writes in full, 2^53.
 */
#define LARGEST_FULL_NUMBER 9007199254740992.0

/**
 * A language, and how printf() writes 0.5 in it.
 */
struct language_case {

  /**
   * The name of the language, for unit_test_enter_language().
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text of 0.5.
   *
   * @var const char *half.
   */
  const char *half;
};

/**
 * A number and its text.
 */
struct double_case {

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The number.
   *
   * @var double value.
   */
  double value;
};

/**
 * A text that is refused, and why.
 */
struct refused_case {

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The reason.
   *
   * @var enum str_status reason.
   */
  enum str_status reason;
};

/**
 * A long double and its text.
 */
struct long_double_case {

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The number.
   *
   * @var long double value.
   */
  long double value;
};

/**
 * A function that writes a double: str_write_double() or str_write_short_double().
 */
typedef void (*write_function)(double value, char text_out[static STR_DOUBLE_TEXT_SIZE]);

/**
 * Tell whether a long double has digits of its own here. Valgrind calculates it as a double,
 * and gives printf() a wrong number for an infinite one.
 *
 * @return bool
 *   True when it has.
 */
static bool has_long_digits(void) {
  double epsilon = unit_test_long_double_epsilon();
  return epsilon < DBL_EPSILON;
}

/**
 * Check that str_parse_double() reads a number.
 *
 * @param const char *language
 *   The language that the program has now.
 * @param const struct double_case *expected
 *   The text and the number.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_parsed_double(const char *language, const struct double_case *expected) {
  double value = UNTOUCHED_DOUBLE;
  enum str_status status = str_parse_double(expected->text, &value);
  bool is_same = unit_test_is_same_number(value, expected->value);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "str_parse_double() reads %s (%d)", expected->text, (int)status);
  return unit_test_report(language, name, status == STR_OK && is_same);
}

/**
 * Read numbers with str_parse_double().
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_parsed_doubles(const char *language) {
  static const struct double_case cases[] = {
    {"1.5", 1.5},
    {"-.5", -0.5},
    {"1.e2", 100.0},
    {"15", 15.0},
    {"+0.25", 0.25},
    {"-12.5e-3", -0.0125},
    {"1.7976931348623157e308", DBL_MAX},
    {"4.9406564584124654e-324", DBL_TRUE_MIN},
    {"-0.0", -0.0},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_parsed_double(language, &cases[i]);
  }
  return failure_count;
}

/**
 * The texts that str_parse_double() refuses in every language, each for the same reason.
 * Of the numbers that are too large, the ones with a point are copied for a language with
 * a comma, and the other one isn't.
 */
static const struct refused_case refused_doubles[] = {
  {"", STR_WRONG_FORM},
  {"1,5", STR_WRONG_FORM},
  {",5", STR_WRONG_FORM},
  {"1.234,5", STR_WRONG_FORM},
  {"1,234.5", STR_WRONG_FORM},
  {"1.2.3", STR_WRONG_FORM},
  {"1.5x", STR_WRONG_FORM},
  {"1.5 ", STR_WRONG_FORM},
  {".", STR_WRONG_FORM},
  {"1e", STR_WRONG_FORM},
  {"1" ARABIC_DECIMAL_SIGN "5", STR_WRONG_FORM},
  {"1.5e999", STR_TOO_LARGE},
  {"15e999", STR_TOO_LARGE},
  {"-1.8e308", STR_TOO_LARGE},
};

/**
 * Give str_parse_double() texts that it refuses in every language, for the same reason.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_doubles(const char *language) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(refused_doubles) / sizeof(refused_doubles[0]); i++) {
    const struct refused_case *expected = &refused_doubles[i];
    double value = UNTOUCHED_DOUBLE;
    enum str_status status = str_parse_double(expected->text, &value);
    bool is_untouched = unit_test_is_same_number(value, UNTOUCHED_DOUBLE);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "str_parse_double() refuses \"%s\" (%d)", expected->text, (int)status);
    failure_count += unit_test_report(language, name, status == expected->reason && is_untouched);
  }
  return failure_count;
}

/**
 * Check that str_parse_long_double() reads a number.
 *
 * @param const char *language
 *   The language that the program has now.
 * @param const struct long_double_case *expected
 *   The text and the number.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_long_double(const char *language, const struct long_double_case *expected) {
  long double value = UNTOUCHED_DOUBLE;
  enum str_status status = str_parse_long_double(expected->text, &value);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "str_parse_long_double() reads %s (%d)", expected->text, (int)status);
  return unit_test_report(language, name, status == STR_OK && value == expected->value);
}

/**
 * Read numbers with str_parse_long_double().
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_parsed_long_doubles(const char *language) {
  static const struct long_double_case cases[] = {
    {"1.5", 1.5L},
    {"-.5", -0.5L},
    {"1.e2", 100.0L},
    {"15", 15.0L},
    {"118.0472176809648", 118.0472176809648L},
    {"1e-9999", 0.0L},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_long_double(language, &cases[i]);
  }
  return failure_count;
}

/**
 * Check that str_parse_long_double() refuses a text for a reason.
 *
 * @param const char *language
 *   The language that the program has now.
 * @param const struct refused_case *expected
 *   The text and the reason.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_long_double(const char *language, const struct refused_case *expected) {
  long double value = UNTOUCHED_DOUBLE;
  enum str_status status = str_parse_long_double(expected->text, &value);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "str_parse_long_double() refuses \"%s\" (%d)", expected->text, (int)status);
  return unit_test_report(language, name, status == expected->reason && value == UNTOUCHED_DOUBLE);
}

/**
 * Give str_parse_long_double() texts that are no number in any language, and what is
 * missing.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_long_doubles(const char *language) {
  static const char *const texts[] = {"", " ", "invalid", " 15", "0x1.8p1", "inf", "nan", "1,5", ",5", "1.234,5", "1,234.5", "1.2.3", "1.5x", "1.5 ", "1" ARABIC_DECIMAL_SIGN "5"};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    const struct refused_case expected = {.text = texts[i], .reason = STR_WRONG_FORM};
    failure_count += check_refused_long_double(language, &expected);
  }
  long double value = UNTOUCHED_DOUBLE;
  enum str_status status = str_parse_long_double(NULL, &value);
  failure_count += unit_test_report(language, "str_parse_long_double() refuses no text", status == STR_BAD_ARGUMENT && value == UNTOUCHED_DOUBLE);
  status = str_parse_long_double("1.5", NULL);
  failure_count += unit_test_report(language, "str_parse_long_double() refuses no place for the number", status == STR_BAD_ARGUMENT);
  return failure_count;
}

/**
 * Read the largest long double, which a double can't hold.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_largest_long_double(const char *language) {
  if (!has_long_digits()) {
    printf("[Skipped] %s: the largest long double, which Valgrind doesn't have.\n", language);
    return 0;
  }
  static const struct long_double_case largest = {"1.18973149535723176502e+4932", LDBL_MAX};
  return check_long_double(language, &largest);
}

/**
 * Check that numbers are refused that are too large for a long double.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_too_large_long_doubles(const char *language) {
  static const struct refused_case too_large[] = {
    {"1.5e99999", STR_TOO_LARGE},
    {"-1.5e99999", STR_TOO_LARGE},
    {"15e99999", STR_TOO_LARGE},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(too_large) / sizeof(too_large[0]); i++) {
    failure_count += check_refused_long_double(language, &too_large[i]);
  }
  return failure_count;
}

/**
 * Check that both functions leave errno as it was, whatever the text is.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_errno(const char *language) {
  static const char *const texts[] = {"1.5", "4.9406564584124654e-324", "1e-99999", "1e99999", "1.2.3", "x"};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    double value = 0.0;
    long double long_value = 0.0L;
    errno = EDOM;
    (void)str_parse_double(texts[i], &value);
    int error = errno;
    errno = EDOM;
    (void)str_parse_long_double(texts[i], &long_value);
    int long_error = errno;
    errno = EDOM;
    size_t length = strlen(texts[i]);
    (void)str_parse_double_characters(texts[i], length, &value);
    int part_error = errno;
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "reading \"%s\" leaves errno as it was (%d, %d, %d)", texts[i], error, long_error, part_error);
    failure_count += unit_test_report(language, name, error == EDOM && long_error == EDOM && part_error == EDOM);
  }
  return failure_count;
}

/**
 * Read a number out of a longer text with str_parse_double_characters().
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_double_in_text(const char *language) {
  double value = UNTOUCHED_DOUBLE;
  enum str_status status = str_parse_double_characters("2.25,7", 4, &value);
  bool is_same = unit_test_is_same_number(value, 2.25);
  size_t failure_count = unit_test_report(language, "str_parse_double_characters() reads the number in front of the comma", status == STR_OK && is_same);
  value = UNTOUCHED_DOUBLE;
  status = str_parse_double_characters("2,25", 4, &value);
  is_same = unit_test_is_same_number(value, UNTOUCHED_DOUBLE);
  return failure_count + unit_test_report(language, "str_parse_double_characters() takes no comma for a decimal sign", status == STR_WRONG_FORM && is_same);
}

/**
 * Create the text 1.000...01, which has more digits than any buffer on the stack holds.
 * Its last digit is far too small to change the nearest double, which is 1.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(); NULL when there is no memory.
 */
static char* create_long_text(void) {
  char *text = allocator_allocate(LONG_TEXT_DIGIT_COUNT + 1, sizeof(*text));
  if (text == NULL) {
    return NULL;
  }
  memset(text, '0', LONG_TEXT_DIGIT_COUNT);
  text[0] = '1';
  text[1] = '.';
  text[LONG_TEXT_DIGIT_COUNT - 1] = '1';
  text[LONG_TEXT_DIGIT_COUNT] = '\0';
  return text;
}

/**
 * Read a number with 100,000 characters.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_long_text(const char *language) {
  char *text = create_long_text();
  if (text == NULL) {
    return unit_test_report(language, "there is memory for the long text", false);
  }
  double value = UNTOUCHED_DOUBLE;
  enum str_status status = str_parse_double(text, &value);
  long double long_value = UNTOUCHED_DOUBLE;
  enum str_status long_status = str_parse_long_double(text, &long_value);
  double part_value = UNTOUCHED_DOUBLE;
  enum str_status part_status = str_parse_double_characters(text, LONG_TEXT_DIGIT_COUNT - 1, &part_value);
  allocator_free(text);
  bool is_one = unit_test_is_same_number(value, 1.0);
  size_t failure_count = unit_test_report(language, "str_parse_double() reads a number with 100,000 characters", status == STR_OK && is_one);
  is_one = unit_test_is_same_number(part_value, 1.0);
  failure_count += unit_test_report(language, "str_parse_double_characters() reads a number with 99,999 characters", part_status == STR_OK && is_one);
  failure_count += unit_test_report(language, "str_parse_long_double() reads a number with 100,000 characters", long_status == STR_OK && long_value == 1.0L);
  return failure_count;
}

/**
 * Check the text that str_write_double() writes for a number.
 *
 * @param const char *language
 *   The language that the program has now.
 * @param const struct double_case *expected
 *   The number and its text.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_written_double(const char *language, const struct double_case *expected) {
  char text[STR_DOUBLE_TEXT_SIZE] = "";
  str_write_double(expected->value, text);
  bool is_same = (strcmp(text, expected->text) == 0);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "str_write_double() writes %s for %g (\"%s\")", expected->text, expected->value, text);
  return unit_test_report(language, name, is_same);
}

/**
 * Write numbers with str_write_double().
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_written_doubles(const char *language) {
  static const struct double_case cases[] = {
    {"1.5", 1.5},
    {"-0.10000000000000001", -0.1},
    {"100", 100.0},
    {"-0", -0.0},
    {"1e+22", 1e22},
    {"1.5000000000000001e+300", 1.5e300},
    {"-1.7976931348623157e+308", -DBL_MAX},
    {"-4.9406564584124654e-324", -DBL_TRUE_MIN},
    {"inf", INFINITY},
    {"-inf", -INFINITY},
    // The sign of "not a number" says nothing, and 0.0 / 0.0 has one on some machines.
    {"nan", NAN},
    {"nan", -NAN},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_written_double(language, &cases[i]);
  }
  return failure_count;
}

/**
 * Check the text that str_write_short_double() writes for a number, and that errno stays
 * as it was.
 *
 * @param const char *language
 *   The language that the program has now.
 * @param const struct double_case *expected
 *   The number and its text.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_short_double(const char *language, const struct double_case *expected) {
  char text[STR_DOUBLE_TEXT_SIZE] = "";
  errno = EDOM;
  str_write_short_double(expected->value, text);
  int error = errno;
  bool is_same = (strcmp(text, expected->text) == 0);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "str_write_short_double() writes %s for %g (\"%s\", errno %d)", expected->text, expected->value, text, error);
  return unit_test_report(language, name, is_same && error == EDOM);
}

/**
 * Write numbers with str_write_short_double().
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_short_doubles(const char *language) {
  static const struct double_case cases[] = {
    // Numbers with a few digits, with 16 and with 17 of them, and the limits of a double.
    {"0.1", 0.1}, {"-1.5", -1.5}, {"100.5", 100.5}, {"1e-05", 0.00001},
    {"0.3333333333333333", 1.0 / 3.0}, {"0.30000000000000004", 0.1 + 0.2}, {"1.5e+300", 1.5e300},
    {"1.7976931348623157e+308", DBL_MAX}, {"2.2250738585072014e-308", DBL_MIN}, {"-5e-324", -DBL_TRUE_MIN},
    // Just below DBL_MIN, where a double begins to have fewer digits, and far below it.
    {"2.225073858507201e-308", DBL_MIN - DBL_TRUE_MIN}, {"1e-308", 1e-308}, {"-1.5e-310", -1.5e-310}, {"3e-323", 3e-323},
    // Whole numbers up to 2^53, and larger ones.
    {"0", 0.0}, {"-0", -0.0}, {"7", 7.0}, {"20000", 20000.0}, {"-123456789", -123456789.0},
    {"9007199254740992", LARGEST_FULL_NUMBER}, {"-9007199254740992", -LARGEST_FULL_NUMBER},
    {"9007199254740994", LARGEST_FULL_NUMBER + 2.0}, {"1e+16", 1e16}, {"-1e+22", -1e22},
    // Round ones, for which the number of digits decides whether printf() writes an exponent.
    {"100000", 1e5}, {"-100000", -1e5}, {"10000000000", 1e10}, {"-10000000000", -1e10},
    {"100000000000000", 1e14}, {"-100000000000000", -1e14}, {"1000000000000000", 1e15}, {"-1000000000000000", -1e15},
    {"1234560000000000", 123456e10}, {"-1234560000000000", -123456e10}, {"-9007199254740994", -LARGEST_FULL_NUMBER - 2.0},
    {"-1e+16", -1e16}, {"1e+17", 1e17}, {"-1e+17", -1e17}, {"1e+22", 1e22},
    // What is no number, with both signs.
    {"inf", INFINITY}, {"-inf", -INFINITY}, {"nan", NAN}, {"nan", -NAN},
    // This is 2^-44. 5.684341886080802e-14 is the same double and one digit shorter, but
    // printf() gives only the nearest text of each length.
    {"5.6843418860808015e-14", 0x1p-44},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_short_double(language, &cases[i]);
  }
  return failure_count;
}

/**
 * Check that str_write_short_double() writes the shorter of the fixed and exponent forms, in a
 * place full of another byte: a place of zeros has the end already, and hides a text that was
 * written without it.
 *
 * @param const char *language
 *   The language that the program has now.
 * @param const struct double_case *expected
 *   The number and its text.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_short_form_place(const char *language, const struct double_case *expected) {
  // One byte more holds an end for the comparison, whatever the function writes.
  char text[STR_DOUBLE_TEXT_SIZE + 1];
  memset(text, '#', STR_DOUBLE_TEXT_SIZE); // A byte that no expected text holds, so a missing end or a byte left unwritten shows.
  text[STR_DOUBLE_TEXT_SIZE] = '\0';
  str_write_short_double(expected->value, text);
  size_t text_size = strlen(expected->text) + 1;
  size_t untouched_count = 0;
  for (size_t i = text_size; i < STR_DOUBLE_TEXT_SIZE; i++) {
    untouched_count += (text[i] == '#') ? 1 : 0;
  }
  bool is_right = strcmp(text, expected->text) == 0 && untouched_count == STR_DOUBLE_TEXT_SIZE - text_size;
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "str_write_short_double() writes the shorter form %s (\"%s\")", expected->text, text);
  return unit_test_report(language, name, is_right);
}

/**
 * Write numbers that a form with more digits writes shorter, without an exponent.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_short_forms(const char *language) {
  static const struct double_case cases[] = {
    {"90071992547409920", 90071992547409920.0},
    {"-90071992547409920", -90071992547409920.0},
    {"36028797018963968", 0x1p55},
    {"72057594037927936", 0x1p56},
    {"1.5e+16", 1.5e16},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_short_form_place(language, &cases[i]);
  }
  return failure_count;
}

/**
 * A function that writes a double, and its name.
 */
struct named_writer {

  /**
   * The function.
   *
   * @var write_function write_number.
   */
  write_function write_number;

  /**
   * Its name.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * Check that a function which writes a double writes the end of its text, and changes no byte
 * behind it. The place is full of another byte before the call: a place of zeros has the end
 * already, and hides a text that was written without it.
 *
 * @param const char *language
 *   The language that the program has now.
 * @param const struct named_writer *writer
 *   The function.
 * @param const struct double_case *expected
 *   The number and its text.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_place_of(const char *language, const struct named_writer *writer, const struct double_case *expected) {
  // One byte more holds an end for the comparison, whatever the function writes.
  char text[STR_DOUBLE_TEXT_SIZE + 1];
  memset(text, '#', STR_DOUBLE_TEXT_SIZE);
  text[STR_DOUBLE_TEXT_SIZE] = '\0';
  writer->write_number(expected->value, text);
  size_t text_size = strlen(expected->text) + 1;
  size_t untouched_count = 0;
  for (size_t i = text_size; i < STR_DOUBLE_TEXT_SIZE; i++) {
    untouched_count += (text[i] == '#') ? 1 : 0;
  }
  bool is_right = strcmp(text, expected->text) == 0 && untouched_count == STR_DOUBLE_TEXT_SIZE - text_size;
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%s: %s has its end, and nothing behind it is written (\"%s\")", writer->name, expected->text, text);
  return unit_test_report(language, name, is_right);
}

/**
 * Check the places for both functions that write a double.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_places(const char *language) {
  // "Not a number" and the infinite ones have ways of their own through the functions.
  static const struct double_case cases[] = {{"-1.5", -1.5}, {"nan", NAN}, {"inf", INFINITY}, {"-inf", -INFINITY}};
  static const struct named_writer writers[] = {{str_write_double, "str_write_double()"}, {str_write_short_double, "str_write_short_double()"}};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_place_of(language, &writers[0], &cases[i]);
    failure_count += check_place_of(language, &writers[1], &cases[i]);
  }
  return failure_count;
}

/**
 * Append a number to a buffer.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_appended_double(const char *language) {
  struct str_buffer *buffer = str_buffer_create(0);
  str_buffer_append_double(buffer, -2.25);
  char *text = str_buffer_finish(&buffer);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%s: str_buffer_append_double() writes a point", language);
  size_t failure_count = unit_test_text(name, text, "-2.25");
  allocator_free(text);
  return failure_count;
}

/**
 * Check the text that str_write_long_double() writes for a number.
 *
 * @param const char *language
 *   The language that the program has now.
 * @param long double value
 *   The number.
 * @param const char *expected_text
 *   The text that is right.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_written_long_double(const char *language, long double value, const char *expected_text) {
  char text[STR_LONG_DOUBLE_TEXT_SIZE] = "";
  enum str_status status = str_write_long_double(value, text); // After a refusal, the text is still empty.
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%s: str_write_long_double() writes %s", language, expected_text);
  size_t failure_count = unit_test_text(name, text, expected_text);
  (void)snprintf(name, sizeof(name), "str_write_long_double() says that %s is written", expected_text);
  return failure_count + unit_test_report(language, name, status == STR_OK);
}

/**
 * Write long doubles with str_write_long_double().
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_written_long_doubles(const char *language) {
  size_t failure_count = check_written_long_double(language, -1.5L, "-1.5000000000000");

  // The sign of "not a number" says nothing, and 0.0 / 0.0 has one on some machines.
  failure_count += check_written_long_double(language, -(long double)NAN, "nan");
  if (!has_long_digits()) {
    printf("[Skipped] %s: str_write_long_double() of infinity, for which Valgrind gives printf() a wrong number.\n", language);
    return failure_count;
  }
  return failure_count + check_written_long_double(language, -(long double)INFINITY, "-inf");
}

/**
 * Write the longest text of all with str_write_long_double(). In one of the languages, its decimal
 * sign has two bytes while it is made.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_longest_long_double(const char *language) {
  char text[STR_LONG_DOUBLE_TEXT_SIZE] = "";
  enum str_status status = str_write_long_double(-LDBL_MAX, text);
  size_t length = strlen(text);

  // The sign and 4933 digits stand before the point.
  bool is_right = length == 4948 && strcmp(&text[4934], ".0000000000000") == 0;
  return unit_test_report(language, "str_write_long_double() writes the largest number to its end", status == STR_OK && is_right);
}

/**
 * Give the double with 64 random bits.
 *
 * @param uint64_t bits
 *   The bits.
 *
 * @return double
 *   The number. One in 2048 is infinite or "not a number".
 */
static double make_double(uint64_t bits) {
  double value = 0.0;
  memcpy(&value, &bits, sizeof(value));
  return value;
}

/**
 * Tell whether a number comes back from its text, bit for bit.
 *
 * @param const char *text
 *   The text.
 * @param double value
 *   The number.
 *
 * @return bool
 *   True when it does.
 */
static bool is_read_back(const char *text, double value) {
  double value_back = UNTOUCHED_DOUBLE;
  enum str_status status = str_parse_double(text, &value_back);
  return status == STR_OK && unit_test_is_same_number(value_back, value);
}

/**
 * Write random numbers with str_write_double(), and read them back.
 *
 * @param const char *language
 *   The language that the program has now.
 * @param struct prng *prng
 *   The generator.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_random_doubles(const char *language, struct prng *prng) {
  int wrong_count = 0;
  for (int i = 0; i < RANDOM_VALUE_COUNT; i++) {
    uint64_t bits = prng_next(prng);
    double value = make_double(bits);
    char text[STR_DOUBLE_TEXT_SIZE] = "";
    str_write_double(value, text);
    if (isfinite(value) && !is_read_back(text, value)) {
      printf("  The number with the bits %016" PRIx64 " becomes \"%s\".\n", bits, text);
      wrong_count++;
    }
  }
  return unit_test_report(language, "random numbers come back bit for bit", wrong_count == 0);
}

/**
 * Count the significant digits of a number's text.
 *
 * @param const char *text
 *   The text, such as "-0.025" with 2 of them, or "1.5e+300" with 2.
 *
 * @return int
 *   The digits before the exponent, without the zeros at the start.
 */
static int count_significant_digits(const char *text) {
  size_t start = strspn(text, "-0.");
  int digit_count = 0;
  for (size_t i = start; text[i] != '\0' && text[i] != 'e'; i++) {
    if (text[i] != '.') {
      digit_count++;
    }
  }
  return digit_count;
}

/**
 * Tell whether a number needs as many digits as its text has: with one digit less,
 * printf() writes another number.
 *
 * @param const char *text
 *   The text.
 * @param double value
 *   The number.
 *
 * @return bool
 *   True when it does.
 */
static bool has_fewest_digits(const char *text, double value) {
  int digit_count = count_significant_digits(text);

  // One digit can't be less, and a whole number that stands in full can have more than 17.
  if (digit_count <= 1 || digit_count > DBL_DECIMAL_DIG) {
    return true;
  }

  // Both functions have the language's own decimal sign here.
  char shorter_text[TEXT_SIZE];
  (void)snprintf(shorter_text, sizeof(shorter_text), "%.*g", digit_count - 1, value);
  double shorter_value = strtod(shorter_text, NULL);
  return shorter_value != value;
}

/**
 * Check that str_write_short_double() writes a number with the fewest digits.
 *
 * @param double value
 *   The number.
 *
 * @return int
 *   0 when it does; otherwise 1.
 */
static int check_fewest_digits(double value) {
  char text[STR_DOUBLE_TEXT_SIZE] = "";
  str_write_short_double(value, text);
  if (is_read_back(text, value) && has_fewest_digits(text, value)) {
    return 0;
  }
  printf("  str_write_short_double(%.17g): \"%s\"\n", value, text);
  return 1;
}

/**
 * Check that a whole number up to 2^53 stands in full, as printf() writes an integer.
 *
 * @param int64_t whole
 *   The number.
 *
 * @return int
 *   0 when it does; otherwise 1.
 */
static int check_full_number(int64_t whole) {
  char text[STR_DOUBLE_TEXT_SIZE] = "";
  char full_text[TEXT_SIZE];
  (void)snprintf(full_text, sizeof(full_text), "%" PRId64, whole);
  str_write_short_double((double)whole, text);
  if (strcmp(text, full_text) == 0) {
    return 0;
  }
  printf("  str_write_short_double(%s): \"%s\"\n", full_text, text);
  return 1;
}

/**
 * Check a double with random bits, which can have any size.
 *
 * @param double value
 *   The number.
 *
 * @return int
 *   0 when its text is right; otherwise 1.
 */
static int check_any_double(double value) {
  if (!isfinite(value)) {
    // Infinity and "not a number" have no digits.
    return 0;
  }
  if (fabs(value) <= LARGEST_FULL_NUMBER && (double)(int64_t)value == value) {
    return check_full_number((int64_t)value);
  }
  return check_fewest_digits(value);
}

/**
 * Write random numbers with str_write_short_double(): of every size, below the smallest one of 53
 * bits, with three decimals, and whole ones.
 *
 * @param const char *language
 *   The language that the program has now.
 * @param struct prng *prng
 *   The generator.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_random_short_doubles(const char *language, struct prng *prng) {
  int wrong_count = 0;
  for (int i = 0; i < RANDOM_VALUE_COUNT; i++) {
    uint64_t bits = prng_next(prng);
    double value = make_double(bits);
    wrong_count += check_any_double(value);

    // From 1 to 52 bits, with the exponent 0, and with the sign.
    uint64_t sign = bits & 0x8000000000000000U;
    uint64_t few_bits = (bits & 0x000fffffffffffffU) >> (prng_next(prng) % 52);
    double tiny_value = make_double(sign | few_bits);
    wrong_count += check_any_double(tiny_value);

    // Up to 8 digits. The last of the three decimals is never 0.
    uint64_t thousandths = 10 * (bits % 10000000) + 1 + bits % 9;
    wrong_count += check_fewest_digits((double)thousandths / 1000.0);

    // From 1 to 53 of the bits, so up to 16 digits.
    uint64_t whole = bits >> (11 + bits % 53);
    wrong_count += check_full_number((int64_t)whole);
  }
  return unit_test_report(language, "random numbers are written short, and whole ones stand in full", wrong_count == 0);
}

/**
 * Check random numbers with both functions that write a double.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_random_numbers(const char *language) {
  struct prng prng = prng_start(RANDOM_SEED);
  size_t failure_count = check_random_doubles(language, &prng);
  failure_count += check_random_short_doubles(language, &prng);
  return failure_count;
}

/**
 * The checks that run in each language.
 */
static size_t (*const checks[])(const char *language) = {
  check_parsed_doubles,
  check_refused_doubles,
  check_parsed_long_doubles,
  check_refused_long_doubles,
  check_largest_long_double,
  check_too_large_long_doubles,
  check_errno,
  check_double_in_text,
  check_long_text,
  check_written_doubles,
  check_short_doubles,
  check_short_forms,
  check_places,
  check_appended_double,
  check_written_long_doubles,
  check_longest_long_double,
  check_random_numbers,
};

/**
 * Run every check in the language that the program has now.
 *
 * @param void *context
 *   The address of the language's name, a const char *.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_language(void *context) {
  const char *const *name = context;
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(checks) / sizeof(checks[0]); i++) {
    failure_count += checks[i](*name);
  }
  return failure_count;
}

/** {@inheritdoc} */
size_t run_number_language_unit_tests(void) {
  static const struct language_case languages[] = {
    {"C", "0.5"},
    {"es_ES.utf8", "0,5"},
    {"de_DE.utf8", "0,5"},
    {"ps_AF.utf8", "0" ARABIC_DECIMAL_SIGN "5"},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(languages) / sizeof(languages[0]); i++) {
    const char *name = languages[i].name;
    failure_count += unit_test_in_language(name, languages[i].half, check_language, &name);
  }
  return failure_count;
}
