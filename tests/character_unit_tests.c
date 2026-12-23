#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/strutils.h"
#include "character_unit_tests.h"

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
 *   EXIT_SUCCESS if the bytes and their number are right, otherwise EXIT_FAILURE.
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
  if (size != expected->size || differences != 0) {
    printf("[Failed] st_write_utf8(0x%X) gave %zu bytes instead of %zu, and %d bytes of the buffer are wrong.\n", (unsigned int)expected->character, size, expected->size, differences);
    return EXIT_FAILURE;
  }
  printf("[Passed] st_write_utf8(0x%X) gives %zu bytes.\n", (unsigned int)expected->character, size);
  return EXIT_SUCCESS;
}

/**
 * Checks that st_write_utf8() gives 0 when there is no place for the bytes.
 *
 * @return int
 *   EXIT_SUCCESS if it gives 0, otherwise EXIT_FAILURE.
 */
static int check_utf8_without_place(void) {
  const size_t size = st_write_utf8('A', NULL);
  if (size != 0) {
    printf("[Failed] st_write_utf8() without a place gave %zu instead of 0.\n", size);
    return EXIT_FAILURE;
  }
  printf("[Passed] st_write_utf8() without a place gives 0.\n");
  return EXIT_SUCCESS;
}

/**
 * Checks a word that is written one character after the other.
 *
 * @return int
 *   EXIT_SUCCESS if the text is right, otherwise EXIT_FAILURE.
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
  if (difference != 0) {
    printf("[Failed] Six characters one after the other give another text.\n");
    return EXIT_FAILURE;
  }
  printf("[Passed] Six characters one after the other give their text.\n");
  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if each value is right, otherwise EXIT_FAILURE.
 */
static int check_hexadecimal_values(void) {
  int exit_status = EXIT_SUCCESS;
  int digit_count = 0;
  for (int i = 0; i < CHAR_VALUE_COUNT; ++i) {
    const char character = (char)i;
    const int expected = find_digit_value(character);
    const int value = st_hexadecimal_value(character);
    digit_count += (value >= 0);
    if (value != expected) {
      printf("[Failed] st_hexadecimal_value() of the character %d gave %d instead of %d.\n", i, value, expected);
      exit_status = EXIT_FAILURE;
    }
  }
  if (exit_status == EXIT_SUCCESS) {
    printf("[Passed] st_hexadecimal_value() takes %d of the %d characters.\n", digit_count, CHAR_VALUE_COUNT);
  }
  return exit_status;
}

/** {@inheritdoc} */
int run_character_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_write_utf8(x), st_hexadecimal_value(x) -------------------\n");
  // Run every check; one failed check does not hide the ones after it.
  int exit_status = EXIT_SUCCESS;
  for (size_t i = 0; i < sizeof(utf8_cases) / sizeof(utf8_cases[0]); ++i) {
    if (check_utf8_case(&utf8_cases[i]) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  if (check_utf8_without_place() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_utf8_word() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_hexadecimal_values() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}
