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
 * @brief Build a text that grows at its end, piece by piece.
 *
 * A buffer remembers a piece that it couldn't take: every later one is left out too, or the text
 * would have a hole. So a program appends as often as it likes, and looks once, at the end:
 *
 *   struct str_buffer *buffer = str_buffer_create(64);
 *   str_buffer_append(buffer, "The price is ");
 *   str_buffer_append_double(buffer, 12.5);
 *   char *text = str_buffer_finish(&buffer);
 *
 * Then text is NULL when anything went wrong, also when there was no memory for the buffer itself.
 */

#ifndef STR_BUFFER_H
#define STR_BUFFER_H

#include <stddef.h>

/**
 * A text that grows. It owns its memory.
 */
struct str_buffer;

/**
 * Create an empty buffer.
 *
 * @param size_t capacity
 *   The number of characters that it has room for at first. It grows when it needs more, so this
 *   only saves time.
 *
 * @return struct str_buffer*
 *   The buffer, which str_buffer_finish() or str_buffer_destroy() frees. NULL when the memory is
 *   missing, or the capacity is too large for a block. Every function below takes that NULL, and
 *   str_buffer_finish() gives NULL then.
 */
struct str_buffer* str_buffer_create(size_t capacity);

/**
 * Append a text.
 *
 * @param struct str_buffer *buffer
 *   The buffer. It gets all of the text, or remembers that it couldn't.
 * @param const char *text
 *   The text. A NULL is a piece that the buffer couldn't take.
 */
void str_buffer_append(struct str_buffer *buffer, const char *text);

/**
 * Append a number of characters, which can be any bytes: the piece of a file, for example.
 *
 * @param struct str_buffer *buffer
 *   The buffer. It gets all of the characters, or remembers that it couldn't.
 * @param const char *characters
 *   The characters. They need no closing zero byte, and one among them is copied like any other. A
 *   NULL is a piece that the buffer couldn't take, also with a length of 0.
 * @param size_t length
 *   How many there are.
 */
void str_buffer_append_characters(struct str_buffer *buffer, const char *characters, size_t length);

/**
 * Append a number, as str_write_double() writes it.
 *
 * @param struct str_buffer *buffer
 *   The buffer. It gets all of the number, or remembers that it couldn't.
 * @param double value
 *   The number.
 */
void str_buffer_append_double(struct str_buffer *buffer, double value);

/**
 * Give the length of the text so far. With zero bytes among its characters, strlen() of the
 * finished text would stop at the first one.
 *
 * @param const struct str_buffer *buffer
 *   The buffer.
 *
 * @return size_t
 *   The number of characters, without the closing zero byte. After a piece that the buffer couldn't
 *   take, it is what stood there before it. 0 when the buffer is NULL.
 */
size_t str_buffer_length(const struct str_buffer *buffer);

/**
 * Finish a buffer: give its text, free the buffer, and set the caller's pointer to NULL.
 *
 * @param struct str_buffer **buffer
 *   The address of the pointer to the buffer. The buffer is gone after the call, also when the
 *   result is NULL. What is called with the pointer afterwards finds no buffer, and does nothing.
 *
 * @return char*
 *   The text with a closing zero byte, which the caller frees with allocator_free(). It is an empty
 *   text when nothing was appended. NULL when a piece is missing, and for NULL or a pointer that is
 *   NULL. With zero bytes among the characters, ask str_buffer_length() before this call.
 */
char* str_buffer_finish(struct str_buffer **buffer);

/**
 * Free a buffer with its text, when nobody wants the text any more, and set the caller's pointer
 * to NULL.
 *
 * @param struct str_buffer **buffer
 *   The address of the pointer to the buffer. NULL is allowed, and so is a pointer that is NULL:
 *   nothing happens then.
 */
void str_buffer_destroy(struct str_buffer **buffer);

#endif // STR_BUFFER_H
