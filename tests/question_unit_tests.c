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

#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/strutils.h"
#include "question_unit_tests.h"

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
   * 1 when they are the same; otherwise 0.
   *
   * @var int is_same.
   */
  int is_same;
};

/**
 * Ask whether characters are the same as another text, with both in blocks of exactly their
 * size. So the memory checks that run the tests see a read behind one of them.
 *
 * @param const struct same_case *line
 *   Both texts.
 *
 * @return int
 *   What st_is_same_text() gives; -1 without memory for the blocks.
 */
static int ask_in_blocks(const struct same_case *line) {
  size_t expected_size = strlen(line->expected) + 1;

  // A length of 0 needs a block too, so the characters stand behind one byte.
  char *text = allocator_allocate(line->length + 1, sizeof(char));
  char *expected = allocator_allocate(expected_size, sizeof(char));
  int is_same = -1;
  if (text != NULL && expected != NULL) {
    memcpy(&text[1], line->text, line->length);
    memcpy(expected, line->expected, expected_size);
    is_same = st_is_same_text(&text[1], line->length, expected);
  }
  allocator_free(text);
  allocator_free(expected);
  return is_same;
}

/**
 * Check characters that are the same as another text, and characters that aren't.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_same_texts(void) {
  static const struct same_case cases[] = {
    {"a name in front of its value", "name=value", 4, "name", 1},
    {"no characters, and the empty text", "name", 0, "", 1},
    {"the last character differs", "namo", 4, "name", 0},
    {"the other text is longer", "name", 4, "names", 0},
    {"the other text is shorter", "names", 5, "name", 0},
    {"no characters, and a text", "name", 0, "name", 0},
    {"capital letters", "Name", 4, "name", 0},
    // A comparison alone would end at the zero byte, and look behind the other text then.
    {"a zero byte among the characters, behind the whole other text", "ab\0cdefghi", 10, "ab", 0},
    {"a zero byte as the last character", "ab", 3, "ab", 0},
    {"a zero byte among as many characters as the other text has", "ab\0d", 4, "abcd", 0},
    {"a zero byte alone, and the empty text", "", 1, "", 0},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    int is_same = ask_in_blocks(&cases[i]);
    failure_count += unit_test_report("st_is_same_text()", is_same == cases[i].is_same, cases[i].name);
  }
  int is_same = st_is_same_text(NULL, 0, "");
  failure_count += unit_test_report("st_is_same_text()", is_same == 0, "no characters at all are not an empty text");
  is_same = st_is_same_text("", 0, NULL);
  return failure_count + unit_test_report("st_is_same_text()", is_same == 0, "nothing to compare with");
}

/**
 * Check texts with something to read, and without.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_empty_texts(void) {
  int is_empty = st_is_empty(NULL);
  int failure_count = unit_test_report("st_is_empty()", is_empty != 0, "no text");
  is_empty = st_is_empty("");
  failure_count += unit_test_report("st_is_empty()", is_empty != 0, "an empty text");
  is_empty = st_is_empty(" ");
  failure_count += unit_test_report("st_is_empty()", is_empty == 0, "a blank is something to read");
  is_empty = st_is_empty("a");
  return failure_count + unit_test_report("st_is_empty()", is_empty == 0, "a letter");
}

/**
 * Check arrays with a text at each place, and arrays with a hole.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_given_texts(void) {
  const char *const texts[] = {"a", "", "c", NULL};
  int are_given = st_are_given(texts, 3);
  int failure_count = unit_test_report("st_are_given()", are_given != 0, "three texts, one of them empty");
  are_given = st_are_given(texts, 4);
  failure_count += unit_test_report("st_are_given()", are_given == 0, "the last place has none");
  are_given = st_are_given(&texts[3], 1);
  failure_count += unit_test_report("st_are_given()", are_given == 0, "the only place has none");
  are_given = st_are_given(&texts[3], 0);
  failure_count += unit_test_report("st_are_given()", are_given != 0, "an array without places");
  are_given = st_are_given(NULL, 0);
  failure_count += unit_test_report("st_are_given()", are_given != 0, "no array, and no places");
  are_given = st_are_given(NULL, 1);
  return failure_count + unit_test_report("st_are_given()", are_given == 0, "no array, which should have a place");
}

/**
 * Check what follows the beginning of a text.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_text_after(void) {
  static const char text[] = "after-12";
  const char *rest = st_text_after(text, "after-");
  int failure_count = unit_test_report("st_text_after()", rest == &text[6], "the place behind the beginning");
  rest = st_text_after(text, text);
  failure_count += unit_test_report("st_text_after()", rest == &text[8], "nothing follows: the closing zero byte");
  rest = st_text_after(text, "");
  failure_count += unit_test_report("st_text_after()", rest == text, "every text begins with the empty one");
  rest = st_text_after(text, "before-");
  failure_count += unit_test_report("st_text_after()", rest == NULL, "another beginning");
  rest = st_text_after("aft", "after-");
  failure_count += unit_test_report("st_text_after()", rest == NULL, "the text ends too early");
  rest = st_text_after(NULL, "after-");
  failure_count += unit_test_report("st_text_after()", rest == NULL, "no text");
  rest = st_text_after(text, NULL);
  failure_count += unit_test_report("st_text_after()", rest == NULL, "no beginning");

  // The result of one call is the text of the next one, also when it is NULL.
  const char *middle = st_text_after(text, "after");
  rest = st_text_after(middle, "-");
  failure_count += unit_test_text("st_text_after(): two calls in a row", rest, "12");
  middle = st_text_after(text, "before");
  rest = st_text_after(middle, "-");
  return failure_count + unit_test_report("st_text_after()", rest == NULL, "the first of two calls finds nothing");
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
  size_t place = st_find_text(name, texts, 5);
  int failure_count = unit_test_report("st_find_text()", place == 2, "the first of two places, behind one without a text");
  place = st_find_text("mean", texts, 5);
  failure_count += unit_test_report("st_find_text()", place == 0, "the first place");
  place = st_find_text("", texts, 5);
  failure_count += unit_test_report("st_find_text()", place == 4, "an empty text at the last place");
  place = st_find_text("coun", texts, 5);
  failure_count += unit_test_report("st_find_text()", place == 5, "the beginning of a text isn't the text");
  place = st_find_text(name, texts, 2);
  failure_count += unit_test_report("st_find_text()", place == 2, "a place behind the count isn't looked at");
  place = st_find_text(name, texts, 0);
  failure_count += unit_test_report("st_find_text()", place == 0, "an array without places");
  place = st_find_text(NULL, texts, 5);
  failure_count += unit_test_report("st_find_text()", place == 5, "no text, also when a place has none");
  place = st_find_text(name, NULL, 5);
  return failure_count + unit_test_report("st_find_text()", place == 5, "no array");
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
  size_t count = st_count_different_texts(texts, 9);
  int failure_count = unit_test_report("st_count_different_texts()", count == 4, "each text counts once, and a place without one doesn't");
  count = st_count_different_texts(texts, 3);
  failure_count += unit_test_report("st_count_different_texts()", count == 2, "a place behind the count isn't looked at");
  count = st_count_different_texts(&texts[2], 1);
  failure_count += unit_test_report("st_count_different_texts()", count == 1, "one text");
  count = st_count_different_texts(&texts[3], 1);
  failure_count += unit_test_report("st_count_different_texts()", count == 0, "one place without a text");
  count = st_count_different_texts(texts, 0);
  failure_count += unit_test_report("st_count_different_texts()", count == 0, "an array without places");
  count = st_count_different_texts(NULL, 9);
  return failure_count + unit_test_report("st_count_different_texts()", count == 0, "no array");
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
