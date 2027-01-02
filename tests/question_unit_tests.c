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

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include <test_surroundings.h>
#include "../include/str_question.h"
#include "question_unit_tests.h"

/**
 * What a place holds before a call, so that one that isn't written is seen.
 */
#define UNTOUCHED_PLACE 99

/**
 * The most places that an array of texts can have.
 */
#define MOST_PLACES ((size_t)PTRDIFF_MAX / sizeof(const char*))

/**
 * A function that compares characters with another text: str_is_same_text() or
 * str_is_same_in_any_case().
 */
typedef bool (*same_function)(const char *text, size_t length, const char *expected);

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

  /**
   * True when they are the same without regard to capitals.
   *
   * @var bool is_same_in_any_case.
   */
  bool is_same_in_any_case;
};

/**
 * Ask whether characters are the same as another text, with both in blocks of exactly their
 * size. So the memory checks that run the tests see a read behind one of them.
 *
 * @param same_function is_same
 *   The function that compares them.
 * @param const struct same_case *line
 *   Both texts.
 * @param bool expected_answer
 *   The right answer.
 *
 * @return bool
 *   True when the answer is right; false also without memory for the blocks.
 */
static bool is_right_in_blocks(same_function is_same, const struct same_case *line, bool expected_answer) {
  size_t expected_size = strlen(line->expected) + 1;

  // A length of 0 needs a block too, so the characters stand behind one byte.
  char *text = allocator_allocate(line->length + 1, sizeof(*text));
  char *expected = allocator_allocate(expected_size, sizeof(*expected));
  bool is_right = false;
  if (text != NULL && expected != NULL) {
    memcpy(&text[1], line->text, line->length);
    memcpy(expected, line->expected, expected_size);
    bool answer = is_same(&text[1], line->length, expected);
    is_right = (answer == expected_answer);
  }
  allocator_free(text);
  allocator_free(expected);
  return is_right;
}

/**
 * Check characters that are the same as another text, and characters that aren't.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_same_texts(void) {
  static const struct same_case cases[] = {
    {"a name in front of its value", "name=value", 4, "name", true, true},
    {"no characters, and the empty text", "name", 0, "", true, true},
    {"the last character differs", "namo", 4, "name", false, false},
    {"the other text is longer", "name", 4, "names", false, false},
    {"the other text is shorter", "names", 5, "name", false, false},
    {"no characters, and a text", "name", 0, "name", false, false},
    {"a capital letter", "Name", 4, "name", false, true},
    {"capital letters in the other text", ".csv", 4, ".CSV", false, true},
    {"capital letters in both, at other places", "NaMe-10", 7, "nAME-10", false, true},
    {"a capital letter with an accent, and its small one", "\xC3\x89", 2, "\xC3\xA9", false, false},
    {"the same letter with an accent, behind a capital one", "N\xC3\x89", 3, "n\xC3\x89", false, true},
    // A comparison alone would end at the zero byte, and look behind the other text then.
    {"a zero byte among the characters, behind the whole other text", "ab\0cdefghi", 10, "ab", false, false},
    {"a zero byte as the last character", "ab", 3, "ab", false, false},
    {"a zero byte among as many characters as the other text has", "ab\0d", 4, "abcd", false, false},
    {"a zero byte alone, and the empty text", "", 1, "", false, false},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    bool is_right = is_right_in_blocks(str_is_same_text, &cases[i], cases[i].is_same);
    failure_count += unit_test_report("str_is_same_text()", cases[i].name, is_right);
    is_right = is_right_in_blocks(str_is_same_in_any_case, &cases[i], cases[i].is_same_in_any_case);
    failure_count += unit_test_report("str_is_same_in_any_case()", cases[i].name, is_right);
  }
  return failure_count;
}

/**
 * Check both comparisons without characters, and without another text.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_missing_texts(void) {
  bool is_same = str_is_same_text(NULL, 0, "");
  size_t failure_count = unit_test_report("str_is_same_text()", "no characters at all are not an empty text", !is_same);
  is_same = str_is_same_text("", 0, NULL);
  failure_count += unit_test_report("str_is_same_text()", "nothing to compare with", !is_same);
  is_same = str_is_same_in_any_case(NULL, 0, "");
  failure_count += unit_test_report("str_is_same_in_any_case()", "no characters at all are not an empty text", !is_same);
  is_same = str_is_same_in_any_case("", 0, NULL);
  return failure_count + unit_test_report("str_is_same_in_any_case()", "nothing to compare with", !is_same);
}

/**
 * Tell whether two bytes are the same letter, by looking both up in the alphabet.
 *
 * @param char first
 *   The first byte.
 * @param char second
 *   The second byte.
 *
 * @return bool
 *   True when they are the same byte, or a letter from A to Z and its small one.
 */
