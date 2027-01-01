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
 * A copy that str_copy_characters() has to refuse.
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
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_whole_copies(void) {
  char *copy = str_copy_text("copy me");
  size_t failure_count = unit_test_text("str_copy_text(): the copy has the characters of the text", copy, "copy me");
  allocator_free(copy);
  copy = str_copy_text("");
  failure_count += unit_test_text("str_copy_text(): the copy of an empty text is an empty text", copy, "");
  allocator_free(copy);
  copy = str_copy_text(NULL);
  failure_count += unit_test_text("str_copy_text(): no text gives NULL", copy, NULL);
  allocator_free(copy);
  return failure_count;
}

/**
 * Check that a change of the copy leaves the text alone.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_own_block(void) {
  const char *name = "the copy has a block of its own";
  char text[] = "separate";
  char *copy = str_copy_text(text);

  // The text itself is no block, so it must not reach allocator_free() below.
  if (copy == NULL || copy == text) {
    return unit_test_report("str_copy_text()", name, false);
  }
  copy[0] = 'X';
  allocator_free(copy);
  return unit_test_report("str_copy_text()", name, text[0] == 's');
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
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_first_characters(const char *characters, size_t size, size_t length) {
  char *block = allocator_allocate(size, sizeof(*block));
  if (block == NULL) {
    return unit_test_report("allocator_allocate()", "there is memory for the characters", false);
  }
  memcpy(block, characters, size);
  char *copy = str_copy_characters(block, length);

  // The copy must stay whole when the characters are gone.
  allocator_free(block);
  bool is_right = copy != NULL && memcmp(copy, characters, length) == 0 && copy[length] == '\0';
  allocator_free(copy);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "it copies %zu of %zu characters, and closes them with a zero byte", length, size);
  return unit_test_report("str_copy_characters()", name, is_right);
}

/**
 * Check copies of no character, some and all of them.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_copied_characters(void) {
  // A zero byte in the middle is a character like any other.
  static const char characters[] = {'a', 'b', '\0', 'c', 'd'};
  size_t failure_count = 0;
  for (size_t length = 0; length <= sizeof(characters); length++) {
    failure_count += check_first_characters(characters, sizeof(characters), length);
  }
  return failure_count;
}

/**
 * Check what str_copy_characters() refuses.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_copies(void) {
  static const struct refused_copy cases[] = {
    {"no text is refused", NULL, 1},
    {"no text is refused, also for a length of 0", NULL, 0},
    {"a length that leaves no room for the zero byte is refused", "abc", SIZE_MAX},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    char *copy = str_copy_characters(cases[i].characters, cases[i].length);
    failure_count += unit_test_report("str_copy_characters()", cases[i].reason, copy == NULL);
    allocator_free(copy);
  }
  return failure_count;
}

/**
 * Check the copy of a text that may be missing. That the memory is missing is in
 * allocation_unit_tests.c.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_optional_copies(void) {
  const char text[] = "copy me";
  char *copy = NULL;
  enum str_status status = str_copy_optional_text(text, &copy);
  size_t failure_count = unit_test_text("str_copy_optional_text(): the copy of a text", copy, "copy me");
  failure_count += unit_test_report("str_copy_optional_text()", "the copy has a block of its own", status == STR_OK && copy != text);
  allocator_free(copy);
  copy = NULL;
  status = str_copy_optional_text("", &copy);
  failure_count += unit_test_report("str_copy_optional_text()", "an empty text is one", status == STR_OK && copy != NULL);
  allocator_free(copy);
  char place = '#';
  copy = &place;
  status = str_copy_optional_text(NULL, &copy);
  failure_count += unit_test_report("str_copy_optional_text()", "no text is no failure, and gives NULL", status == STR_OK && copy == NULL);
  status = str_copy_optional_text(text, NULL);
  return failure_count + unit_test_report("str_copy_optional_text()", "no place for the copy", status == STR_BAD_ARGUMENT);
}

/**
 * Free arrays of texts, and count the blocks that stay. A block that is freed twice stops the
 * program.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_freed_texts(void) {
  const struct allocator_counter *counter = allocator_counter_of_program();
  size_t block_count = allocator_counter_blocks(counter);
  char **texts = allocator_allocate_zeroed(3, sizeof(*texts));
  if (texts == NULL) {
    return unit_test_report("str_free_texts()", "there is memory for the array", false);
  }
  texts[0] = str_copy_text("first");
  texts[2] = str_copy_text("last");
  size_t block_count_between = allocator_counter_blocks(counter);
  str_free_texts(texts, 3);
  size_t block_count_after = allocator_counter_blocks(counter);
  size_t failure_count = unit_test_report("str_free_texts()", "an array with two texts, and a place without one", block_count_between == block_count + 3);
  failure_count += unit_test_report("str_free_texts()", "both texts and the array are freed", block_count_after == block_count);

  char **empty_array = allocator_allocate_zeroed(1, sizeof(*empty_array));
  str_free_texts(empty_array, 0);
  str_free_texts(NULL, 3);
  size_t last_block_count = allocator_counter_blocks(counter);
  return failure_count + unit_test_report("str_free_texts()", "an array without a text, and no array", last_block_count == block_count);
}

/** {@inheritdoc} */
size_t run_string_copy_unit_tests(void) {
  size_t failure_count = check_whole_copies();
  failure_count += check_own_block();
  failure_count += check_copied_characters();
  failure_count += check_refused_copies();
  failure_count += check_optional_copies();
  failure_count += check_freed_texts();
  return failure_count;
}
