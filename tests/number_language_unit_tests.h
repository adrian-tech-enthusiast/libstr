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
 * @file number_language_unit_tests.h
 * @brief The tests of the functions that read and write decimal numbers, in several languages.
 */

#ifndef NUMBER_LANGUAGE_UNIT_TESTS_H
#define NUMBER_LANGUAGE_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the unit tests for str_write_double(), str_write_short_double(), str_write_long_double(),
 * str_buffer_append_double(), str_parse_double(), str_parse_long_double() and
 * str_parse_double_characters() in several languages.
 *
 * The program is set to one language after the other, some of them with another
 * decimal sign than a point. In each one the functions must read the same number from
 * the same text, refuse the same texts, and write the same text for the same
 * number. A language that the machine doesn't have is a failure: .github/build.sh makes
 * each of them. At the end the program has the language "C" again.
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_number_language_unit_tests(void);

#endif // NUMBER_LANGUAGE_UNIT_TESTS_H
