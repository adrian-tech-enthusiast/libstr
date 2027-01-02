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
 * @file edits.c
 * @brief Count how many edits lie between two texts, so that a program can find the word that a
 *   user probably meant.
 *
 * Think of a table with a row for each beginning of the first text, and a column for each
 * beginning of the other one. A cell holds the edits between the two. Each cell needs only the
 * three next to it, on the left, above, and between them. So one row is enough, and each
 * character of the first text turns it into the next row.
 */

#include <stdint.h>
#include <string.h>
#include <num.h>
#include "../include/str_question.h"

/**
 * Turn the row of the table into the next one, which has one more character of the first text.
 *
 * @param size_t *counts
 *   The row: a number for each beginning of the other text, from the empty one on.
 * @param char character
 *   The character.
 * @param const char *expected
 *   The other text.
 */
static void count_with_character(size_t *counts, char character, const char *expected) {
  // The cell between the two others: above, and one to the left.
  size_t count_before_both = counts[0];

  // To get the empty text, each character so far is dropped.
  counts[0]++;
  for (size_t i = 0; expected[i] != '\0'; i++) {
    size_t dropped = counts[i + 1] + 1;
    size_t added = counts[i] + 1;
    size_t changed = count_before_both + ((character == expected[i]) ? 0 : 1);
    count_before_both = counts[i + 1];
    size_t fewest = num_smaller_size(dropped, added);
    counts[i + 1] = num_smaller_size(fewest, changed);
  }
}

/** {@inheritdoc} */
size_t str_count_edits(const char *text, size_t length, const char *expected, size_t *workspace, size_t room) {
  if (text == NULL || expected == NULL || workspace == NULL) {
    return SIZE_MAX;
  }
  size_t expected_length = strlen(expected);
  if (room <= expected_length) {
    return SIZE_MAX;
  }

  // From no characters at all, each one of the other text has to be added.
  for (size_t i = 0; i <= expected_length; i++) {
    workspace[i] = i;
  }
  for (size_t i = 0; i < length; i++) {
    count_with_character(workspace, text[i], expected);
  }
  return workspace[expected_length];
}
