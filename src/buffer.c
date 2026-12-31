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
 * Each piece asks make_room() first. A piece that finds no room is remembered, and every later
 * one is refused too, so the caller can append many pieces and look once.
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <allocator.h>
#include <num.h>
#include "../include/str_buffer.h"
#include "../include/str_number.h"

/**
 * A text that grows, and the room that it has.
 */
struct st_buffer {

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
 * @param struct st_buffer *buffer
 *   The buffer. It changes on success only.
 * @param size_t added_length
 *   The number of characters that must fit behind the text.
 *
 * @return int
 *   0 on success. 1 when the text would be too long for a block, or the memory is
 *   missing.
 */
static int grow(struct st_buffer *buffer, size_t added_length) {
  // The new length and its closing zero byte must fit a size_t.
  if (added_length >= SIZE_MAX - buffer->length) {
    return 1;
  }
  size_t needed_size = buffer->length + added_length + 1;

  // Twice the room, so that many small pieces cost few new blocks. It can't wrap
  // around, because a block of the old size exists.
  size_t doubled_size = buffer->size * 2;
  size_t size = num_larger_size(needed_size, doubled_size);
  char *text = allocator_resize(buffer->text, size, sizeof(char));
  if (text == NULL) {
    return 1;
  }
  buffer->text = text;
  buffer->size = size;
  return 0;
}

/**
 * Make room for one piece. When there is none, this piece and every later one are
 * refused.
 *
 * @param struct st_buffer *buffer
 *   The buffer.
 * @param size_t length
 *   The number of characters of the piece.
 *
 * @return int
 *   0 when there is room for it and for the closing zero byte, otherwise 1.
 */
static int make_room(struct st_buffer *buffer, size_t length) {
  if (buffer->is_refused) {
    return 1;
  }
  if (length < buffer->size - buffer->length) {
    return 0;
  }
  int status = grow(buffer, length);
  buffer->is_refused = (status != 0);
  return status;
}

/**
 * Write characters behind the text, where there is room for them.
 *
 * @param struct st_buffer *buffer
 *   The buffer.
 * @param const char *characters
 *   The characters.
 * @param size_t length
 *   The number of characters.
 */
static void write_characters(struct st_buffer *buffer, const char *characters, size_t length) {
  memcpy(&buffer->text[buffer->length], characters, length);
  buffer->length += length;
  buffer->text[buffer->length] = '\0';
}

/**
 * Append a text with the same mark before it and behind it.
 *
 * @param struct st_buffer *buffer
 *   The buffer, or NULL.
 * @param const char *text
 *   The text, or NULL.
 * @param const char *mark
 *   The mark. It can be an empty text.
 *
 * @return int
 *   0 on success. 1 when the piece is refused, and nothing of it is written.
 */
static int append_between(struct st_buffer *buffer, const char *text, const char *mark) {
  if (buffer == NULL) {
    return 1;
  }
  if (text == NULL) {
    buffer->is_refused = true;
    return 1;
  }
  size_t mark_length = strlen(mark);
  size_t length = strlen(text);
  if (make_room(buffer, length + 2 * mark_length) != 0) {
    return 1;
  }
  write_characters(buffer, mark, mark_length);
  write_characters(buffer, text, length);
  write_characters(buffer, mark, mark_length);
  return 0;
}

/** {@inheritdoc} */
struct st_buffer* st_buffer_create(size_t capacity) {
  struct st_buffer *buffer = allocator_allocate_zeroed(1, sizeof(*buffer));
  if (buffer == NULL) {
    return NULL;
  }
  if (make_room(buffer, capacity) != 0) {
    st_buffer_destroy(buffer);
    return NULL;
  }
  return buffer;
}

/** {@inheritdoc} */
int st_buffer_append(struct st_buffer *buffer, const char *text) {
  return append_between(buffer, text, "");
}

/** {@inheritdoc} */
int st_buffer_append_quoted(struct st_buffer *buffer, const char *text) {
  return append_between(buffer, text, "\"");
}

/** {@inheritdoc} */
int st_buffer_append_double(struct st_buffer *buffer, double value) {
  char text[ST_DOUBLE_TEXT_SIZE];

  // It refuses only a text that doesn't fit, and this size is enough for every double.
  (void)st_write_double(value, text, sizeof(text));
  return st_buffer_append(buffer, text);
}

/** {@inheritdoc} */
char* st_buffer_take_text(struct st_buffer *buffer) {
  if (buffer == NULL) {
    return NULL;
  }

  // It is refused when an earlier piece was, and sees to it that there is a text when
  // nothing was appended.
  int status = st_buffer_append(buffer, "");
  char *text = buffer->text;
  *buffer = (struct st_buffer){.text = NULL};
  if (status != 0) {
    // This text has a hole. The caller hears of it now, so the next text can be whole.
    allocator_free(text);
    return NULL;
  }
  return text;
}

/** {@inheritdoc} */
void st_buffer_destroy(struct st_buffer *buffer) {
  if (buffer == NULL) {
    return;
  }
  allocator_free(buffer->text);
  allocator_free(buffer);
}
