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
 * @file question_unit_tests.c
 * @brief The tests of the short questions about a text.
 */

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/str_question.h"
#include "question_unit_tests.h"

/**
 * What a place holds before a call, so that one that isn't written is seen.
 */
#define UNTOUCHED_PLACE 99

/**
 * Some characters, another text, and whether they are the same.
 */
struct same_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The characters.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * How many there are.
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
   * True when they are the same.
   *
   * @var bool is_same.
   */
  bool is_same;
};

/**
 * Ask whether characters are the same as another text, with both in blocks of exactly their
 * size. So the memory checks that run the tests see a read behind one of them.
 *
 * @param const struct same_case *line
 *   Both texts, and the answer.
 *
 * @return bool
 *   True when the answer is right; false also without memory for the blocks.
 */
static bool is_same_in_blocks(const struct same_case *line) {
  size_t expected_size = strlen(line->expected) + 1;

  // A length of 0 needs a block too, so the characters stand behind one byte.
  char *text = allocator_allocate(line->length + 1, sizeof(char));
  char *expected = allocator_allocate(expected_size, sizeof(char));
  bool is_right = false;
  if (text != NULL && expected != NULL) {
    memcpy(&text[1], line->text, line->length);
    memcpy(expected, line->expected, expected_size);
    bool is_same = str_is_same_text(&text[1], line->length, expected);
    is_right = (is_same == line->is_same);
  }
  allocator_free(text);
  allocator_free(expected);
  return is_right;
}

