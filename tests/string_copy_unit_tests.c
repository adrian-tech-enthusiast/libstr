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
 * @file string_copy_unit_tests.c
 * @brief The tests of the copies of a text, and of the function that frees an array of them.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <test.h>
#include "../include/str_copy.h"
#include "../include/str_status_codes.h"
#include "string_copy_unit_tests.h"

/**
 * Room for the name of a check: a few words and two numbers.
 */
#define NAME_SIZE 128

/**
 * A copy that st_copy_characters() has to refuse.
 */
struct refused_copy {

  /**
   * Why it is refused.
   *
   * @var const char *reason.
   */
  const char *reason;

  /**
   * The characters, or NULL.
   *
   * @var const char *characters.
   */
  const char *characters;

  /**
   * How many of them to copy.
   *
   * @var size_t length.
   */
  size_t length;
};

/**
 * Check that a copy has the characters of its text, also when there are none.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_whole_copies(void) {
  char *copy = st_copy_string("copy me");
  int failure_count = unit_test_text("st_copy_string(): the copy has the characters of the text", copy, "copy me");
  allocator_free(copy);
  copy = st_copy_string("");
  failure_count += unit_test_text("st_copy_string(): the copy of an empty text is an empty text", copy, "");
  allocator_free(copy);
  copy = st_copy_string(NULL);
  failure_count += unit_test_text("st_copy_string(): no text gives NULL", copy, NULL);
  allocator_free(copy);
  return failure_count;
}

/**
 * Check that a change of the copy leaves the text alone.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_own_block(void) {
  const char *name = "the copy has a block of its own";
  char text[] = "separate";
  char *copy = st_copy_string(text);

  // The text itself is no block, so it must not reach allocator_free() below.
  if (copy == NULL || copy == text) {
    return unit_test_report("st_copy_string()", 0, name);
  }
  copy[0] = 'X';
  allocator_free(copy);
  return unit_test_report("st_copy_string()", text[0] == 's', name);
}

/**
 * Check a copy of the first characters of a text without a closing zero byte.
 *
 * The characters fill a block of their own, so the memory checks that run the tests see a
 * read behind them.
 *
 * @param const char *characters
 *   The characters.
 * @param size_t size
 *   How many there are.
 * @param size_t length
 *   How many to copy.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_first_characters(const char *characters, size_t size, size_t length) {
  char *block = allocator_allocate(size, sizeof(char));
  if (block == NULL) {
    return unit_test_report("allocator_allocate()", 0, "there is memory for the characters");
  }
  memcpy(block, characters, size);
  char *copy = st_copy_characters(block, length);

  // The copy must stay whole when the characters are gone.
  allocator_free(block);
  bool is_right = copy != NULL && memcmp(copy, characters, length) == 0 && copy[length] == '\0';
  allocator_free(copy);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "it copies %zu of %zu characters, and closes them with a zero byte", length, size);
  return unit_test_report("st_copy_characters()", is_right, name);
}

/**
 * Check copies of no character, some and all of them.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_copied_characters(void) {
  // A zero byte in the middle is a character like any other.
  static const char characters[] = {'a', 'b', '\0', 'c', 'd'};
  int failure_count = 0;
  for (size_t length = 0; length <= sizeof(characters); length++) {
    failure_count += check_first_characters(characters, sizeof(characters), length);
  }
  return failure_count;
}

/**
 * Check what st_copy_characters() refuses.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_copies(void) {
  static const struct refused_copy cases[] = {
    {"no text is refused", NULL, 1},
    {"no text is refused, also for a length of 0", NULL, 0},
    {"a length that leaves no room for the zero byte is refused", "abc", SIZE_MAX},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    char *copy = st_copy_characters(cases[i].characters, cases[i].length);
    failure_count += unit_test_report("st_copy_characters()", copy == NULL, cases[i].reason);
    allocator_free(copy);
  }
  return failure_count;
}

/**
 * Check the copy of a text that may be missing. That the memory is missing is in
 * allocation_unit_tests.c.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_optional_copies(void) {
  const char text[] = "copy me";
  char *copy = NULL;
  enum st_status status = st_copy_optional_string(text, &copy);
  int failure_count = unit_test_text("st_copy_optional_string(): the copy of a text", copy, "copy me");
  failure_count += unit_test_report("st_copy_optional_string()", status == ST_OK && copy != text, "the copy has a block of its own");
  allocator_free(copy);
  copy = NULL;
  status = st_copy_optional_string("", &copy);
  failure_count += unit_test_report("st_copy_optional_string()", status == ST_OK && copy != NULL, "an empty text is one");
  allocator_free(copy);
  char place = '#';
  copy = &place;
  status = st_copy_optional_string(NULL, &copy);
  failure_count += unit_test_report("st_copy_optional_string()", status == ST_OK && copy == NULL, "no text is no failure, and gives NULL");
  status = st_copy_optional_string(text, NULL);
  return failure_count + unit_test_report("st_copy_optional_string()", status == ST_BAD_ARGUMENT, "no place for the copy");
}

/**
 * Free arrays of texts, and count the blocks that stay. A block that is freed twice stops the
 * program.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_freed_texts(void) {
  const struct allocator_counter *counter = allocator_counter_of_program();
  size_t block_count = allocator_counter_blocks(counter);
  char **texts = allocator_allocate_zeroed(3, sizeof(*texts));
  if (texts == NULL) {
    return unit_test_report("st_free_texts()", 0, "there is memory for the array");
  }
  texts[0] = st_copy_string("first");
  texts[2] = st_copy_string("last");
  size_t block_count_between = allocator_counter_blocks(counter);
  st_free_texts(texts, 3);
  size_t block_count_after = allocator_counter_blocks(counter);
  int failure_count = unit_test_report("st_free_texts()", block_count_between == block_count + 3, "an array with two texts, and a place without one");
  failure_count += unit_test_report("st_free_texts()", block_count_after == block_count, "both texts and the array are freed");

  char **empty_array = allocator_allocate_zeroed(1, sizeof(*empty_array));
  st_free_texts(empty_array, 0);
  st_free_texts(NULL, 3);
  size_t last_block_count = allocator_counter_blocks(counter);
  return failure_count + unit_test_report("st_free_texts()", last_block_count == block_count, "an array without a text, and no array");
}

/** {@inheritdoc} */
int run_string_copy_unit_tests(void) {
  int failure_count = check_whole_copies();
  failure_count += check_own_block();
  failure_count += check_copied_characters();
  failure_count += check_refused_copies();
  failure_count += check_optional_copies();
  failure_count += check_freed_texts();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
