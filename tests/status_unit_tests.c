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
 * @file status_unit_tests.c
 * @brief The tests of the sentences.
 */

#include <stddef.h>
#include <test.h>
#include "../include/str_status_codes.h"
#include "status_unit_tests.h"

/**
 * A status and its sentence.
 */
struct status_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The status.
   *
   * @var enum str_status status.
   */
  enum str_status status;

  /**
   * The sentence that it should have.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Every status, and the numbers on both sides.
 */
static const struct status_case status_cases[] = {
  {"the sentence of STR_OK", STR_OK, "It worked."},
  {"the sentence of STR_BAD_ARGUMENT", STR_BAD_ARGUMENT, "The call is wrong: a pointer is NULL, or an array has no closing zero byte."},
  {"the sentence of STR_NO_MEMORY", STR_NO_MEMORY, "There is not enough memory."},
  {"the sentence of STR_TOO_LARGE", STR_TOO_LARGE, "The number is too large for its type, or the text for its array."},
  {"the sentence of STR_WRONG_FORM", STR_WRONG_FORM, "The text doesn't have the right form."},
  {"the sentence of the number behind the last status", (enum str_status)5, "This number is no status of libstr."},
  {"the sentence of -1", (enum str_status)-1, "This number is no status of libstr."},
};

/** {@inheritdoc} */
size_t run_status_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(status_cases) / sizeof(status_cases[0]); i++) {
    const char *text = str_status_text(status_cases[i].status);
    failure_count += unit_test_text(status_cases[i].name, text, status_cases[i].expected);
  }
  return failure_count;
}
