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
 * @file character_unit_tests.h
 * @brief The tests of characters in UTF-8: one written, their number, a text cut or copied
 *   between two of them, control characters, and the byte-order mark.
 */

#ifndef CHARACTER_UNIT_TESTS_H
#define CHARACTER_UNIT_TESTS_H

/**
 * Run the unit tests for str_write_utf8(), str_count_characters(), str_text_end(),
 * str_text_start(), str_copy_text_into(), str_copy_characters_into(), str_end_cut_text(),
 * str_control_length(),
 * str_replace_controls() and str_byte_order_mark_length().
 *
 * They check the bytes on both sides of each limit of UTF-8, the numbers that
 * are no characters, the end and the start of a text for each length, a copy of it with
 * each size, and every character with one byte or two as a control character.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_character_unit_tests(void);

#endif // CHARACTER_UNIT_TESTS_H
