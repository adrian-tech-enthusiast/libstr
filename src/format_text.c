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
 * @file format_text.c
 * @brief Write a sentence with values into an array.
 */

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include "../include/str_copy.h"
#include "../include/str_rule_exceptions.h"

/** {@inheritdoc} */
void str_format_text(char *text_out, size_t size, const char *format, ...) {
  if (text_out == NULL || size == 0) {
    return;
  }
  if (format == NULL) {
    text_out[0] = '\0';
    return;
  }
  va_list values;
  va_start(values, format);
  int length = vsnprintf(text_out, size, format, values);
  va_end(values);
  str_end_cut_text(text_out, size, length);
}
