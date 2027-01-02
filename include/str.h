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
 * @file str.h
 * @brief All that this library does with texts.
 *
 * It includes the headers of the library, one for each subject. A program that needs one alone can
 * include that one:
 * 1. str_status_codes.h has the answers of the calls that can fail.
 * 2. str_question.h asks a text: is it empty, does it begin with another one, is it in a list?
 * 3. str_number.h converts between numbers and texts.
 * 4. str_copy.h copies texts, to new memory or into an array.
 * 5. str_buffer.h builds a text that grows.
 * 6. str_reader.h reads a text line by line.
 *
 * str_long_double.h and str_rule_exceptions.h are for a program that asks for them.
 *
 * Every block that these functions give comes from liballocator. The caller gives it back with
 * allocator_free(), and never with free().
 *
 * The library keeps nothing between two calls, so several threads can use it at the same time, each
 * with texts, buffers and readers of its own.
 */

#ifndef STR_H
#define STR_H

#include "str_buffer.h"
#include "str_copy.h"
#include "str_number.h"
#include "str_question.h"
#include "str_reader.h"
#include "str_status_codes.h"

#endif // STR_H
