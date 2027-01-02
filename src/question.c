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
 *   one, what does it begin with, where does it stand in a list, how many different ones does
 *   a list have, and which word stands behind a number. Only programs call it.
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <allocator_size.h>
#include "../include/str_question.h"

/** {@inheritdoc} */
bool str_is_empty(const char *text) {
  return text == NULL || text[0] == '\0';
}

/** {@inheritdoc} */
bool str_are_given(const char *const *texts, size_t count) {
  if (texts == NULL) {
    return count == 0;
  }
  if (!allocator_is_possible(count, sizeof(*texts))) {
    return false;
  }
  for (size_t i = 0; i < count; i++) {
    if (texts[i] == NULL) {
      return false;
    }
  }
  return true;
}

/** {@inheritdoc} */
bool str_is_same_text(const char *text, size_t length, const char *expected) {
  if (text == NULL || expected == NULL) {
    return false;
  }

  // The lengths come first. A comparison alone ends at a zero byte among the characters, and
  // says nothing about what the other text has behind it.
  return strlen(expected) == length && strncmp(text, expected, length) == 0;
}

/**
 * Make a capital letter small. tolower() isn't used, because it follows the language of the
 * program: in Turkish, it leaves the I as it is.
 *
 * @param char character
 *   The character.
 *
 * @return char
 *   The small letter for A to Z, and every other character as it is.
 */
static char make_small(char character) {
  return (character >= 'A' && character <= 'Z') ? (char)(character - 'A' + 'a') : character;
}

/** {@inheritdoc} */
bool str_is_same_in_any_case(const char *text, size_t length, const char *expected) {
  if (text == NULL || expected == NULL || strlen(expected) != length) {
    return false;
  }
  for (size_t i = 0; i < length; i++) {
    if (make_small(text[i]) != make_small(expected[i])) {
      return false;
    }
  }
  return true;
}

/** {@inheritdoc} */
const char* str_text_after(const char *text, const char *beginning) {
  if (text == NULL || beginning == NULL) {
    return NULL;
  }
  size_t length = strlen(beginning);
  return (strncmp(text, beginning, length) == 0) ? &text[length] : NULL;
}

/** {@inheritdoc} */
const char* str_choose_plural(size_t count, const char *one, const char *many) {
  return (count == 1) ? one : many;
}

/** {@inheritdoc} */
bool str_has_text(const char *text, const char *const *texts, size_t *place_out, size_t count) {
  if (text == NULL || texts == NULL || !allocator_is_possible(count, sizeof(*texts))) {
    return false;
  }
  for (size_t i = 0; i < count; i++) {
    if (texts[i] != NULL && strcmp(texts[i], text) == 0) {
      if (place_out != NULL) {
        *place_out = i;
      }
      return true;
    }
  }
  return false;
}

/** {@inheritdoc} */
size_t str_count_texts(const char *const *texts) {
  if (texts == NULL) {
    return 0;
  }
  size_t count = 0;
  while (texts[count] != NULL) {
    count++;
  }
  return count;
}

/** {@inheritdoc} */
size_t str_count_different_texts(const char *const *texts, size_t count) {
  if (texts == NULL || !allocator_is_possible(count, sizeof(*texts))) {
    return 0;
  }
  size_t different_count = 0;
  for (size_t i = 0; i < count; i++) {
    // A text counts at its first place. A NULL has none.
    if (texts[i] != NULL && !str_has_text(texts[i], texts, NULL, i)) {
      different_count++;
    }
  }
  return different_count;
}
