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
 * @file edits_unit_tests.c
 * @brief The tests of str_count_edits().
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <num.h>
#include <prng.h>
#include <test.h>
#include "../include/str_question.h"
#include "edits_unit_tests.h"

/**
 * The characters of the longest text in these tests.
 */
#define LONGEST_LENGTH 16

/**
 * The characters of the longest random text. Each one more takes four times as long.
 */
#define RANDOM_LENGTH 5

/**
 * The number of random pairs.
 */
#define RANDOM_PAIR_COUNT 1000

/**
 * The seed of the random pairs.
 */
#define RANDOM_SEED 20261228

/**
 * Room for the name of a check: a few words, and two numbers.
 */
#define NAME_SIZE 128

/**
 * A pair of texts, and its number of edits.
 */
struct edit_case {

  /**
   * What is different in the two texts.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The characters of the first text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * How many of them count.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * The other text.
   *
   * @var const char *expected.
   */
  const char *expected;

  /**
   * The fewest edits, worked out by hand.
   *
   * @var size_t edit_count.
   */
  size_t edit_count;
};

/**
 * Count the edits with all three texts in blocks of exactly their size. So the memory checks
 * that run the tests see a step outside of one of them.
 *
 * @param const char *text
 *   The characters of the first text.
 * @param size_t length
 *   How many there are.
 * @param const char *expected
 *   The other text.
 *
 * @return size_t
 *   What str_count_edits() gives; SIZE_MAX without memory for the blocks.
 */
static size_t count_in_blocks(const char *text, size_t length, const char *expected) {
  size_t expected_size = strlen(expected) + 1;

  // A length of 0 needs a block too, so the characters stand behind one byte.
  char *text_block = allocator_allocate(length + 1, sizeof(char));
  char *expected_block = allocator_allocate(expected_size, sizeof(char));
  size_t *counts = allocator_allocate(expected_size, sizeof(size_t));
  size_t edit_count = SIZE_MAX;
  if (text_block != NULL && expected_block != NULL && counts != NULL) {
    memcpy(&text_block[1], text, length);
    memcpy(expected_block, expected, expected_size);
    edit_count = str_count_edits(&text_block[1], length, expected_block, counts, expected_size);
  }
  allocator_free(text_block);
  allocator_free(expected_block);
  allocator_free(counts);
  return edit_count;
}

/**
 * Check pairs of texts whose number of edits is known.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_known_pairs(void) {
  static const struct edit_case cases[] = {
    {"the same text", "resize", 6, "resize", 0},
    {"two empty texts", "", 0, "", 0},
    {"nothing, and a text", "", 0, "abc", 3},
    {"a text, and nothing", "abc", 3, "", 3},
    {"one character is added at the start", "esize", 5, "resize", 1},
    {"one is added at the end", "resiz", 5, "resize", 1},
    {"one is dropped in the middle", "ressize", 7, "resize", 1},
    {"one is changed", "rasize", 6, "resize", 1},
    {"two neighbors changed their places", "rseize", 6, "resize", 2},
    {"two are changed, and one is added", "kitten", 6, "sitting", 3},
    {"two are dropped, and one is changed", "saturday", 8, "sunday", 3},
    {"nothing in common", "abc", 3, "xyz", 3},
    {"a capital letter is another one", "Resize", 6, "resize", 1},
    {"only the first characters count", "resize=3", 6, "resize", 0},
    {"a zero byte among the characters is one too", "re\0size", 7, "resize", 1},
    {"a letter with an accent has two bytes", "caf\xC3\xA9", 5, "cafe", 2},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    size_t edit_count = count_in_blocks(cases[i].text, cases[i].length, cases[i].expected);
    failure_count += unit_test_report("str_count_edits()", edit_count == cases[i].edit_count, cases[i].name);
  }
  return failure_count;
}

/**
 * Copy the characters of some places of a text.
 *
 * @param const char *text
 *   The text, with at most RANDOM_LENGTH characters.
 * @param unsigned int places
 *   A bit for each place, 1 when its character is kept. The first place has the lowest bit.
 * @param char *kept_out
 *   Room for RANDOM_LENGTH characters.
 *
 * @return size_t
 *   How many are kept.
 */
static size_t keep_places(const char *text, unsigned int places, char *kept_out) {
  size_t kept_count = 0;
  for (size_t i = 0; text[i] != '\0'; i++) {
    if (((places >> i) & 1U) == 1U) {
      kept_out[kept_count] = text[i];
      kept_count++;
    }
  }
  return kept_count;
}

/**
 * Count the edits when it is known which places of two texts stay. The first one that stays in
 * one text becomes the first one that stays in the other, and so on.
 *
 * @param const char *first
 *   The first text.
 * @param unsigned int first_places
 *   Its places that stay, for keep_places(). The others are dropped.
 * @param const char *second
 *   The other text.
 * @param unsigned int second_places
 *   Its places that stay. The others are added.
 *
 * @return size_t
 *   The number of edits; SIZE_MAX when one text has more places that stay than the other.
 */
