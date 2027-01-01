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
 * @file buffer.c
 * @brief Build a text that grows at its end. number_write.c writes the numbers in it.
 *
 * Each piece asks make_room() first. A piece that finds no room is remembered, and every later one
 * is left out too. So the caller can append many pieces, and str_buffer_finish() tells the end.
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <allocator.h>
#include <num.h>
#include "../include/str_buffer.h"
#include "../include/str_number.h"
#include "../include/str_status_codes.h"

/**
 * A text that grows, and the room that it has.
 */
struct str_buffer {

  /**
   * The text. It has its closing zero byte from the first piece on. NULL while there is no block.
   *
   * @var char *text.
   */
  char *text;

  /**
   * The length of the text, without its closing zero byte.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * The size of the block: the text, its closing zero byte, and the room behind them.
   *
   * @var size_t size.
   */
  size_t size;

  /**
   * True when a piece was refused, and the text has a hole.
   *
   * @var bool is_refused.
   */
  bool is_refused;
};

/**
 * Give the text a larger block.
 *
 * @param struct str_buffer *buffer
 *   The buffer. It changes on success only.
 * @param size_t added_length
 *   The number of characters that must fit behind the text.
 *
 * @return enum str_status
 *   STR_OK, or STR_NO_MEMORY, also when the text would be too long for a block.
 */
static enum str_status grow(struct str_buffer *buffer, size_t added_length) {
  // The new length and its closing zero byte must fit a size_t.
  if (added_length >= SIZE_MAX - buffer->length) {
    return STR_NO_MEMORY;
  }
  size_t needed_size = buffer->length + added_length + 1;

  // Twice the room, so that many small pieces cost few new blocks. It can't wrap
  // around, because a block of the old size exists.
  size_t doubled_size = buffer->size * 2;
  size_t size = num_larger_size(needed_size, doubled_size);
  char *text = allocator_resize(buffer->text, size, sizeof(char));
  if (text == NULL) {
    return STR_NO_MEMORY;
  }
  buffer->text = text;
  buffer->size = size;
  return STR_OK;
}

/**
 * Make room for one piece. When there is none, this piece and every later one are left out.
 *
 * @param struct str_buffer *buffer
 *   The buffer.
 * @param size_t length
 *   The number of characters of the piece.
 *
 * @return enum str_status
 *   STR_OK when there is room for it and for the closing zero byte, otherwise STR_NO_MEMORY.
 */
static enum str_status make_room(struct str_buffer *buffer, size_t length) {
  if (buffer->is_refused) {
    return STR_NO_MEMORY;
  }
  if (length < buffer->size - buffer->length) {
    return STR_OK;
  }
  enum str_status status = grow(buffer, length);
  buffer->is_refused = (status != STR_OK);
  return status;
}

/** {@inheritdoc} */
struct str_buffer* str_buffer_create(size_t capacity) {
  struct str_buffer *buffer = allocator_allocate_zeroed(1, sizeof(*buffer));
  if (buffer == NULL) {
    return NULL;
  }
  if (make_room(buffer, capacity) != STR_OK) {
    str_buffer_destroy(&buffer);
    return NULL;
  }
  return buffer;
}

/** {@inheritdoc} */
void str_buffer_append(struct str_buffer *buffer, const char *text) {
  size_t length = (text != NULL) ? strlen(text) : 0;
  str_buffer_append_characters(buffer, text, length);
}

/** {@inheritdoc} */
void str_buffer_append_characters(struct str_buffer *buffer, const char *characters, size_t length) {
  if (buffer == NULL) {
    return;
  }
  if (characters == NULL) {
    buffer->is_refused = true;
    return;
  }

  // Before anything is read: a length that no block can have is a hole too.
  if (make_room(buffer, length) != STR_OK) {
    return;
  }
  memcpy(&buffer->text[buffer->length], characters, length);
  buffer->length += length;
  buffer->text[buffer->length] = '\0';
}

/** {@inheritdoc} */
size_t str_buffer_length(const struct str_buffer *buffer) {
  return (buffer != NULL) ? buffer->length : 0;
}

/** {@inheritdoc} */
void str_buffer_append_double(struct str_buffer *buffer, double value) {
  char text[STR_DOUBLE_TEXT_SIZE];
  str_write_double(value, text);
  str_buffer_append(buffer, text);
}

/**
 * Give the text of a buffer, and free the buffer.
 *
 * @param struct str_buffer *buffer
 *   The buffer, which is there.
 *
 * @return char*
 *   The text, which the caller frees. NULL when a piece is missing.
 */
static char* take_text(struct str_buffer *buffer) {
  // Without any piece, the block has no closing zero byte yet.
  str_buffer_append(buffer, "");
  char *text = buffer->text;

  // A text with a hole goes: nobody could see that something is missing.
  if (buffer->is_refused) {
    allocator_free(text);
    text = NULL;
  }
  allocator_free(buffer);
  return text;
}

/** {@inheritdoc} */
char* str_buffer_finish(struct str_buffer **buffer) {
  if (buffer == NULL || *buffer == NULL) {
    return NULL;
  }
  struct str_buffer *finished = *buffer;
  *buffer = NULL;
  return take_text(finished);
}

/** {@inheritdoc} */
void str_buffer_destroy(struct str_buffer **buffer) {
  if (buffer == NULL || *buffer == NULL) {
    return;
  }
  allocator_free((*buffer)->text);
  allocator_free(*buffer);
  *buffer = NULL;
}
