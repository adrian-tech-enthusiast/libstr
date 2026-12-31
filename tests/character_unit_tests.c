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
 * @file character_unit_tests.c
 * @brief The tests of characters in UTF-8: one written, their number, a text cut or copied
 *   between two of them, control characters, and the byte-order mark.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <num.h>
#include <test.h>
#include "../include/str_character.h"
#include "../include/str_copy.h"
#include "character_unit_tests.h"

/**
 * Room for the name of a check: its text and some numbers.
 */
#define NAME_SIZE 128

/**
 * The most bytes that a character has in UTF-8.
 */
#define LONGEST_CHARACTER 4

/**
 * What every byte of a buffer holds before a test writes to it.
 */
#define UNTOUCHED_BYTE '#'

/**
 * One character and its bytes.
 */
struct utf8_case {

  /**
   * The number of the character in Unicode.
   *
   * @var uint32_t character.
   */
  uint32_t character;

  /**
   * The number of its bytes, or 0 when the number is no character.
   *
   * @var size_t size.
   */
  size_t size;

  /**
   * Its bytes, worked out by hand.
   *
   * @var const char *bytes.
   */
  const char *bytes;
};

/**
 * The most bytes of a text that is cut, and one more length.
 */
#define CUT_LENGTH_COUNT 8

/**
 * A text, and what is left of it for each length.
 */
struct cut_case {

  /**
   * What the text holds.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * For each length, from 0 to one more than the text has: where the end starts, or how
   * long the start is.
   *
   * @var size_t places[CUT_LENGTH_COUNT].
   */
  size_t places[CUT_LENGTH_COUNT];
};

/**
 * Both sides of each limit, a character between the limits for each number of
 * bytes, and the numbers that are no characters.
 */
static const struct utf8_case utf8_cases[] = {
  {0x0, 1, "\x00"},
  {0x41, 1, "\x41"},
  {0x7F, 1, "\x7F"},
  {0x80, 2, "\xC2\x80"},
  {0xE9, 2, "\xC3\xA9"},
  {0x7FF, 2, "\xDF\xBF"},
  {0x800, 3, "\xE0\xA0\x80"},
  {0x20AC, 3, "\xE2\x82\xAC"},
  {0xD7FF, 3, "\xED\x9F\xBF"},
  {0xD800, 0, ""},
  {0xDC00, 0, ""},
  {0xDFFF, 0, ""},
  {0xE000, 3, "\xEE\x80\x80"},
  {0xFFFF, 3, "\xEF\xBF\xBF"},
  {0x10000, 4, "\xF0\x90\x80\x80"},
  {0x1F600, 4, "\xF0\x9F\x98\x80"},
  {0x10FFFF, 4, "\xF4\x8F\xBF\xBF"},
  {0x110000, 0, ""},
  {UINT32_MAX, 0, ""},
};