static bool is_same_letter(char first, char second) {
  static const char capital_letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  static const char small_letters[] = "abcdefghijklmnopqrstuvwxyz";
  if (first == second) {
    return true;
  }
  for (size_t i = 0; i < sizeof(small_letters) - 1; i++) {
    bool is_small_second = (first == capital_letters[i] && second == small_letters[i]);
    bool is_small_first = (first == small_letters[i] && second == capital_letters[i]);
    if (is_small_second || is_small_first) {
      return true;
    }
  }
  return false;
}

/**
 * Compare each byte with each other one without regard to capitals, in the language that is set.
 * The bytes right before and behind both alphabets are among them, and those above 127.
 *
 * @param void *context
 *   The name of the check, a const char **.
 *
 * @return size_t
 *   0 when each answer is right, otherwise 1.
 */
static size_t check_each_pair(void *context) {
  const char *const *name = context;
  size_t wrong_count = 0;
  for (int first = 0; first <= UCHAR_MAX; first++) {
    for (int second = 1; second <= UCHAR_MAX; second++) {
      const char text[] = {(char)first};
      const char expected[] = {(char)second, '\0'};
      bool is_same = str_is_same_in_any_case(text, sizeof(text), expected);
      wrong_count += (is_same != is_same_letter(text[0], expected[0]));
    }
  }
  return unit_test_size(*name, wrong_count, 0);
}

