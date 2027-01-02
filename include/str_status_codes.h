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
 * @file str_status_codes.h
 * @brief Everything that a call of this library can answer, and a sentence for each answer.
 *
 * A function that gives a text isn't among them, such as str_copy_text(): it gives NULL when it
 * can't.
 */

#ifndef STR_STATUS_CODES_H
#define STR_STATUS_CODES_H

/**
 * How a call ended. Only after the first answer it has given its whole result.
 */
enum str_status {

  /**
   * It worked.
   */
  STR_OK = 0,

  /**
   * The call is wrong: a pointer is NULL, or an array has no closing zero byte.
   */
  STR_BAD_ARGUMENT = 1,

  /**
   * There is not enough memory. The same call can work the next time.
   */
  STR_NO_MEMORY = 2,

  /**
   * The text is a number, but its type can't hold one this large, such as "1e999" for a double. Or
   * the text is too long for its array.
   */
  STR_TOO_LARGE = 3,

  /**
   * The text isn't what it should be: "", "1e" and "5em" are no numbers.
   */
  STR_WRONG_FORM = 4,
};

/**
 * Give the sentence for a status, for a message of the program.
 *
 * @param enum str_status status
 *   The status.
 *
 * @return const char*
 *   The sentence, in English and with its point. It stays as long as the program. A number that is
 *   no status has a sentence too, and never gives NULL.
 */
const char* str_status_text(enum str_status status);

#endif // STR_STATUS_CODES_H