/**
 * Check what str_write_utf8() writes for one character, and that the bytes after
 * it stay as they were.
 *
 * @param const struct utf8_case *expected
 *   The character and its bytes.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_utf8_case(const struct utf8_case *expected) {
  char bytes[LONGEST_CHARACTER + 1];
  memset(bytes, UNTOUCHED_BYTE, sizeof(bytes));
  size_t size = str_write_utf8(expected->character, bytes);
  int differences = 0;
  for (size_t i = 0; i < sizeof(bytes); i++) {
    char wanted = (i < expected->size) ? expected->bytes[i] : UNTOUCHED_BYTE;
    differences += (bytes[i] != wanted);
  }
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "0x%X gives %zu bytes (%zu), of which %d are wrong", (unsigned int)expected->character, expected->size, size, differences);
  return unit_test_report("str_write_utf8()", size == expected->size && differences == 0, name);
}

/**
 * Check what str_write_utf8() writes at both sides of each limit.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_utf8_cases(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(utf8_cases) / sizeof(utf8_cases[0]); i++) {
    failure_count += check_utf8_case(&utf8_cases[i]);
  }
  return failure_count;
}

/**
 * Check that str_write_utf8() gives 0 when there is no place for the bytes.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_utf8_without_place(void) {
  size_t size = str_write_utf8('A', NULL);
  return unit_test_report("str_write_utf8()", size == 0, "it gives 0 without a place");
}

/**
 * Check a word that is written one character after the other.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_utf8_word(void) {
  static const uint32_t characters[] = {'c', 'a', 'f', 0xE9, ' ', 0x20AC};
  static const char expected[] = "caf\xC3\xA9 \xE2\x82\xAC";
  char text[sizeof(expected)] = "";
  size_t length = 0;
  for (size_t i = 0; i < sizeof(characters) / sizeof(characters[0]); i++) {
    length += str_write_utf8(characters[i], &text[length]);
  }
  int difference = memcmp(text, expected, sizeof(expected));
  return unit_test_report("str_write_utf8()", difference == 0, "six characters one after the other give their text");
}

/**
 * Check the end of one text for every length, from none to one more than it has.
 *
 * @param const struct cut_case *expected
 *   The text, and where each end starts.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_text_end(const struct cut_case *expected) {
  size_t text_length = strlen(expected->text);
  int wrong_count = 0;
  for (size_t length = 0; length <= text_length + 1; length++) {
    const char *end = str_text_end(expected->text, length);
    if (end != &expected->text[expected->places[length]]) {
      printf("  The end of %zu bytes starts at another place than %zu.\n", length, expected->places[length]);
      wrong_count++;
    }
  }
  return unit_test_report("str_text_end()", wrong_count == 0, expected->name);
}

/**
 * Check the ends of texts whose characters have one byte to four bytes.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_text_ends(void) {
  static const struct cut_case cases[] = {
    {"an empty text", "", {0, 0}},
    {"characters of one byte", "a/bc", {4, 3, 2, 1, 0, 0}},
    {"a character of two bytes", "a\xC3\xA9" "b", {4, 3, 3, 1, 0, 0}},
    {"a character of three bytes", "a\xE2\x82\xAC" "b", {5, 4, 4, 4, 1, 0, 0}},
    {"a character of four bytes", "a\xF0\x9F\x98\x80" "b", {6, 5, 5, 5, 5, 1, 0, 0}},
    {"a last character without room", "a\xC3\xA9", {3, 3, 1, 0, 0}},
    // A text that fits is given whole, also when it begins in the middle of a character.
    {"a text that begins with a following byte", "\xA9" "b", {2, 1, 0, 0}},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_text_end(&cases[i]);
  }
  static const char text[] = "abc";
  const char *whole = str_text_end(text, SIZE_MAX);
  failure_count += unit_test_report("str_text_end()", whole == text, "the largest length gives the whole text");
  const char *nothing = str_text_end(NULL, 3);
  failure_count += unit_test_report("str_text_end()", nothing == NULL, "it gives NULL without a text");
  return failure_count;
}

/**
 * Texts whose characters have one byte to four bytes, and how long each start is. Even the whole
 * of the text that was cut before ends in the middle of a character. What isn't UTF-8 is counted
 * as it is.
 */
static const struct cut_case start_cases[] = {
  {"an empty text", "", {0, 0}},
  {"characters of one byte", "a/bc", {0, 1, 2, 3, 4, 4}},
  {"a character of two bytes", "a\xC3\xA9" "b", {0, 1, 1, 3, 4, 4}},
  {"a character of three bytes", "a\xE2\x82\xAC" "b", {0, 1, 1, 1, 4, 5, 5}},
  {"a character of four bytes", "a\xF0\x9F\x98\x80" "b", {0, 1, 1, 1, 1, 5, 6, 6}},
  {"two characters of several bytes, the first without room", "\xC3\xA9\xE2\x82\xAC", {0, 0, 2, 2, 2, 5, 5}},
  {"a text that was cut before", "a\xE2\x82", {0, 1, 1, 1, 1}},
  {"a text of Latin-1, whose last letter begins a character of UTF-8", "caf\xE9", {0, 1, 2, 3, 3, 3}},
  {"a text that begins with following bytes", "\xA9\xA9" "b", {0, 1, 2, 3, 3}},
  {"a following byte behind a whole character", "a\xA9", {0, 1, 2, 2}},
};