/**
 * Check characters that are the same as another text, and characters that aren't.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_same_texts(void) {
  static const struct same_case cases[] = {
    {"a name in front of its value", "name=value", 4, "name", true},
    {"no characters, and the empty text", "name", 0, "", true},
    {"the last character differs", "namo", 4, "name", false},
    {"the other text is longer", "name", 4, "names", false},
    {"the other text is shorter", "names", 5, "name", false},
    {"no characters, and a text", "name", 0, "name", false},
    {"capital letters", "Name", 4, "name", false},
    // A comparison alone would end at the zero byte, and look behind the other text then.
    {"a zero byte among the characters, behind the whole other text", "ab\0cdefghi", 10, "ab", false},
    {"a zero byte as the last character", "ab", 3, "ab", false},
    {"a zero byte among as many characters as the other text has", "ab\0d", 4, "abcd", false},
    {"a zero byte alone, and the empty text", "", 1, "", false},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    bool is_right = is_same_in_blocks(&cases[i]);
    failure_count += unit_test_report("str_is_same_text()", is_right, cases[i].name);
  }
  bool is_same = str_is_same_text(NULL, 0, "");
  failure_count += unit_test_report("str_is_same_text()", !is_same, "no characters at all are not an empty text");
  is_same = str_is_same_text("", 0, NULL);
  return failure_count + unit_test_report("str_is_same_text()", !is_same, "nothing to compare with");
}

/**
 * Check texts with something to read, and without.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_empty_texts(void) {
  bool is_empty = str_is_empty(NULL);
  int failure_count = unit_test_report("str_is_empty()", is_empty, "no text");
  is_empty = str_is_empty("");
  failure_count += unit_test_report("str_is_empty()", is_empty, "an empty text");
  is_empty = str_is_empty(" ");
  failure_count += unit_test_report("str_is_empty()", !is_empty, "a blank is something to read");
  is_empty = str_is_empty("a");
  return failure_count + unit_test_report("str_is_empty()", !is_empty, "a letter");
}

/**
 * Check arrays with a text at each place, and arrays with a hole.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_given_texts(void) {
  const char *const texts[] = {"a", "", "c", NULL};
  bool are_given = str_are_given(texts, 3);
  int failure_count = unit_test_report("str_are_given()", are_given, "three texts, one of them empty");
  are_given = str_are_given(texts, 4);
  failure_count += unit_test_report("str_are_given()", !are_given, "the last place has none");
  are_given = str_are_given(&texts[3], 1);
  failure_count += unit_test_report("str_are_given()", !are_given, "the only place has none");
  are_given = str_are_given(&texts[3], 0);
  failure_count += unit_test_report("str_are_given()", are_given, "an array without places");
  are_given = str_are_given(NULL, 0);
  failure_count += unit_test_report("str_are_given()", are_given, "no array, and no places");
  are_given = str_are_given(NULL, 1);
  return failure_count + unit_test_report("str_are_given()", !are_given, "no array, which should have a place");
}

/**
 * Check what follows the beginning of a text.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_text_after(void) {
  static const char text[] = "after-12";
  const char *rest = str_text_after(text, "after-");
  int failure_count = unit_test_report("str_text_after()", rest == &text[6], "the place behind the beginning");
  rest = str_text_after(text, text);
  failure_count += unit_test_report("str_text_after()", rest == &text[8], "nothing follows: the closing zero byte");
  rest = str_text_after(text, "");
  failure_count += unit_test_report("str_text_after()", rest == text, "every text begins with the empty one");
  rest = str_text_after(text, "before-");
  failure_count += unit_test_report("str_text_after()", rest == NULL, "another beginning");
  rest = str_text_after("aft", "after-");
  failure_count += unit_test_report("str_text_after()", rest == NULL, "the text ends too early");
  rest = str_text_after(NULL, "after-");
  failure_count += unit_test_report("str_text_after()", rest == NULL, "no text");
  rest = str_text_after(text, NULL);
  failure_count += unit_test_report("str_text_after()", rest == NULL, "no beginning");

  // The result of one call is the text of the next one, also when it is NULL.
  const char *middle = str_text_after(text, "after");
  rest = str_text_after(middle, "-");
  failure_count += unit_test_text("str_text_after(): two calls in a row", rest, "12");
  middle = str_text_after(text, "before");
  rest = str_text_after(middle, "-");
  return failure_count + unit_test_report("str_text_after()", rest == NULL, "the first of two calls finds nothing");
}

/**
 * Look for a text in an array, and compare the place.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param const char *const *texts
 *   The array, or NULL.
 * @param size_t count
 *   How many places it has.
 * @param size_t expected
 *   The place, or UNTOUCHED_PLACE when the text isn't there.
 * @param const char *name
 *   The name of the check.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_place(const char *text, const char *const *texts, size_t count, size_t expected, const char *name) {
  size_t place = UNTOUCHED_PLACE;
  bool is_there = str_has_text(text, texts, &place, count);
  bool is_there_without_place = str_has_text(text, texts, NULL, count);
  bool is_expected = (expected != UNTOUCHED_PLACE);
  return unit_test_report("str_has_text()", place == expected && is_there == is_expected && is_there_without_place == is_expected, name);
}

/**
 * Check a text that is in an array, and texts that aren't.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_found_texts(void) {
  // The third one is another copy of the name, so that no address can answer the question.
  const char name[] = "count";
  const char *const texts[] = {"mean", NULL, "count", "count", ""};
  int failure_count = check_place(name, texts, 5, 2, "the first of two places, behind one without a text");
  failure_count += check_place("mean", texts, 5, 0, "the first place");
  failure_count += check_place("", texts, 5, 4, "an empty text at the last place");
  failure_count += check_place("coun", texts, 5, UNTOUCHED_PLACE, "the beginning of a text isn't the text");
  failure_count += check_place(name, texts, 2, UNTOUCHED_PLACE, "a place behind the count isn't looked at");
  failure_count += check_place(name, texts, 0, UNTOUCHED_PLACE, "an array without places");
  failure_count += check_place(NULL, texts, 5, UNTOUCHED_PLACE, "no text, also when a place has none");
  return failure_count + check_place(name, NULL, 5, UNTOUCHED_PLACE, "no array");
}

/**
 * Count the different texts of some arrays.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_different_texts(void) {
  // The second "red" is another copy, so that no address can answer the question.
  const char copy[] = "red";
  const char *const texts[] = {"red", "blue", copy, NULL, "", "blue", "re", NULL, ""};
  size_t count = str_count_different_texts(texts, 9);
  int failure_count = unit_test_report("str_count_different_texts()", count == 4, "each text counts once, and a place without one doesn't");
  count = str_count_different_texts(texts, 3);
  failure_count += unit_test_report("str_count_different_texts()", count == 2, "a place behind the count isn't looked at");
  count = str_count_different_texts(&texts[2], 1);
  failure_count += unit_test_report("str_count_different_texts()", count == 1, "one text");
  count = str_count_different_texts(&texts[3], 1);
  failure_count += unit_test_report("str_count_different_texts()", count == 0, "one place without a text");
  count = str_count_different_texts(texts, 0);
  failure_count += unit_test_report("str_count_different_texts()", count == 0, "an array without places");
  count = str_count_different_texts(NULL, 9);
  return failure_count + unit_test_report("str_count_different_texts()", count == 0, "no array");
}

/** {@inheritdoc} */
int run_question_unit_tests(void) {
  int failure_count = check_same_texts();
  failure_count += check_empty_texts();
  failure_count += check_given_texts();
  failure_count += check_text_after();
  failure_count += check_found_texts();
  failure_count += check_different_texts();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
