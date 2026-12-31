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
 * @brief Write a long double as a text, and read one from a text. str.h doesn't include this
 *   header.
 */

#ifndef STR_LONG_DOUBLE_H
#define STR_LONG_DOUBLE_H

#include <float.h>
#include "str_status_codes.h"

/**
 * Room for the text of any long double that str_write_long_double() writes: the sign, all digits of
 * the largest one before the point, the point, 13 decimals and the closing zero byte.
 */
#define STR_LONG_DOUBLE_TEXT_SIZE (LDBL_MAX_10_EXP + 17)

/**
 * Write a long double as a text for a person to read.
 *
 * It has 13 decimals, and no exponent. So a number loses its later digits, and a small one becomes
 * 0, with its sign: -1e-20 is "-0.0000000000000". For a text that a program reads back, take
 * str_write_double(). Infinity and "not a number" become "inf" and "nan", the second one always
 * without a sign.
 *
 * @param long double value
 *   The number.
 * @param char text_out[STR_LONG_DOUBLE_TEXT_SIZE]
 *   Receives the text with its closing zero byte, on success only. The compiler can't see how much
 *   room is behind a plain char *.
 *
 * @return enum str_status
 *   STR_OK. STR_BAD_ARGUMENT without a place. STR_NO_MEMORY when printf() has none: it needs some
 *   for a number with very many digits.
 */
enum str_status str_write_long_double(long double value, char text_out[STR_LONG_DOUBLE_TEXT_SIZE]);

/**
 * Read a decimal number from a whole text as a long double, or refuse the text. In everything but
 * the type it is like str_parse_double().
 *
 * @param const char *text
 *   The text, with its closing zero byte.
 * @param long double *value_out
 *   Receives the number, on success only.
 *
 * @return enum str_status
 *   As for str_parse_double().
 */
enum str_status str_parse_long_double(const char *text, long double *value_out);

#endif // STR_LONG_DOUBLE_H
