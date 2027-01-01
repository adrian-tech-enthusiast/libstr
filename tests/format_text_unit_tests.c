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
 * @file format_text_unit_tests.c
 * @brief The tests of sentences with values.
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <wchar.h>
#include <allocator.h>
#include <test.h>
#include "../include/str_rule_exceptions.h"
#include "format_text_unit_tests.h"
#include "planned_print.h"

/**
 * What an array holds before a test writes to it.
 */
#define EARLIER_TEXT "earlier"

/**
 * A text as the only value, and what stands in an array of a size.
 */
struct format_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The value.
   *
   * @var const char *value.
   */
  const char *value;

  /**
   * The size of the array.
   *
   * @var size_t size.
   */
  size_t size;

  /**
   * What stands there.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * The cases. What fits stays as it is, also when it isn't UTF-8.
 */
static const struct format_case format_cases[] = {
  {"a text that fits", "caf\xC3\xA9", 20, "caf\xC3\xA9"},
  {"a text that fills the array", "caf\xC3\xA9", 6, "caf\xC3\xA9"},
  {"a text with one byte too many", "cafe", 4, "caf"},
  {"a cut behind a character of two bytes", "a\xC3\xA9" "b", 4, "a\xC3\xA9"},
  {"a cut behind the first of two bytes", "caf\xC3\xA9", 5, "caf"},
  {"a cut behind the first of three bytes", "a\xE2\x82\xAC", 3, "a"},
  {"a cut behind the second of three bytes", "a\xE2\x82\xAC", 4, "a"},
  {"a cut behind the first of four bytes", "a\xF0\x9F\x98\x80", 3, "a"},
  {"a cut behind the second of four bytes", "a\xF0\x9F\x98\x80", 4, "a"},
  {"a cut behind the third of four bytes", "a\xF0\x9F\x98\x80", 5, "a"},
  {"a text of Latin-1 that fits", "caf\xE9", 5, "caf\xE9"},
  {"room for the closing zero byte alone", "cafe", 1, ""},
  {"an empty text", "", 1, ""},
  {"a value with the marks of a format", "100 %s %n", 20, "100 %s %n"},
};

/**
 * Write a text as the only value. One that is NULL stands for a format that is NULL.
 *
 * @param char *text_out
 *   Receives it.
 * @param size_t size
 *   The size of the array.
 * @param const char *value
 *   The text, or NULL.
 */
static void format_value(char *text_out, size_t size, const char *value) {
  str_format_text(text_out, size, (value == NULL) ? NULL : "%s", value);
}

/**
 * Write one value into a block of its size, so the memory checks see a byte behind its end.
 *
 * @param const struct format_case *format_case
 *   The case.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_case(const struct format_case *format_case) {
  char *text = allocator_allocate(format_case->size, sizeof(*text));
  if (text == NULL) {
    return unit_test_report("allocator_allocate()", "a block for the test", false);
  }
  memset(text, '#', format_case->size);
  format_value(text, format_case->size, format_case->value);
  size_t failure_count = unit_test_text("str_format_text()", text, format_case->expected);
  allocator_free(text);
  return failure_count;
}

/**
 * Write values that printf() can't write: a wide character that the language "C" doesn't have, and
 * a number whose writing fails behind its first digits.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refused_values(void) {
  char text[20] = EARLIER_TEXT;
  str_format_text(text, sizeof(text), "%s %lc", "price", (wint_t)0x20AC);
  size_t failure_count = unit_test_text("str_format_text(): a wide character that can't be written", text, "");
  if (fail_prints() != 0) {
    return failure_count; // Another C library can't be made to fail.
  }
  str_format_text(text, sizeof(text), "%s %f", "price", 1.5);
  allow_prints();
  failure_count += unit_test_text("str_format_text(): a number that can't be written", text, "");
  str_format_text(text, sizeof(text), "%s %f", "price", 1.5);
  return failure_count + unit_test_text("str_format_text(): the same number afterwards", text, "price 1.500000");
}

/**
 * Write a text that is too long into the first bytes of an array. What stands behind them stays.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_byte_behind(void) {
  char text[] = EARLIER_TEXT;
  format_value(text, 4, "cafe");
  size_t failure_count = unit_test_text("str_format_text(): the first bytes of an array", text, "caf");
  return failure_count + unit_test_text("str_format_text(): what stands behind its room", &text[4], "ier");
}

/**
 * Leave out the array, its room, or the format.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_missing_arguments(void) {
  char text[] = EARLIER_TEXT;
  format_value(text, 0, "a");
  size_t failure_count = unit_test_text("str_format_text(): a size of 0 does nothing", text, EARLIER_TEXT);
  format_value(text, 0, NULL);
  failure_count += unit_test_text("str_format_text(): a size of 0 and no format", text, EARLIER_TEXT);
  format_value(text, sizeof(text), NULL);
  failure_count += unit_test_text("str_format_text(): no format gives the empty text", text, "");

  // It may not crash.
  format_value(NULL, sizeof(text), "a");
  format_value(NULL, sizeof(text), NULL);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_format_text_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(format_cases) / sizeof(format_cases[0]); i++) {
    unit_test_begin_case(format_cases[i].name);
    failure_count += check_case(&format_cases[i]);
  }
  unit_test_end_case();
  char reason[40];
  size_t row_count = 12;
  str_format_text(reason, sizeof(reason), "the city '%s' has %zu rows, %c%d%%", "Bonn", row_count, '+', 5);
  failure_count += unit_test_text("str_format_text(): values of several types", reason, "the city 'Bonn' has 12 rows, +5%");
  failure_count += check_refused_values();
  failure_count += check_byte_behind();
  return failure_count + check_missing_arguments();
}
