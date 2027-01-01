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
 * @file number_write_unit_tests.c
 * @brief The tests of str_write_int() and str_write_long_double(). number_language_unit_tests.c
 *   has those of str_write_double() and str_write_short_double(), and runs each in several
 *   languages.
 */

#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include "../include/str_long_double.h"
#include "../include/str_number.h"
#include "../include/str_status_codes.h"
#include "number_write_unit_tests.h"

/**
 * Room for the name of a check: a few words, and the text of a number.
 */
#define NAME_SIZE 128

/**
 * An int and its text.
 */
struct int_case {

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The number.
   *
   * @var int value.
   */
  int value;
};

/**
 * A long double and its text.
 */
struct long_double_case {

  /**
   * The text, with 13 decimals.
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
 * Check the texts of str_write_int().
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_ints(void) {
  static const struct int_case cases[] = {
    {"0", 0},
    {"-123", -123},
    {"456", 456},
    {"2147483647", INT_MAX},
    {"-2147483648", INT_MIN},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    char text[STR_INT_TEXT_SIZE] = "";
    str_write_int(cases[i].value, text);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "str_write_int(): %s is written", cases[i].text);
    failure_count += unit_test_text(name, text, cases[i].text);
  }
  return failure_count;
}

/**
 * Check the text of one long double.
 *
 * @param long double value
 *   The number.
 * @param const char *expected_text
 *   The text that is right.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_long_double(long double value, const char *expected_text) {
  char text[STR_LONG_DOUBLE_TEXT_SIZE] = "";
  enum str_status status = str_write_long_double(value, text);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "str_write_long_double(): %Lg becomes %s", value, expected_text);
  size_t failure_count = unit_test_text(name, text, expected_text);
  (void)snprintf(name, sizeof(name), "it says that %Lg is written", value);
  return failure_count + unit_test_report("str_write_long_double()", name, status == STR_OK);
}

/**
 * Check the texts of str_write_long_double().
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_long_doubles(void) {
  static const struct long_double_case cases[] = {
    {"0.0000000000000", 0.0L},
    {"-123.4561295663786", -123.4561295663786L},
    {"789.0123456788999", 789.0123456788999L},
    {"118.0472176809648", 118.0472176809648L},
    {"-118.0472176809648", -118.0472176809648L},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_long_double(cases[i].value, cases[i].text);
  }
  return failure_count;
}

/**
 * Check that a number too small for 13 decimals becomes 0, with its sign.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_small_long_doubles(void) {
  size_t failure_count = check_long_double(1e-20L, "0.0000000000000");
  failure_count += check_long_double(-1e-20L, "-0.0000000000000");
  return failure_count;
}

/**
 * Check that one of the two largest long doubles is written to its end.
 *
 * @param long double value
 *   The number, which has 4933 digits before its point.
 * @param const char *beginning
 *   How its text has to begin.
 * @param size_t expected_length
 *   The number of characters that it has to have.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_largest(long double value, const char *beginning, size_t expected_length) {
  char text[STR_LONG_DOUBLE_TEXT_SIZE] = "";
  enum str_status status = str_write_long_double(value, text);
  size_t length = strlen(text);
  size_t beginning_length = strlen(beginning);
  const char *decimals = strchr(text, '.');
  bool begins_right = (strncmp(text, beginning, beginning_length) == 0);
  bool ends_right = decimals != NULL && strcmp(decimals, ".0000000000000") == 0;
  bool is_right = begins_right && ends_right && length == expected_length;
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "the number that begins with %s has %zu characters (%zu)", beginning, expected_length, length);
  return unit_test_report("str_write_long_double()", name, status == STR_OK && is_right);
}

/**
 * Check both of the largest long doubles.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_largest_long_doubles(void) {
  // The digits before the point, the point, and 13 decimals. The sign is one more.
  size_t failure_count = check_largest(LDBL_MAX, "118973149535723", 4933 + 1 + 13);
  failure_count += check_largest(-LDBL_MAX, "-118973149535723", 1 + 4933 + 1 + 13);
  return failure_count;
}

/**
 * Count the bytes behind a text that are no longer the '#' that the test put there.
 *
 * @param const char *place
 *   The place of the text, which was full of '#' before the text was written.
 * @param size_t size
 *   The size of the place.
 *
 * @return size_t
 *   The number of changed bytes behind the closing zero byte of the text; size when the text has
 *   no end in the place.
 */
static size_t count_written_behind(const char *place, size_t size) {
  const char *end = memchr(place, '\0', size);
  if (end == NULL) {
    return size;
  }
  size_t count = 0;
  size_t first = (size_t)(end - place) + 1;
  for (size_t i = first; i < size; i++) {
    count += (place[i] != '#') ? 1 : 0;
  }
  return count;
}

/**
 * Check that str_write_int() writes the end of its text, and nothing behind it. The place is full
 * of another byte before the call: a place of zeros has the end already, and hides a text that
 * was written without it.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_int_place(void) {
  // One byte more holds an end for the comparison, whatever the function writes.
  char text[STR_INT_TEXT_SIZE + 1];
  memset(text, '#', STR_INT_TEXT_SIZE);
  text[STR_INT_TEXT_SIZE] = '\0';
  str_write_int(-15, text);
  size_t changed_count = count_written_behind(text, STR_INT_TEXT_SIZE);
  size_t failure_count = unit_test_text("str_write_int(): -15 in a place that was full of another byte", text, "-15");
  return failure_count + unit_test_report("str_write_int()", "nothing behind the text is written", changed_count == 0);
}

/**
 * Check that str_write_long_double() writes the end of its text, and nothing behind it, in the
 * same way.
 *
 * @param long double value
 *   The number.
 * @param const char *expected_text
 *   The text that is right.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_long_double_place(long double value, const char *expected_text) {
  // One byte more holds an end for the comparison, whatever the function writes.
  char text[STR_LONG_DOUBLE_TEXT_SIZE + 1];
  memset(text, '#', STR_LONG_DOUBLE_TEXT_SIZE);
  text[STR_LONG_DOUBLE_TEXT_SIZE] = '\0';
  enum str_status status = str_write_long_double(value, text);
  size_t changed_count = count_written_behind(text, STR_LONG_DOUBLE_TEXT_SIZE);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "str_write_long_double(): %s in a place that was full of another byte", expected_text);
  size_t failure_count = unit_test_text(name, text, expected_text);
  (void)snprintf(name, sizeof(name), "nothing behind %s is written, and the status says that it is there", expected_text);
  return failure_count + unit_test_report("str_write_long_double()", name, status == STR_OK && changed_count == 0);
}

/**
 * Check the places of str_write_int() and str_write_long_double(). number_language_unit_tests.c
 * does it for the two functions that write a double.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_places(void) {
  size_t failure_count = check_int_place();
  failure_count += check_long_double_place(-1.5L, "-1.5000000000000");

  // "Not a number" has a way of its own through the function.
  return failure_count + check_long_double_place((long double)NAN, "nan");
}

/**
 * Check a call without a place for the text.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_no_place(void) {
  enum str_status status = str_write_long_double(1.5L, NULL);
  size_t failure_count = unit_test_report("str_write_long_double()", "no place for the text is refused", status == STR_BAD_ARGUMENT);
  status = str_write_long_double((long double)NAN, NULL);
  return failure_count + unit_test_report("str_write_long_double()", "no place for \"not a number\" is refused too", status == STR_BAD_ARGUMENT);
}

/** {@inheritdoc} */
size_t run_number_write_unit_tests(void) {
  size_t failure_count = check_ints();
  failure_count += check_long_doubles();
  failure_count += check_small_long_doubles();
  failure_count += check_largest_long_doubles();
  failure_count += check_places();
  failure_count += check_no_place();
  return failure_count;
}
