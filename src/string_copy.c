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
 * @file string_copy.c
 * @brief Copy a text, or its first characters, to a new block or into an array, append one there,
 *   end a text that was cut, and free an array of texts. Only programs call it.
 *
 * A text that is too long for its array is cut between two characters of UTF-8. libutf8 has the
 * rules for that.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <allocator.h>
#include <num_size.h>
#include <utf8.h>
#include "../include/str_copy.h"
#include "../include/str_status_codes.h"

/**
 * Find the length of a text that may have no closing zero byte.
 *
 * @param const char *text
 *   The text.
 * @param size_t most_bytes
 *   How many bytes to look at.
 *
 * @return size_t
 *   The number of bytes in front of the closing zero byte; most_bytes when it isn't among them.
 */
static size_t find_length(const char *text, size_t most_bytes) {
  const char *closing_zero = memchr(text, '\0', most_bytes);
  return (closing_zero != NULL) ? (size_t)(closing_zero - text) : most_bytes;
}

/** {@inheritdoc} */
char* str_copy_text(const char *text) {
  if (text == NULL) {
    return NULL;
  }
  size_t length = strlen(text);
  return str_copy_characters(text, length);
}

/** {@inheritdoc} */
enum str_status str_copy_optional_text(const char *text, char **copy_out) {
  if (copy_out == NULL) {
    return STR_BAD_ARGUMENT;
  }
  *copy_out = str_copy_text(text);
  return (text != NULL && *copy_out == NULL) ? STR_NO_MEMORY : STR_OK;
}

/** {@inheritdoc} */
void str_free_texts(char **texts, size_t count) {
  if (texts == NULL) {
    return;
  }
  for (size_t i = 0; i < count; i++) {
    allocator_free(texts[i]);
  }
  allocator_free(texts);
}

/** {@inheritdoc} */
char* str_copy_characters(const char *text, size_t length) {
  if (text == NULL) {
    return NULL;
  }

  // One byte more, for the closing zero byte. The largest length has no room for it: the sum
  // wraps around to 0 there, and the allocator refuses a block of 0 bytes.
  char *copy = allocator_allocate(length + 1, sizeof(*copy));
  if (copy == NULL) {
    return NULL;
  }
  memcpy(copy, text, length);
  copy[length] = '\0';
  return copy;
}

/** {@inheritdoc} */
void str_copy_characters_into(const char *text, size_t length, char *copy_out, size_t size) {
  if (copy_out == NULL || size == 0) {
    return;
  }
  if (text == NULL) {
    copy_out[0] = '\0';
    return;
  }

  // A text with as many bytes as the array has no room for its closing zero byte.
  size_t most_bytes = num_smaller_size(length, size);
  size_t copied_length = find_length(text, most_bytes);
  if (copied_length == size) {
    copied_length = utf8_measure_start(text, size - 1);
  }

  // The text can stand in the array itself.
  memmove(copy_out, text, copied_length);
  copy_out[copied_length] = '\0';
}

/** {@inheritdoc} */
void str_copy_text_into(const char *text, char *copy_out, size_t size) {
  str_copy_characters_into(text, SIZE_MAX, copy_out, size);
}

/** {@inheritdoc} */
enum str_status str_append_text_into(const char *text, char *line, size_t size) {
  if (text == NULL || line == NULL) {
    return STR_BAD_ARGUMENT;
  }
  size_t length = find_length(line, size);
  if (length == size) {
    return STR_BAD_ARGUMENT;
  }

  // The text can stand in the array itself, so it is measured before anything is written.
  size_t room = size - length;
  size_t text_length = find_length(text, room);
  str_copy_characters_into(text, text_length, &line[length], room);
  return (text_length < room) ? STR_OK : STR_TOO_LARGE;
}

/** {@inheritdoc} */
void str_end_cut_text(char *text, size_t size, int length) {
  bool is_whole = (length >= 0 && (size_t)length < size);
  if (is_whole || text == NULL || size == 0) {
    return;
  }

  // After an error of snprintf(), nothing says that there is a closing zero byte.
  size_t whole_length = (length < 0) ? 0 : utf8_measure_start(text, size - 1);
  text[whole_length] = '\0';
}

/** {@inheritdoc} */
size_t str_end_text(char *text, size_t size) {
  if (text == NULL || size == 0) {
    return 0;
  }
  size_t length = find_length(text, size);
  if (length < size - 1) {
    return length;
  }

  // It fills the room, so it may have been cut between any two bytes.
  size_t whole_length = utf8_measure_start(text, size - 1);
  text[whole_length] = '\0';
  return whole_length;
}
