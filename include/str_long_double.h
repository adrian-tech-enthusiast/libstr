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
 * @file str_long_double.h
 * @brief Write a long double as a text, and read one from a text. strutils.h doesn't include this
 *   header.
 */

#ifndef STR_LONG_DOUBLE_H
#define STR_LONG_DOUBLE_H

#include "str_status_codes.h"

/**
 * Write a long double as a text for a person to read.
 *
 * It has 13 decimals, and no exponent. So a number loses its later digits, and a small
 * one becomes 0, with its sign: -1e-20 is "-0.0000000000000". For a text that a program
 * reads back, take st_write_double().
 *
 * The decimal sign is a point, whatever language the program has set. Infinity and
 * "not a number" become "inf" and "nan", the second one always without a sign.
 *
 * @param long double value
 *   The number.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(). NULL when the memory is
 *   missing.
 */
char* st_ldtos(long double value);

/**
 * Read a decimal number from a whole text as a long double, or refuse the text. In everything but
 * the type it is like st_parse_double().
 *
 * @param const char *text
 *   The text, with its closing zero byte.
 * @param long double *value_out
 *   Receives the number, on success only.
 *
 * @return enum st_status
 *   As for st_parse_double().
 */
enum st_status st_parse_long_double(const char *text, long double *value_out);

#endif // STR_LONG_DOUBLE_H