static size_t count_for_places(const char *first, unsigned int first_places, const char *second, unsigned int second_places) {
  char first_kept[RANDOM_LENGTH] = {0};
  char second_kept[RANDOM_LENGTH] = {0};
  size_t kept_count = keep_places(first, first_places, first_kept);
  if (keep_places(second, second_places, second_kept) != kept_count) {
    return SIZE_MAX;
  }
  size_t dropped_count = strlen(first) - kept_count;
  size_t added_count = strlen(second) - kept_count;
  size_t changed_count = 0;
  for (size_t i = 0; i < kept_count; i++) {
    changed_count += (first_kept[i] != second_kept[i]) ? 1 : 0;
  }
  return dropped_count + added_count + changed_count;
}

/**
 * Count the edits by trying every choice of places that stay. It has no table, and nothing in
 * common with the way of the library.
 *
 * @param const char *first
 *   The first text, with at most RANDOM_LENGTH characters.
 * @param const char *second
 *   The other text, with at most as many.
 *
 * @return size_t
 *   The smallest number of edits.
 */
static size_t count_by_trying(const char *first, const char *second) {
  unsigned int first_choices = 1U << strlen(first);
  unsigned int second_choices = 1U << strlen(second);
  size_t fewest = SIZE_MAX;
  for (unsigned int first_places = 0; first_places < first_choices; first_places++) {
    for (unsigned int second_places = 0; second_places < second_choices; second_places++) {
      size_t edit_count = count_for_places(first, first_places, second, second_places);
      fewest = num_smaller_size(fewest, edit_count);
    }
  }
  return fewest;
}

/**
 * Write a random text of few letters, so that many of them are the same.
 *
 * @param struct prng *prng
 *   The generator.
 * @param char *text
 *   Room for RANDOM_LENGTH characters and the closing zero byte.
 */
static void write_random_text(struct prng *prng, char *text) {
  size_t length = (size_t)prng_next_below(prng, RANDOM_LENGTH + 1);
  for (size_t i = 0; i < length; i++) {
    text[i] = "abc"[prng_next_below(prng, 3)];
  }
  text[length] = '\0';
}

/**
 * Compare the function with every way to turn one random text into another.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_random_pairs(void) {
  struct prng *prng = prng_create(RANDOM_SEED);
  if (prng == NULL) {
    return unit_test_report("str_count_edits()", 0, "there is a generator for the random texts");
  }
  size_t wrong_count = 0;
  for (size_t i = 0; i < RANDOM_PAIR_COUNT; i++) {
    char first[RANDOM_LENGTH + 1];
    char second[RANDOM_LENGTH + 1];
    write_random_text(prng, first);
    write_random_text(prng, second);
    size_t first_length = strlen(first);
    size_t edit_count = count_in_blocks(first, first_length, second);
    size_t expected_count = count_by_trying(first, second);
    wrong_count += (edit_count != expected_count) ? 1 : 0;
  }
  prng_destroy(prng);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%d random pairs, against every way there is (%zu are wrong)", RANDOM_PAIR_COUNT, wrong_count);
  return unit_test_report("str_count_edits()", wrong_count == 0, name);
}

/**
 * Check the calls that are refused, and the smallest room.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_calls(void) {
  size_t counts[LONGEST_LENGTH] = {0};
  counts[4] = 77;
  size_t edit_count = str_count_edits("abd", 3, "abc", counts, 4);
  int failure_count = unit_test_report("str_count_edits()", edit_count == 1, "room for one number more than the other text has characters");
  failure_count += unit_test_report("str_count_edits()", counts[4] == 77, "nothing is written behind the room");
  edit_count = str_count_edits("abd", 3, "abc", counts, 3);
  failure_count += unit_test_report("str_count_edits()", edit_count == SIZE_MAX, "too little room");
  edit_count = str_count_edits("", 0, "", counts, 0);
  failure_count += unit_test_report("str_count_edits()", edit_count == SIZE_MAX, "no room at all");
  edit_count = str_count_edits(NULL, 0, "abc", counts, LONGEST_LENGTH);
  failure_count += unit_test_report("str_count_edits()", edit_count == SIZE_MAX, "no text");
  edit_count = str_count_edits("abc", 3, NULL, counts, LONGEST_LENGTH);
  failure_count += unit_test_report("str_count_edits()", edit_count == SIZE_MAX, "nothing to compare with");
  edit_count = str_count_edits("abc", 3, "abc", NULL, LONGEST_LENGTH);
  return failure_count + unit_test_report("str_count_edits()", edit_count == SIZE_MAX, "no array for the numbers");
}

/** {@inheritdoc} */
int run_edits_unit_tests(void) {
  int failure_count = check_known_pairs();
  failure_count += check_random_pairs();
  failure_count += check_refused_calls();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
