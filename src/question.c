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
 * @file question.c
 * @brief Answer the short questions about a text: is it empty, is it the same as another
 *   one, what does it begin with, where does it stand in a list, and how many different ones
 *   does a list have. Programs call it, and character.c.
 */

#include <stddef.h>
#include <string.h>
#include "../include/strutils.h"

/** {@inheritdoc} */
int st_is_empty(const char *text) {
  return text == NULL || text[0] == '\0';
}

/** {@inheritdoc} */
int st_are_given(const char *const *texts, size_t count) {
  if (texts == NULL) {
    return count == 0;
  }
  for (size_t i = 0; i < count; i++) {
    if (texts[i] == NULL) {
      return 0;
    }
  }
  return 1;
}

/** {@inheritdoc} */
int st_is_same_text(const char *text, size_t length, const char *expected) {
  if (text == NULL || expected == NULL) {
    return 0;
  }

  // The lengths come first. A comparison alone ends at a zero byte among the characters, and
  // says nothing about what the other text has behind it.
  return strlen(expected) == length && strncmp(text, expected, length) == 0;
}

/** {@inheritdoc} */
const char* st_text_after(const char *text, const char *beginning) {
  if (text == NULL || beginning == NULL) {
    return NULL;
  }
  size_t length = strlen(beginning);
  return (strncmp(text, beginning, length) == 0) ? &text[length] : NULL;
}

/** {@inheritdoc} */
size_t st_find_text(const char *text, const char *const *texts, size_t count) {
  if (text == NULL || texts == NULL) {
    return count;
  }
  for (size_t i = 0; i < count; i++) {
    if (texts[i] != NULL && strcmp(texts[i], text) == 0) {
      return i;
    }
  }
  return count;
}

/** {@inheritdoc} */
size_t st_count_different_texts(const char *const *texts, size_t count) {
  if (texts == NULL) {
    return 0;
  }
  size_t different_count = 0;
  for (size_t i = 0; i < count; i++) {
    // A text counts at its first place. For a NULL, no place is found.
    if (st_find_text(texts[i], texts, count) == i) {
      different_count++;
    }
  }
  return different_count;
}
