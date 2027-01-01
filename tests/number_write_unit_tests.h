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
 * @file number_write_unit_tests.h
 * @brief The tests of str_write_int(), str_write_size() and str_write_long_double().
 *   number_language_unit_tests.h has those of str_write_double() and str_write_short_double(),
 *   and runs each in several languages.
 */

#ifndef NUMBER_WRITE_UNIT_TESTS_H
#define NUMBER_WRITE_UNIT_TESTS_H

#include <stddef.h>

/**
 * Check the texts of str_write_int(), str_write_size() and str_write_long_double(), up to the
 * largest numbers.
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_number_write_unit_tests(void);

#endif // NUMBER_WRITE_UNIT_TESTS_H
