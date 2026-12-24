#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
 * Checks what st_write_utf8() writes for one character, and that the bytes after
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
  const size_t size = st_write_utf8(expected->character, bytes);
  int differences = 0;
  for (size_t i = 0; i < sizeof(bytes); ++i) {
    const char wanted = (i < expected->size) ? expected->bytes[i] : UNTOUCHED_BYTE;
    differences += (bytes[i] != wanted);
  }
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "0x%X gives %zu bytes (%zu), of which %d are wrong", (unsigned int)expected->character, expected->size, size, differences);
  return unit_test_report("st_write_utf8()", size == expected->size && differences == 0, name);
}

/**
 * Checks that st_write_utf8() gives 0 when there is no place for the bytes.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_utf8_without_place(void) {
  const size_t size = st_write_utf8('A', NULL);
  return unit_test_report("st_write_utf8()", size == 0, "it gives 0 without a place");
}

/**
 * Checks a word that is written one character after the other.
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
  const int difference = memcmp(text, expected, sizeof(expected));
  return unit_test_report("st_write_utf8()", difference == 0, "six characters one after the other give their text");
}

/**
 * Gives the value that a character must have as a hexadecimal digit.
 *
 * @param const char character
 *   The character.
 *
 * @return int
 *   Its place in one of the two lists of digits, or -1 when neither has it.
 */
static int find_digit_value(const char character) {
  for (int value = 0; value < 16; ++value) {
    if (small_digits[value] == character || capital_digits[value] == character) {
      return value;
    }
  }
  return -1;
}

/**
 * Checks the value of all 256 characters as a hexadecimal digit.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_hexadecimal_values(void) {
  int wrong_count = 0;
  int digit_count = 0;
  for (int i = 0; i < CHAR_VALUE_COUNT; ++i) {
    const char character = (char)i;
    const int expected = find_digit_value(character);
    const int value = st_hexadecimal_value(character);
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
  printf("------------------- st_write_utf8(x), st_hexadecimal_value(x) -------------------\n");
  // Run every check; one failed check does not hide the ones after it.
  int failures = 0;
  for (size_t i = 0; i < sizeof(utf8_cases) / sizeof(utf8_cases[0]); ++i) {
    failures += check_utf8_case(&utf8_cases[i]);
  }
  failures += check_utf8_without_place();
  failures += check_utf8_word();
  failures += check_hexadecimal_values();
  printf("\n");
  // Return exit status.
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
