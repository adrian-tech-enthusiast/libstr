/**
 * @file character_unit_tests.c
 * @brief The tests of UTF-8, the end of a text, and hexadecimal digits.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/strutils.h"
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
 * The number of values that a char can have.
 */
#define CHAR_VALUE_COUNT 256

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
  {UINT32_MAX, 0, ""}
};

/**
 * The hexadecimal digits in the order of their values, first in small letters
 * and then in capitals.
 */
static const char small_digits[] = "0123456789abcdef";
static const char capital_digits[] = "0123456789ABCDEF";

/**
 * Check what st_write_utf8() writes for one character, and that the bytes after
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
  size_t size = st_write_utf8(expected->character, bytes);
  int differences = 0;
  for (size_t i = 0; i < sizeof(bytes); ++i) {
    char wanted = (i < expected->size) ? expected->bytes[i] : UNTOUCHED_BYTE;
    differences += (bytes[i] != wanted);
  }
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "0x%X gives %zu bytes (%zu), of which %d are wrong", (unsigned int)expected->character, expected->size, size, differences);
  return unit_test_report("st_write_utf8()", size == expected->size && differences == 0, name);
}

/**
 * Check that st_write_utf8() gives 0 when there is no place for the bytes.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_utf8_without_place(void) {
  size_t size = st_write_utf8('A', NULL);
  return unit_test_report("st_write_utf8()", size == 0, "it gives 0 without a place");
}

/**
 * Check a word that is written one character after the other.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_utf8_word(void) {
  const uint32_t characters[] = {'c', 'a', 'f', 0xE9, ' ', 0x20AC};
  const char expected[] = "caf\xC3\xA9 \xE2\x82\xAC";
  char text[sizeof(expected)] = "";
  size_t length = 0;
  for (size_t i = 0; i < sizeof(characters) / sizeof(characters[0]); ++i) {
    length += st_write_utf8(characters[i], &text[length]);
  }
  int difference = memcmp(text, expected, sizeof(expected));
  return unit_test_report("st_write_utf8()", difference == 0, "six characters one after the other give their text");
}

/**
 * Check the end of one text for every length, from none to one more than it has.
 *
 * @param const char *text
 *   The text.
 * @param const size_t *starts
 *   For each length, where the end has to start.
 * @param const char *text_name
 *   What the text holds, for the name of the check.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_text_end(const char *text, const size_t *starts, const char *text_name) {
  size_t text_length = strlen(text);
  int wrong_count = 0;
  for (size_t length = 0; length <= text_length + 1; ++length) {
    const char *end = st_text_end(text, length);
    if (end != &text[starts[length]]) {
      printf("  The end of %zu bytes starts at another place than %zu.\n", length, starts[length]);
      wrong_count++;
    }
  }
  return unit_test_report("st_text_end()", wrong_count == 0, text_name);
}

/**
 * Check the ends of texts whose characters have one byte to four bytes.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_text_ends(void) {
  int failures = 0;
  const size_t empty_starts[] = {0, 0};
  failures += check_text_end("", empty_starts, "an empty text");
  const size_t plain_starts[] = {4, 3, 2, 1, 0, 0};
  failures += check_text_end("a/bc", plain_starts, "characters of one byte");
  // A character of two bytes, three and four, each between two letters.
  const size_t two_byte_starts[] = {4, 3, 3, 1, 0, 0};
  failures += check_text_end("a\xC3\xA9" "b", two_byte_starts, "a character of two bytes");
  const size_t three_byte_starts[] = {5, 4, 4, 4, 1, 0, 0};
  failures += check_text_end("a\xE2\x82\xAC" "b", three_byte_starts, "a character of three bytes");
  const size_t four_byte_starts[] = {6, 5, 5, 5, 5, 1, 0, 0};
  failures += check_text_end("a\xF0\x9F\x98\x80" "b", four_byte_starts, "a character of four bytes");
  // The last character of a text can be the one that has no room.
  const size_t last_starts[] = {3, 3, 1, 0, 0};
  failures += check_text_end("a\xC3\xA9", last_starts, "a last character without room");
  // A text that fits is given whole, also when it begins in the middle of a character.
  const size_t cut_starts[] = {2, 1, 0, 0};
  failures += check_text_end("\xA9" "b", cut_starts, "a text that begins with a following byte");
  const char text[] = "abc";
  const char *whole = st_text_end(text, SIZE_MAX);
  failures += unit_test_report("st_text_end()", whole == text, "the largest length gives the whole text");
  const char *nothing = st_text_end(NULL, 3);
  failures += unit_test_report("st_text_end()", nothing == NULL, "it gives NULL without a text");
  return failures;
}

/**
 * Check the start of one text for every length, from none to one more than it has.
 *
 * Each length is tried with a copy of just as many bytes and no closing NUL, so the
 * memory checks that run the tests see a read behind them.
 *
 * @param const char *text
 *   The text.
 * @param const size_t *expected_lengths
 *   For each length, how much of the text has to fit.
 * @param const char *text_name
 *   What the text holds, for the name of the check.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_text_start(const char *text, const size_t *expected_lengths, const char *text_name) {
  size_t text_length = strlen(text);
  int wrong_count = 0;
  for (size_t length = 0; length <= text_length + 1; ++length) {
    char *copy = allocator_allocate(length + 1, sizeof(char));
    if (copy == NULL) {
      return unit_test_report("allocator_allocate()", 0, "there is memory for a copy");
    }
    // The copy stands at the end of its block. The longest one has its closing NUL.
    memcpy(&copy[1], text, length);
    size_t start_length = st_text_start(&copy[1], length);
    allocator_free(copy);
    if (start_length != expected_lengths[length]) {
      printf("  Of %zu bytes, %zu fit, and %zu is right.\n", length, start_length, expected_lengths[length]);
      wrong_count++;
    }
  }
  return unit_test_report("st_text_start()", wrong_count == 0, text_name);
}

/**
 * Check the starts of texts whose characters have one byte to four bytes.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_text_starts(void) {
  int failures = 0;
  const size_t empty_lengths[] = {0, 0};
  failures += check_text_start("", empty_lengths, "an empty text");
  const size_t plain_lengths[] = {0, 1, 2, 3, 4, 4};
  failures += check_text_start("a/bc", plain_lengths, "characters of one byte");
  const size_t two_byte_lengths[] = {0, 1, 1, 3, 4, 4};
  failures += check_text_start("a\xC3\xA9" "b", two_byte_lengths, "a character of two bytes");
  const size_t three_byte_lengths[] = {0, 1, 1, 1, 4, 5, 5};
  failures += check_text_start("a\xE2\x82\xAC" "b", three_byte_lengths, "a character of three bytes");
  const size_t four_byte_lengths[] = {0, 1, 1, 1, 1, 5, 6, 6};
  failures += check_text_start("a\xF0\x9F\x98\x80" "b", four_byte_lengths, "a character of four bytes");
  // Two characters without a letter between them, and a first one that doesn't fit.
  const size_t neighbour_lengths[] = {0, 0, 2, 2, 2, 5, 5};
  failures += check_text_start("\xC3\xA9\xE2\x82\xAC", neighbour_lengths, "two characters of several bytes");
  // Somebody else cut this text, so even the whole of it ends in the middle of one.
  const size_t cut_lengths[] = {0, 1, 1, 1, 1};
  failures += check_text_start("a\xE2\x82", cut_lengths, "a text that was cut before");
  // What isn't UTF-8 is counted as it is.
  const size_t following_lengths[] = {0, 1, 2, 3, 3};
  failures += check_text_start("\xA9\xA9" "b", following_lengths, "a text that begins with following bytes");
  size_t whole_length = st_text_start("caf\xC3\xA9", SIZE_MAX);
  failures += unit_test_report("st_text_start()", whole_length == 5, "the largest length gives the whole text");
  size_t missing_length = st_text_start(NULL, 3);
  failures += unit_test_report("st_text_start()", missing_length == 0, "it gives 0 without a text");
  return failures;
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
  int is_short_control = (character >= 0x01 && character <= 0x1F) || character == 0x7F;
  return (is_short_control != 0) ? 1 : 0;
}

/**
 * Check every character up to U+07FF, which are all with one byte and with two, and one
 * byte alone that would be the first of two.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_control_lengths(void) {
  int wrong_count = 0;
  for (uint32_t character = 0; character <= 0x7FF; character++) {
    char text[] = "####";
    size_t size = st_write_utf8(character, text);
    size_t length = st_control_length(text);
    size_t expected_length = find_control_length(character);
    if (length != expected_length) {
      printf("  U+%04X has %zu bytes, and gives %zu instead of %zu.\n", (unsigned int)character, size, length, expected_length);
      wrong_count++;
    }
  }
  int failures = unit_test_report("st_control_length()", wrong_count == 0, "it knows each control character with one byte or two");
  static const char *const texts[] = {"", "a\n", "\xC2", "\xC2\xA0", "\x85", "\xE2\x82\xAC", NULL};
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    size_t length = st_control_length(texts[i]);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "no control character stands at the start of text %zu (%zu)", i, length);
    failures += unit_test_report("st_control_length()", length == 0, name);
  }
  return failures;
}

/**
 * Give the value that a character must have as a hexadecimal digit.
 *
 * @param char character
 *   The character.
 *
 * @return int
 *   Its place in one of the two lists of digits, or -1 when neither has it.
 */
