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
 * @file string_copy_unit_tests.h
 * @brief The tests of the copies of a text, and of the function that frees an array of them.
 */

#ifndef STRING_COPY_UNIT_TESTS_H
#define STRING_COPY_UNIT_TESTS_H

/**
 * Check that st_copy_string(), st_copy_characters() and st_copy_optional_string() give a text
 * of its own, what they refuse, and that st_free_texts() frees every text of an array.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_string_copy_unit_tests(void);

#endif // STRING_COPY_UNIT_TESTS_H
