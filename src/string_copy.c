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
 * @brief Copy a text, or its first characters, to a new block, and free an array of such texts.
 *   Programs call it, and reader.c and number_write.c for the texts that they give.
 */

#include <string.h>
#include <allocator.h>
#include "../include/str_copy.h"
#include "../include/str_status_codes.h"

/** {@inheritdoc} */
char* st_copy_string(const char *string) {
  if (string == NULL) {
    return NULL;
  }
  size_t length = strlen(string);
  return st_copy_characters(string, length);
}

/** {@inheritdoc} */
enum st_status st_copy_optional_string(const char *text, char **copy_out) {
  if (copy_out == NULL) {
    return ST_BAD_ARGUMENT;
  }
  *copy_out = st_copy_string(text);
  return (text != NULL && *copy_out == NULL) ? ST_NO_MEMORY : ST_OK;
}

/** {@inheritdoc} */
void st_free_texts(char **texts, size_t count) {
  if (texts == NULL) {
    return;
  }
  for (size_t i = 0; i < count; i++) {
    allocator_free(texts[i]);
  }
  allocator_free(texts);
}

/** {@inheritdoc} */
char* st_copy_characters(const char *text, size_t length) {
  if (text == NULL) {
    return NULL;
  }

  // One byte more, for the closing zero byte. The largest length has no room for it: the sum
  // wraps around to 0 there, and the allocator refuses a block of 0 bytes.
  char *copy = allocator_allocate(length + 1, sizeof(char));
  if (copy == NULL) {
    return NULL;
  }
  memcpy(copy, text, length);
  copy[length] = '\0';
  return copy;
}