/**
 * Find the length of a text's start, in a copy that ends with the last byte which
 * str_text_start() may read. So the memory checks that run the tests see a read behind it.
 *
 * @param const char *text
 *   The text.
 * @param size_t length
 *   The most bytes of the start. It can be one more than the text has.
 *
 * @return size_t
 *   What str_text_start() gives; SIZE_MAX when there is no memory for the copy.
 */
static size_t find_start_length(const char *text, size_t length) {
  char *block = allocator_allocate(length + 1, sizeof(char));
  if (block == NULL) {
    return SIZE_MAX;
  }

  // A length of 0 needs a block too, so the copy stands behind one byte.
  memcpy(&block[1], text, length);
  size_t start_length = str_text_start(&block[1], length);
  allocator_free(block);
  return start_length;
}

/**
 * Check the start of one text for every length, from none to one more than it has.
 *
 * @param const struct cut_case *expected
 *   The text, and how long each start is.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_text_start(const struct cut_case *expected) {
  size_t text_length = strlen(expected->text);
  int wrong_count = 0;
  for (size_t length = 0; length <= text_length + 1; length++) {
    size_t start_length = find_start_length(expected->text, length);
    if (start_length != expected->places[length]) {
      printf("  Of %zu bytes, %zu fit, and %zu is right.\n", length, start_length, expected->places[length]);
      wrong_count++;
    }
  }
  return unit_test_report("str_text_start()", wrong_count == 0, expected->name);
}

/**
 * Check the starts of texts whose characters have one byte to four bytes.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_text_starts(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(start_cases) / sizeof(start_cases[0]); i++) {
    failure_count += check_text_start(&start_cases[i]);
  }
  size_t whole_length = str_text_start("caf\xC3\xA9", SIZE_MAX);
  failure_count += unit_test_report("str_text_start()", whole_length == 5, "the largest length gives the whole text");
  size_t missing_length = str_text_start(NULL, 3);
  failure_count += unit_test_report("str_text_start()", missing_length == 0, "it gives 0 without a text");
  return failure_count;
}

/**
 * Tell how many bytes a control character at the start of a text has, from its number in
 * Unicode.
 *
 * @param uint32_t character
 *   The first character of the text.
 *
 * @return size_t
 *   The number of bytes; 0 when it is no control character.
 */
static size_t find_control_length(uint32_t character) {
  if (character >= 0x80 && character <= 0x9F) {
    return 2;
  }
  bool is_short_control = (character >= 0x01 && character <= 0x1F) || character == 0x7F;
  return (is_short_control) ? 1 : 0;
}

/**
 * Check every character up to U+07FF. These are all with one byte and with two.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_control_lengths(void) {
  int wrong_count = 0;
  for (uint32_t character = 0; character <= 0x7FF; character++) {
    char text[] = "####";
    (void)str_write_utf8(character, text);
    size_t length = str_control_length(text);
    size_t expected_length = find_control_length(character);
    if (length != expected_length) {
      printf("  U+%04X gives %zu instead of %zu.\n", (unsigned int)character, length, expected_length);
      wrong_count++;
    }
  }
  return unit_test_report("str_control_length()", wrong_count == 0, "it knows each control character with one byte or two");
}

/**
 * Check texts that begin with no control character.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_missing_controls(void) {
  static const struct cut_case cases[] = {
    {"no text gives 0", NULL, {0}},
    {"an empty text gives 0", "", {0}},
    {"a control character behind a letter gives 0", "a\n", {0}},
    {"the first of two bytes alone gives 0", "\xC2", {0}},
    {"the second of two bytes alone gives 0", "\x85", {0}},
    {"the character behind the last control character gives 0", "\xC2\xA0", {0}},
    {"a character of three bytes gives 0", "\xE2\x82\xAC", {0}},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    size_t length = str_control_length(cases[i].text);
    failure_count += unit_test_report("str_control_length()", length == cases[i].places[0], cases[i].name);
  }
  return failure_count;
}

/**
 * Copy a text or its start, with the function for a whole text when the closing zero byte is among
 * the bytes that may be read.
 *
 * @param const char *text
 *   The text.
 * @param size_t length
 *   How many of its bytes may be read.
 * @param size_t whole_length
 *   How many bytes stand in front of its closing zero byte.
 * @param char *copy
 *   Receives the copy.
 * @param size_t size
 *   The size of the copy.
 */
