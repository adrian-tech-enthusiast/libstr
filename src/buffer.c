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
 * The list of liballocator makes the room. A piece that finds none is remembered, and every later
 * one is left out too. So the caller can append many pieces, and str_buffer_finish() tells the end.
 */

#include <stdbool.h>
#include <string.h>
#include <allocator.h>
#include <allocator_list.h>
#include <allocator_size.h>
#include "../include/str_buffer.h"
#include "../include/str_number.h"
#include "../include/str_status_codes.h"

/**
 * A text that grows.
 */
struct str_buffer {

  /**
   * The text with its closing zero byte, which is always the last item.
   *
   * @var struct allocator_list characters.
   */
  struct allocator_list characters;

  /**
   * True when a piece was refused, and the text has a hole.
   *
   * @var bool is_refused.
   */
  bool is_refused;
};

/**
 * Start the text of a buffer: the empty one, with room behind it.
 *
 * @param struct str_buffer *buffer
 *   The buffer.
 * @param size_t capacity
 *   The number of characters that fit without a new block.
 *
 * @return enum str_status
 *   STR_OK, or STR_NO_MEMORY.
 */
static enum str_status start_text(struct str_buffer *buffer, size_t capacity) {
  allocator_list_start(&buffer->characters, sizeof(char));
  size_t size = allocator_size_add(capacity, 1);
  char *text = allocator_list_add_many(&buffer->characters, size);
  if (text != NULL) {
    // The list keeps this room when it is cleared, and the first item in it is the text's end.
    allocator_list_clear(&buffer->characters);
    text = allocator_list_add(&buffer->characters);
  }
  if (text == NULL) {
    return STR_NO_MEMORY;
  }
  *text = '\0';
  return STR_OK;
}

/**
 * Make the text longer for one piece. Without memory, this piece and every later one are left out.
 *
 * @param struct str_buffer *buffer
 *   The buffer.
 * @param size_t length
 *   The number of characters of the piece, at least 1.
 *
 * @return char*
 *   The first of the new characters, which stands behind the old closing zero byte; NULL without
 *   memory, and after a piece that was refused.
 */
static char* add_characters(struct str_buffer *buffer, size_t length) {
  if (buffer->is_refused) {
    return NULL;
  }
  char *added = allocator_list_add_many(&buffer->characters, length);
  if (added == NULL) {
    buffer->is_refused = true;
  }
  return added;
}

/** {@inheritdoc} */
struct str_buffer* str_buffer_create(size_t capacity) {
  struct str_buffer *buffer = allocator_allocate_zeroed(1, sizeof(*buffer));
  if (buffer == NULL) {
    return NULL;
  }
  if (start_text(buffer, capacity) != STR_OK) {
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
  if (length == 0) {
    return;
  }

  // Before anything is read: a length that no block can have is a hole too.
  char *added = add_characters(buffer, length);
  if (added == NULL) {
    return;
  }

  // The piece begins where the old closing zero byte stands, and the last new character is the
  // closing zero byte now.
  memcpy(added - 1, characters, length);
  added[length - 1] = '\0';
}

/** {@inheritdoc} */
size_t str_buffer_length(const struct str_buffer *buffer) {
  return (buffer != NULL) ? buffer->characters.count - 1 : 0;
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
  char *text = buffer->characters.items;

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
  allocator_list_free(&(*buffer)->characters);
  allocator_free(*buffer);
  *buffer = NULL;
}
