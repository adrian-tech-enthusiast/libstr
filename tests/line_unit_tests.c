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
 * @file line_unit_tests.c
 * @brief The tests of str_take_line().
 */

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include "../include/str_reader.h"
#include "line_unit_tests.h"

/**
 * The most lines of a case, and the room for its text and for the name of a check.
 */
#define MOST_LINES 3
#define TEXT_SIZE 32
#define NAME_SIZE 128

/**
 * A text with its lines.
 */
struct line_case {

  /**
   * What the case is.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text.
   *
   * @var const char text[TEXT_SIZE].
   */
  const char text[TEXT_SIZE];

  /**
   * The number of its lines.
   *
   * @var size_t line_count.
   */
  size_t line_count;

  /**
   * The lines, without their line ends.
   *
   * @var const char *lines[MOST_LINES].
   */
  const char *lines[MOST_LINES];

  /**
   * What is left when no line comes any more.
   *
   * @var const char *rest.
   */
  const char *rest;
};

/**
 * The texts.
 */
static const struct line_case line_cases[] = {
  {"one line", "abc\n", 1, {"abc"}, ""},
  {"three lines", "a\nbc\ndef\n", 3, {"a", "bc", "def"}, ""},
  {"empty lines at each place", "\nabc\n\n", 3, {"", "abc", ""}, ""},
  {"a carriage return stays in the line", "abc\r\n\r\n", 2, {"abc\r", "\r"}, ""},
  {"a carriage return alone ends no line", "abc\rdef", 0, {NULL}, "abc\rdef"},
  {"a last line without a line end", "abc\nde", 1, {"abc"}, "de"},
  {"a zero byte ends the text", "abc\nde\0fgh\n", 1, {"abc"}, "de"},
  {"no line end at all", "abc", 0, {NULL}, "abc"},
  {"the empty text", "", 0, {NULL}, ""},
};

/**
 * Take every line of a text, and one more that isn't there.
 *
 * @param const struct line_case *known
 *   The text with its lines.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_lines(const struct line_case *known) {
  char text[TEXT_SIZE];
  memcpy(text, known->text, sizeof(text));
  char *rest = text;
  size_t failure_count = 0;
  for (size_t i = 0; i < known->line_count; i++) {
    const char *expected_place = rest;
    const char *line = str_take_line(&rest);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "str_take_line(): %s, line %zu", known->name, i + 1);
    failure_count += unit_test_text(name, line, known->lines[i]);
    failure_count += unit_test_report(name, "it stands where it stood in the text", line == expected_place);
  }
  const char *place_before = rest;
  const char *no_line = str_take_line(&rest);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "str_take_line(): %s, behind the lines", known->name);
  failure_count += unit_test_report(name, "there is no line, and the rest stays where it is", no_line == NULL && rest == place_before);
  return failure_count + unit_test_text(name, rest, known->rest);
}

/**
 * Check the calls without a text.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_missing_text(void) {
  char *rest = NULL;
  const char *without_place = str_take_line(NULL);
  const char *without_text = str_take_line(&rest);
  size_t failure_count = unit_test_report("str_take_line()", "no place for the rest", without_place == NULL);
  return failure_count + unit_test_report("str_take_line()", "no text", without_text == NULL && rest == NULL);
}

/** {@inheritdoc} */
size_t run_line_unit_tests(void) {
  size_t failure_count = check_missing_text();
  for (size_t i = 0; i < sizeof(line_cases) / sizeof(line_cases[0]); i++) {
    failure_count += check_lines(&line_cases[i]);
  }
  return failure_count;
}