static void copy_start(const char *text, size_t length, size_t whole_length, char *copy, size_t size) {
  if (length > whole_length) {
    str_copy_text_into(text, copy, size);
  } else {
    str_copy_characters_into(text, length, copy, size);
  }
}

/**
 * Tell whether a text or its start is copied right, from a block that ends with the last byte
 * which may be read into one that ends with the last byte which may be written.
 *
 * @param const struct cut_case *expected
 *   The text, and how long each start is.
 * @param size_t length
 *   How many bytes of the text the function gets, at most one more than it has.
 * @param size_t size
 *   The size of the copy, at least 1.
 *
 * @return bool
 *   True when the copy is right.
 */
static bool is_start_copied(const struct cut_case *expected, size_t length, size_t size) {
  size_t whole_length = strlen(expected->text);
  size_t text_length = num_smaller_size(length, whole_length);

  // Whatever fits is copied whole, also when it ends in the middle of a character.
  size_t start_length = (text_length < size) ? text_length : expected->places[size - 1];
  char *text = allocator_allocate(length + 1, sizeof(char));
  char *copy = allocator_allocate(size, sizeof(char));
  bool is_right = false;
  if (text != NULL && copy != NULL) {
    memcpy(&text[1], expected->text, length);
    memset(copy, UNTOUCHED_BYTE, size);
    copy_start(&text[1], length, whole_length, copy, size);
    is_right = memcmp(copy, expected->text, start_length) == 0 && copy[start_length] == '\0';
  }
  allocator_free(text);
  allocator_free(copy);
  return is_right;
}

/**
 * Check the copies of the starts of one text, with every length and every size.
 *
 * @param const struct cut_case *expected
 *   The text, and how long each start is.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_copied_start(const struct cut_case *expected) {
  size_t text_length = strlen(expected->text);
  int wrong_count = 0;
  for (size_t length = 0; length <= text_length + 1; length++) {
    for (size_t size = 1; size <= text_length + 2; size++) {
      if (!is_start_copied(expected, length, size)) {
        printf("  %zu bytes into %zu are copied in the wrong way.\n", length, size);
        wrong_count++;
      }
    }
  }
  return unit_test_report("str_copy_characters_into()", wrong_count == 0, expected->name);
}

/**
 * Check the copies of all starts.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_copied_starts(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(start_cases) / sizeof(start_cases[0]); i++) {
    failure_count += check_copied_start(&start_cases[i]);
  }
  return failure_count;
}

/**
 * Check a copy of the whole text, calls without a text or without room, and a text that stands in
 * the array itself.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_special_starts(void) {
  char copy[] = "########";
  str_copy_characters_into("caf\xC3\xA9", SIZE_MAX, copy, sizeof(copy));
  int failure_count = unit_test_text("str_copy_characters_into(): the largest length stands for the whole text", copy, "caf\xC3\xA9");
  str_copy_text_into("caf\xE9", copy, sizeof(copy));
  failure_count += unit_test_text("str_copy_text_into(): a name of Latin-1 that fits is whole", copy, "caf\xE9");
  str_copy_characters_into(NULL, 3, copy, sizeof(copy));
  failure_count += unit_test_text("str_copy_characters_into(): no text gives an empty copy", copy, "");
  copy[0] = UNTOUCHED_BYTE;
  str_copy_text_into(NULL, copy, sizeof(copy));
  failure_count += unit_test_text("str_copy_text_into(): no text gives an empty copy", copy, "");
  copy[0] = UNTOUCHED_BYTE;
  str_copy_characters_into("abc", 3, copy, 0);
  str_copy_text_into("abc", copy, 0);
  failure_count += unit_test_report("str_copy_text_into()", copy[0] == UNTOUCHED_BYTE, "with a size of 0, nothing is written");

  // It may not crash.
  str_copy_characters_into("abc", 3, NULL, 4);
  str_copy_text_into("abc", NULL, 4);

  char text[] = "one-two-three";
  str_copy_text_into(&text[4], text, sizeof(text));
  failure_count += unit_test_text("str_copy_text_into(): a text that stands in the array, behind its place", text, "two-three");
  size_t room = sizeof(text) - 4;
  str_copy_text_into(text, &text[4], room);
  return failure_count + unit_test_text("str_copy_text_into(): a text that stands in the array, in front of its place", text, "two-two-three");
}

/**
 * Check the question that a caller asks before the copy when it has to know whether something is
 * missing, with a text that just fits and one that is a byte too long.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_question_before_copy(void) {
  static const char text[] = "caf\xC3\xA9 au lait";
  int wrong_count = 0;
  for (size_t size = 1; size <= sizeof(text) + 2; size++) {
    char copy[sizeof(text) + 2];
    bool is_missing = (strlen(text) >= size);
    str_copy_text_into(text, copy, size);
    bool is_whole = (strcmp(copy, text) == 0);
    wrong_count += (is_missing == is_whole) ? 1 : 0;
  }
  int failure_count = unit_test_report("str_copy_text_into()", wrong_count == 0, "strlen(text) >= size says for every size whether something is missing");
  char fitting[sizeof(text)] = "";
  str_copy_text_into(text, fitting, sizeof(fitting));
  failure_count += unit_test_text("str_copy_text_into(): a text that just fits is whole", fitting, text);
  char shorter[sizeof(text) - 1] = "";
  str_copy_text_into(text, shorter, sizeof(shorter));
  failure_count += unit_test_text("str_copy_text_into(): a text that is one byte too long loses its last character", shorter, "caf\xC3\xA9 au lai");
  char small[5] = "";
  str_copy_text_into(text, small, sizeof(small));
  return failure_count + unit_test_text("str_copy_text_into(): a character that doesn't fit whole is left away", small, "caf");
}

/**
 * Print a text into a block of its size, and let str_end_cut_text() end it.
 *
 * @param const struct cut_case *expected
 *   The text, and how long each start is.
 * @param size_t size
 *   The size, at least 2: gcc refuses a print that has room for the zero byte only.
 *
 * @return bool
 *   True when the text and the result are right.
 */
