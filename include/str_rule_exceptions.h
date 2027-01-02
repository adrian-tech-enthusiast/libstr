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
 * @file str_rule_exceptions.h
 * @brief The one function of the library that breaks two rules of its code on purpose:
 *   str_format_text().
 *
 * - The rule: a function has a fixed list of parameters, and each has a type. This one takes any
 *   number of values, with "...". C looks at neither their number nor their types.
 * - The rule: all code is C11. This function has an attribute, which isn't. gcc and clang know it,
 *   and compare each value with the format then: a wrong one is a warning of the compiler.
 *
 * The attribute makes the first exception safe. Without the function, each sentence with a value in
 * it needs two calls and a number between them: snprintf(), and str_end_cut_text() with what it
 * returned. Who leaves the second one out can cut a letter with an accent in the middle, and no
 * compiler notices it.
 *
 * No other function of the library may do this, and none stands here but this one. str.h doesn't
 * include this header, so all of str.h is C11, and a program for a compiler that doesn't know the
 * attribute leaves this header out.
 */

#ifndef STR_RULE_EXCEPTIONS_H
#define STR_RULE_EXCEPTIONS_H

#include <stddef.h>

/**
 * Write a sentence with numbers or other values in it into an array, as printf() writes them:
 *
 *   char reason[REASON_SIZE];
 *   str_format_text(reason, sizeof(reason), "the city '%s' has %zu rows", city, row_count);
 *
 * A text that fits is written whole. A longer one ends behind a whole character of UTF-8, and
 * nothing says that its end is missing. So it is for a sentence that a person reads, in an array
 * with room for the longest one. It isn't for a path, a command or the cell of a file, which is a
 * wrong one without its end: str_buffer.h builds a text of any length.
 *
 * When a value can't be written, such as a wide character that the language of the program doesn't
 * have, the text is empty.
 *
 * A text that comes from outside is never the format, because it can hold a "%". Take the format
 * "%s" for it, or str_copy_text_into(). A "%s" never gets NULL, and none of the values may stand in
 * the array itself. A decimal number gets the decimal sign of the language that the program has
 * set: str_write_short_double() always writes a point.
 *
 * @param char *text_out
 *   Receives the sentence, with a closing zero byte. NULL does nothing.
 * @param size_t size
 *   The number of bytes of the array, with the one for the closing zero byte. 0 does nothing. Take
 *   sizeof() of the array for it, not of a pointer to it: sizeof() of a pointer gives the size of
 *   the pointer, not of the array behind it.
 * @param const char *format
 *   The sentence, with a place for each value, as printf() takes it. NULL gives the empty text.
 * @param ...
 *   The values.
 */
__attribute__((format(printf, 3, 4))) void str_format_text(char *text_out, size_t size, const char *format, ...);

#endif // STR_RULE_EXCEPTIONS_H
