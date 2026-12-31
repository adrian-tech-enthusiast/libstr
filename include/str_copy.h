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
 * @file str_copy.h
 * @brief Copy a text to new memory, or into an array that is there.
 */

#ifndef STR_COPY_H
#define STR_COPY_H

#include <stddef.h>
#include "str_status_codes.h"

/**
 * Copy a text to a new block.
 *
 * The function is plain C11, so callers need no POSIX string function.
 *
 * @param const char *string
 *   The text.
 *
 * @return char*
 *   The copy with its closing zero byte, which the caller frees with allocator_free(). NULL
 *   when string is NULL, or the memory is missing.
 */
char* st_copy_string(const char *string);

/**
 * Copy the first characters of a text to a new block, and add a closing zero byte.
 *
 * A zero byte among these characters is copied like any other character.
 *
 * @param const char *text
 *   The text. It doesn't need a closing zero byte.
 * @param size_t length
 *   The number of characters to copy. The text must have as many.
 *
 * @return char*
 *   The copy, which the caller frees with allocator_free(). NULL when text is NULL,
 *   the length is too large for a block, or the memory is missing.
 */
char* st_copy_characters(const char *text, size_t length);

/**
 * Copy a text that may be missing: a field of a struct that can stay empty, for example.
 *
 * st_copy_string() gives NULL for no text and for no memory. Here the two are different.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param char **copy_out
 *   Receives the copy, which the caller frees with allocator_free(). It receives NULL when there is
 *   no text, and when the memory is missing.
 *
 * @return enum st_status
 *   ST_OK, also without a text; ST_NO_MEMORY; ST_BAD_ARGUMENT when copy_out is NULL.
 */
enum st_status st_copy_optional_string(const char *text, char **copy_out);

/**
 * Copy a text into an array, or as much of its start as fits.
 *
 * A text that fits is copied whole, whatever its bytes are: the name of an old file, for
 * example, can be no UTF-8. Only a text that is too long is cut, and then no character of UTF-8
 * is cut in the middle: like st_text_start(), it leaves the whole character away.
 *
 * @param const char *text
 *   The text. It needs no closing zero byte when it has as many bytes as length says. It may
 *   stand in the array itself.
 * @param size_t length
 *   How many bytes the text has. A text with a closing zero byte ends there at the latest, so
 *   SIZE_MAX stands for the whole of it.
 * @param char *copy
 *   Receives the text or its start, with a closing zero byte.
 * @param size_t size
 *   The number of bytes at copy, with the one for the closing zero byte.
 *
 * @return int
 *   0 when the whole text was copied. 1 when something is missing at the end; with a size of 0,
 *   nothing was written. Also 1 when text or copy is NULL: a NULL text gives an empty copy.
 */
int st_copy_start(const char *text, size_t length, char *copy, size_t size);

/**
 * Free the texts of an array, and the array itself.
 *
 * @param char **texts
 *   The array. It and each of its texts came from the allocator, as the copies of
 *   st_copy_string() do. A place without a text holds NULL. An array that is NULL has nothing
 *   to free.
 * @param size_t count
 *   How many places it has.
 */
void st_free_texts(char **texts, size_t count);

#endif // STR_COPY_H