static bool is_cut_ended(const struct cut_case *expected, size_t size) {
  char *text = allocator_allocate(size, sizeof(char));
  if (text == NULL) {
    return false;
  }
  int length = snprintf(text, size, "%s", expected->text);
  int status = str_end_cut_text(text, size, length);
  size_t text_length = strlen(expected->text);

  // A whole text stays as it is, also when it ends in the middle of a character.
  bool is_whole = (text_length < size);
  size_t right_length = (is_whole) ? text_length : expected->places[size - 1];
  bool has_bytes = memcmp(text, expected->text, right_length) == 0 && text[right_length] == '\0';
  allocator_free(text);
  return has_bytes && status == 1 - is_whole;
}

/**
 * Check texts that snprintf() has cut, with every size, and what it leaves after an error.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_cut_texts(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(start_cases) / sizeof(start_cases[0]); i++) {
    size_t text_length = strlen(start_cases[i].text);
    int wrong_count = 0;
    for (size_t size = 2; size <= text_length + 2; size++) {
      if (!is_cut_ended(&start_cases[i], size)) {
        printf("  A size of %zu is ended in the wrong way.\n", size);
        wrong_count++;
      }
    }
    failure_count += unit_test_report("str_end_cut_text()", wrong_count == 0, start_cases[i].name);
  }

  // Without a closing zero byte, as C allows it after an error.
  char text[3] = {'a', 'b', 'c'};
  int status = str_end_cut_text(text, sizeof(text), -1);
  failure_count += unit_test_report("str_end_cut_text()", status == 1 && text[0] == '\0', "after an error of snprintf(), the text is empty");
  text[0] = '\0';
  status = str_end_cut_text(text, 1, 5);
  failure_count += unit_test_report("str_end_cut_text()", status == 1 && text[0] == '\0', "with a size of 1, there is room for the zero byte only");
  text[0] = UNTOUCHED_BYTE;
  status = str_end_cut_text(text, 0, 5);
  failure_count += unit_test_report("str_end_cut_text()", status == 1 && text[0] == UNTOUCHED_BYTE, "with a size of 0, nothing is written");
  status = str_end_cut_text(NULL, 3, 5);
  return failure_count + unit_test_report("str_end_cut_text()", status == 1, "no text is no whole one");
}

/**
 * Check the number of characters of some texts.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_counted_characters(void) {
  static const struct cut_case cases[] = {
    {"no text", NULL, {0}},
    {"an empty text", "", {0}},
    {"three letters", "abc", {3}},
    {"characters of 1, 2, 3 and 4 bytes", "a\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80", {4}},
    {"a letter, and an accent that is a character of its own", "e\xCC\x81", {2}},
    {"a following byte that begins nothing", "\xA9" "a", {1}},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    size_t count = str_count_characters(cases[i].text);
    failure_count += unit_test_report("str_count_characters()", count == cases[i].places[0], cases[i].name);
  }
  return failure_count;
}

/**
 * A text, and the same one without its control characters.
 */