/**
 * Check texts with something to read, and without.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_empty_texts(void) {
  bool is_empty = str_is_empty(NULL);
  size_t failure_count = unit_test_report("str_is_empty()", "no text", is_empty);
  is_empty = str_is_empty("");
  failure_count += unit_test_report("str_is_empty()", "an empty text", is_empty);
  is_empty = str_is_empty(" ");
  failure_count += unit_test_report("str_is_empty()", "a blank is something to read", !is_empty);
  is_empty = str_is_empty("a");
  return failure_count + unit_test_report("str_is_empty()", "a letter", !is_empty);
}

/**
 * Check arrays with a text at each place, and arrays with a hole.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_given_texts(void) {
  const char *const texts[] = {"a", "", "c", NULL};
  bool are_given = str_are_given(texts, 3);
  size_t failure_count = unit_test_report("str_are_given()", "three texts, one of them empty", are_given);
  are_given = str_are_given(texts, 4);
  failure_count += unit_test_report("str_are_given()", "the last place has none", !are_given);
  are_given = str_are_given(&texts[3], 1);
  failure_count += unit_test_report("str_are_given()", "the only place has none", !are_given);
  are_given = str_are_given(&texts[3], 0);
  failure_count += unit_test_report("str_are_given()", "an array without places", are_given);
  are_given = str_are_given(NULL, 0);
  failure_count += unit_test_report("str_are_given()", "no array, and no places", are_given);
  are_given = str_are_given(NULL, 1);
  return failure_count + unit_test_report("str_are_given()", "no array, which should have a place", !are_given);
}

/**
 * Check what follows the beginning of a text.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_text_after(void) {
  static const char text[] = "after-12";
  const char *rest = str_text_after(text, "after-");
  size_t failure_count = unit_test_report("str_text_after()", "the place behind the beginning", rest == &text[6]);
  rest = str_text_after(text, text);
  failure_count += unit_test_report("str_text_after()", "nothing follows: the closing zero byte", rest == &text[8]);
  rest = str_text_after(text, "");
  failure_count += unit_test_report("str_text_after()", "every text begins with the empty one", rest == text);
  rest = str_text_after(text, "before-");
  failure_count += unit_test_report("str_text_after()", "another beginning", rest == NULL);
  rest = str_text_after("aft", "after-");
  failure_count += unit_test_report("str_text_after()", "the text ends too early", rest == NULL);
  rest = str_text_after(NULL, "after-");
  failure_count += unit_test_report("str_text_after()", "no text", rest == NULL);
  rest = str_text_after(text, NULL);
  failure_count += unit_test_report("str_text_after()", "no beginning", rest == NULL);

  // The result of one call is the text of the next one, also when it is NULL.
  const char *middle = str_text_after(text, "after");
  rest = str_text_after(middle, "-");
  failure_count += unit_test_text("str_text_after(): two calls in a row", rest, "12");
  middle = str_text_after(text, "before");
  rest = str_text_after(middle, "-");
  return failure_count + unit_test_report("str_text_after()", "the first of two calls finds nothing", rest == NULL);
}

/**
 * Check the word behind a number. The answer has to be the very text that was given, so the
 * pointers are compared.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_plurals(void) {
  static const char one[] = "row";
  static const char many[] = "rows";
  const char *word = str_choose_plural(1, one, many);
  size_t failure_count = unit_test_report("str_choose_plural()", "1 row", word == one);
  word = str_choose_plural(0, one, many);
  failure_count += unit_test_report("str_choose_plural()", "0 rows", word == many);
  word = str_choose_plural(2, one, many);
  failure_count += unit_test_report("str_choose_plural()", "2 rows", word == many);
  word = str_choose_plural(SIZE_MAX, one, many);
  failure_count += unit_test_report("str_choose_plural()", "the largest number of rows", word == many);
  word = str_choose_plural(1, NULL, many);
  failure_count += unit_test_report("str_choose_plural()", "no word for 1", word == NULL);
  word = str_choose_plural(2, one, NULL);
  return failure_count + unit_test_report("str_choose_plural()", "no word for 2", word == NULL);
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
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_place(const char *text, const char *const *texts, size_t count, size_t expected, const char *name) {
  size_t place = UNTOUCHED_PLACE;
  bool is_there = str_has_text(text, texts, &place, count);
  bool is_there_without_place = str_has_text(text, texts, NULL, count);
  bool is_expected = (expected != UNTOUCHED_PLACE);
  return unit_test_report("str_has_text()", name, place == expected && is_there == is_expected && is_there_without_place == is_expected);
}

/**
 * Check a text that is in an array, and texts that aren't.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_found_texts(void) {
  // The third one is another copy of the name, so that no address can answer the question.
  const char name[] = "count";
  const char *const texts[] = {"mean", NULL, "count", "count", ""};
  size_t failure_count = check_place(name, texts, 5, 2, "the first of two places, behind one without a text");
  failure_count += check_place("mean", texts, 5, 0, "the first place");
  failure_count += check_place("", texts, 5, 4, "an empty text at the last place");
  failure_count += check_place("coun", texts, 5, UNTOUCHED_PLACE, "the beginning of a text isn't the text");
  failure_count += check_place(name, texts, 2, UNTOUCHED_PLACE, "a place behind the count isn't looked at");
  failure_count += check_place(name, texts, 0, UNTOUCHED_PLACE, "an array without places");
  failure_count += check_place(NULL, texts, 5, UNTOUCHED_PLACE, "no text, also when a place has none");
  return failure_count + check_place(name, NULL, 5, UNTOUCHED_PLACE, "no array");
}

/**
 * Count the texts of lists that end with NULL. Where the NULL is the last place of the memory,
 * AddressSanitizer sees a count that goes on.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_counted_texts(void) {
  static const char *const texts[] = {"red", "", "blue", NULL};
  static const char *const early_end[] = {"red", NULL, "blue", NULL};
  static const char *const no_texts[] = {NULL};
  size_t count = str_count_texts(texts);
  size_t failure_count = unit_test_report("str_count_texts()", "three texts, one of them empty", count == 3);
  count = str_count_texts(&texts[2]);
  failure_count += unit_test_report("str_count_texts()", "one text", count == 1);
  count = str_count_texts(early_end);
  failure_count += unit_test_report("str_count_texts()", "a text behind the first NULL doesn't count", count == 1);
  count = str_count_texts(no_texts);
  failure_count += unit_test_report("str_count_texts()", "a list without texts", count == 0);
  count = str_count_texts(NULL);
  return failure_count + unit_test_report("str_count_texts()", "no list", count == 0);
}

/**
 * Count the different texts of some arrays.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_different_texts(void) {
  // The second "red" is another copy, so that no address can answer the question.
  const char copy[] = "red";
  const char *const texts[] = {"red", "blue", copy, NULL, "", "blue", "re", NULL, ""};
  size_t count = str_count_different_texts(texts, 9);
  size_t failure_count = unit_test_report("str_count_different_texts()", "each text counts once, and a place without one doesn't", count == 4);
  count = str_count_different_texts(texts, 3);
  failure_count += unit_test_report("str_count_different_texts()", "a place behind the count isn't looked at", count == 2);
  count = str_count_different_texts(&texts[2], 1);
  failure_count += unit_test_report("str_count_different_texts()", "one text", count == 1);
  count = str_count_different_texts(&texts[3], 1);
  failure_count += unit_test_report("str_count_different_texts()", "one place without a text", count == 0);
  count = str_count_different_texts(texts, 0);
  failure_count += unit_test_report("str_count_different_texts()", "an array without places", count == 0);
  count = str_count_different_texts(NULL, 9);
  return failure_count + unit_test_report("str_count_different_texts()", "no array", count == 0);
}

/**
 * Give counts that no array can have, and the largest one that it can. Behind the two places stands
 * somebody else's memory, and AddressSanitizer sees when it is read.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_impossible_counts(void) {
  static const char *const texts[] = {"red", "blue"};
  bool is_given_below = str_are_given(texts, (size_t)(3 - 4));
  bool is_given_above = str_are_given(texts, MOST_PLACES + 1);
  size_t failure_count = unit_test_report("str_are_given()", "a count that went below 0", !is_given_below);
  failure_count += unit_test_report("str_are_given()", "one place more than an array can have", !is_given_above);
  failure_count += check_place("red", texts, (size_t)(3 - 4), UNTOUCHED_PLACE, "a count that went below 0");
  failure_count += check_place("red", texts, MOST_PLACES + 1, UNTOUCHED_PLACE, "one place more than an array can have");
  failure_count += check_place("blue", texts, MOST_PLACES, 1, "the most places that an array can have");
  size_t count_below = str_count_different_texts(texts, (size_t)(3 - 4));
  size_t count_above = str_count_different_texts(texts, MOST_PLACES + 1);
  failure_count += unit_test_report("str_count_different_texts()", "a count that went below 0", count_below == 0);
  return failure_count + unit_test_report("str_count_different_texts()", "one place more than an array can have", count_above == 0);
}

/** {@inheritdoc} */
size_t run_question_unit_tests(void) {
  const char *name = "str_is_same_in_any_case(): wrong answers for two bytes";
  const char *turkish_name = "str_is_same_in_any_case(): wrong answers in Turkish, where tolower() leaves the I alone";
  size_t failure_count = check_same_texts();
  failure_count += check_missing_texts();
  failure_count += check_each_pair(&name);
  failure_count += unit_test_in_language("tr_TR.utf8", "0,5", check_each_pair, &turkish_name);
  failure_count += check_empty_texts();
  failure_count += check_given_texts();
  failure_count += check_text_after();
  failure_count += check_plurals();
  failure_count += check_found_texts();
  failure_count += check_counted_texts();
  failure_count += check_different_texts();
  failure_count += check_impossible_counts();
  return failure_count;
}
