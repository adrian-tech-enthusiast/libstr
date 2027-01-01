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
 * @file number_read_unit_tests.h
 * @brief The tests of the functions that read a number from a text, and of the ones that know its
 *   digits.
 */

#ifndef NUMBER_READ_UNIT_TESTS_H
#define NUMBER_READ_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the unit tests for str_parse_size(), str_parse_plain_size(), str_parse_positive_size(),
 * str_parse_double(), str_parse_long_double(), str_hexadecimal_value(), str_is_digit() and
 * str_digits_length().
 *
 * The tests check the limits of the functions, a wrong character at each place, and that a
 * refused text leaves the caller's value alone. Random texts compare str_parse_double() with
 * a second check of the form of a number. Every char has its value as a hexadecimal digit.
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_number_read_unit_tests(void);

#endif // NUMBER_READ_UNIT_TESTS_H