struct replaced_case {

  /**
   * What the text holds.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * What is left of it.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Check texts with control characters and without.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_replaced_controls(void) {
  static const struct replaced_case cases[] = {
    {"str_replace_controls(): an empty text", "", ""},
    {"str_replace_controls(): a text without one", "a b\xC3\xA9", "a b\xC3\xA9"},
    {"str_replace_controls(): a line break and a tab", "a\r\nb\tc", "a  b c"},
    {"str_replace_controls(): the first and the last one with one byte", "\x01\x1F\x7F", "   "},
    // Two bytes become one, so what follows moves.
    {"str_replace_controls(): the first and the last one with two bytes", "a\xC2\x80" "b\xC2\x9F" "c", "a b c"},
    {"str_replace_controls(): the first of two bytes alone", "a\xC2", "a\xC2"},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    char text[16] = "";
    (void)snprintf(text, sizeof(text), "%s", cases[i].text);
    str_replace_controls(text);
    failure_count += unit_test_text(cases[i].name, text, cases[i].expected);
  }

  // It does nothing. A write would end the program here.
  str_replace_controls(NULL);
  return failure_count;
}

/**
 * Check texts that begin with a byte-order mark, and texts that don't.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_byte_order_marks(void) {
  size_t length = str_byte_order_mark_length("\xEF\xBB\xBF" "id", SIZE_MAX);
  int failure_count = unit_test_report("str_byte_order_mark_length()", length == 3, "a mark in front of a text");
  length = str_byte_order_mark_length("\xEF\xBB\xBF", 3);
  failure_count += unit_test_report("str_byte_order_mark_length()", length == 3, "a mark alone");

  // The byte that isn't looked at is not in the block.
  char *start = allocator_allocate(2, sizeof(char));
  if (start != NULL) {
    memcpy(start, "\xEF\xBB", 2);
  }
  length = str_byte_order_mark_length(start, 2);
  failure_count += unit_test_report("str_byte_order_mark_length()", start != NULL && length == 0, "only two bytes to look at");
  allocator_free(start);
  length = str_byte_order_mark_length("\xEF\xBB", SIZE_MAX);
  failure_count += unit_test_report("str_byte_order_mark_length()", length == 0, "a text that ends in the mark");
  length = str_byte_order_mark_length("a\xEF\xBB\xBF", SIZE_MAX);
  failure_count += unit_test_report("str_byte_order_mark_length()", length == 0, "a mark behind a letter");
  length = str_byte_order_mark_length("", SIZE_MAX);
  failure_count += unit_test_report("str_byte_order_mark_length()", length == 0, "an empty text");
  length = str_byte_order_mark_length(NULL, 3);
  return failure_count + unit_test_report("str_byte_order_mark_length()", length == 0, "no text");
}

/** {@inheritdoc} */
int run_character_unit_tests(void) {
  int failure_count = check_utf8_cases();
  failure_count += check_utf8_without_place();
  failure_count += check_utf8_word();
  failure_count += check_text_ends();
  failure_count += check_text_starts();
  failure_count += check_control_lengths();
  failure_count += check_missing_controls();
  failure_count += check_copied_starts();
  failure_count += check_special_starts();
  failure_count += check_question_before_copy();
  failure_count += check_cut_texts();
  failure_count += check_counted_characters();
  failure_count += check_replaced_controls();
  failure_count += check_byte_order_marks();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
