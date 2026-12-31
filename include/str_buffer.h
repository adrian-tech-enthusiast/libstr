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
 * @file str_buffer.h
 * @brief Build a text that grows at its end.
 */

#ifndef STR_BUFFER_H
#define STR_BUFFER_H

#include <stddef.h>

/**
 * A text that grows at its end, piece by piece. It owns its memory.
 *
 * It remembers a refused piece: every later one is refused too, until
 * st_buffer_take_text() gives NULL. Otherwise the text would have a hole. So a program
 * can append as often as it likes, and look once, at the end:
 *
 *   struct st_buffer *buffer = st_buffer_create(64);
 *   st_buffer_append(buffer, "The price is ");
 *   st_buffer_append_double(buffer, 12.5);
 *   char *text = st_buffer_take_text(buffer);
 *   st_buffer_destroy(buffer);
 *
 * Then text is NULL when anything went wrong, also when there was no memory for the
 * buffer itself.
 */
struct st_buffer;

/**
 * Create an empty buffer.
 *
 * @param size_t capacity
 *   The number of characters that it has room for at first. It grows when it needs
 *   more, so this only saves time.
 *
 * @return struct st_buffer*
 *   The buffer, which st_buffer_destroy() frees. NULL when the memory is missing, or
 *   the capacity is too large for a block. Every function below takes that NULL, and
 *   refuses.
 */
struct st_buffer* st_buffer_create(size_t capacity);

/**
 * Free a buffer, with the text that nobody took.
 *
 * @param struct st_buffer *buffer
 *   The buffer; nothing happens when it is NULL.
 */
void st_buffer_destroy(struct st_buffer *buffer);

/**
 * Append a text.
 *
 * @param struct st_buffer *buffer
 *   The buffer. It gets all of the text or nothing.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, the memory is missing, or an earlier piece
 *   was refused.
 */
int st_buffer_append(struct st_buffer *buffer, const char *text);

/**
 * Append a text between two double quotes. A quote inside the text stays as it is.
 *
 * @param struct st_buffer *buffer
 *   The buffer. It gets the text with both quotes or nothing.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, the memory is missing, or an earlier piece
 *   was refused.
 */
int st_buffer_append_quoted(struct st_buffer *buffer, const char *text);

/**
 * Append a number, as st_write_double() writes it.
 *
 * @param struct st_buffer *buffer
 *   The buffer. It gets all of the number or nothing.
 * @param double value
 *   The number.
 *
 * @return int
 *   0 on success. 1 when the buffer is NULL, the memory is missing, or an earlier
 *   piece was refused.
 */
int st_buffer_append_double(struct st_buffer *buffer, double value);

/**
 * Take the text out of a buffer. The buffer is empty then in every case, also after a
 * piece that was refused, and can build another one.
 *
 * @param struct st_buffer *buffer
 *   The buffer.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(). It is an empty text when
 *   nothing was appended. NULL when a piece was refused, the buffer is NULL, or the
 *   memory is missing.
 */
char* st_buffer_take_text(struct st_buffer *buffer);

#endif // STR_BUFFER_H