static int find_digit_value(char character) {
  for (int value = 0; value < 16; ++value) {
    if (small_digits[value] == character || capital_digits[value] == character) {
      return value;
    }
  }
  return -1;
}

/**
 * Check the value of all 256 characters as a hexadecimal digit.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_hexadecimal_values(void) {
  int wrong_count = 0;
  int digit_count = 0;
  for (int i = 0; i < CHAR_VALUE_COUNT; ++i) {
    char character = (char)i;
    int expected = find_digit_value(character);
    int value = st_hexadecimal_value(character);
    digit_count += (value >= 0);
    if (value != expected) {
      printf("  The character %d gave %d instead of %d.\n", i, value, expected);
      wrong_count++;
    }
  }
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "each of the %d characters has its value, and %d are digits", CHAR_VALUE_COUNT, digit_count);
  return unit_test_report("st_hexadecimal_value()", wrong_count == 0, name);
}

/** {@inheritdoc} */
int run_character_unit_tests(void) {
  // Show friendly message.
  printf("------------------- the characters of a text -------------------\n");
  // Run every check; one failed check does not hide the ones after it.
  int failures = 0;
  for (size_t i = 0; i < sizeof(utf8_cases) / sizeof(utf8_cases[0]); ++i) {
    failures += check_utf8_case(&utf8_cases[i]);
  }
  failures += check_utf8_without_place();
  failures += check_utf8_word();
  failures += check_text_ends();
  failures += check_text_starts();
  failures += check_control_lengths();
  failures += check_hexadecimal_values();
  printf("\n");
  // Return exit status.
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
