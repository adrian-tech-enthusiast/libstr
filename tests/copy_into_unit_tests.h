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
 * @file copy_into_unit_tests.h
 * @brief The tests of the copies into an array, and of a text that snprintf() has cut.
 */

#ifndef COPY_INTO_UNIT_TESTS_H
#define COPY_INTO_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the unit tests for str_copy_text_into(), str_copy_characters_into(), str_append_text_into(),
 * str_end_cut_text() and str_end_text().
 *
 * They copy, append and cut texts whose characters have one byte to four bytes, and some that are
 * no UTF-8, with each length and each size.
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_copy_into_unit_tests(void);

#endif // COPY_INTO_UNIT_TESTS_H
