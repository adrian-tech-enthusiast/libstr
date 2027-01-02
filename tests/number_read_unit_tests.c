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
 * @file number_read_unit_tests.c
 * @brief The tests of the functions that read a number from a text, and of the ones that know its
 *   digits.
 */

#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <allocator_counter_failures.h>
#include <prng.h>
#include <test.h>
#include "../include/str_long_double.h"
#include "../include/str_number.h"
#include "../include/str_status_codes.h"
#include "number_read_unit_tests.h"

/**
 * Room for the name of a check: a few words, a text of up to 64 characters, and numbers.
 */
#define NAME_SIZE 256

/**
 * The value that stands in the caller's variable before each call. A refused
 * text must leave it there.
 */
#define UNTOUCHED_SIZE 4711
#define UNTOUCHED_DOUBLE 4711.25

/**
 * The room for a number as a text.
 */
#define NUMBER_TEXT_SIZE 64

/**
 * Room for the longest number of the checks with long numbers, and for a character behind it.
 */
#define LONG_NUMBER_SIZE 5001

/**
 * The length of a number that needs memory, in the check of what is refused before.
 */
#define LONG_WRONG_LENGTH 200

/**
 * The number of random texts, and the length of the longest one.
 */
#define RANDOM_TEXT_COUNT 100000
#define RANDOM_TEXT_MAX_LENGTH 8

/**
 * The start of the random numbers. It draws the same texts in every run.
 */
#define RANDOM_SEED 1

/**
 * The number of values that a char can have, and how many of them are a hexadecimal digit: the
 * ten digits, and six letters in both cases.
 */
#define CHAR_VALUE_COUNT 256
#define HEXADECIMAL_DIGIT_COUNT 22

/**
 * The hexadecimal digits in the order of their values, first in small letters
 * and then in capitals.
 */
static const char small_digits[] = "0123456789abcdef";
static const char capital_digits[] = "0123456789ABCDEF";

/**
 * The first characters of a text, and the size that they are.
 */
struct size_case {

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * How many of its characters are read.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * The size.
   *
   * @var size_t value.
   */
  size_t value;
};

/**
 * Some characters of a text, and what reading them gives.
 */
struct part_case {

  /**
   * What the check shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The place of the first character.
   *
   * @var size_t start.
   */
  size_t start;

  /**
   * How many characters are read.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * The expected answer.
   *
   * @var enum str_status status.
   */
  enum str_status status;

  /**
   * The expected number. UNTOUCHED_DOUBLE when the characters are refused.
   *
   * @var double value.
   */
  double value;
};

/**
 * A text and the number that it is.
 */
struct double_case {

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The number.
   *
   * @var double value.
   */
  double value;
};

/**
 * A text and the long double that it is.
 */
struct long_double_case {

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The number.
   *
   * @var long double value.
   */
  long double value;
};

/**
 * A text, and the number of digits at its beginning.
 */
struct digits_case {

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
   * How many digits it begins with.
   *
   * @var size_t digit_count.
   */
  size_t digit_count;
};

/**
 * Check that the first characters of a text are a size.
 *
 * @param const char *text
 *   The text. It may have no closing zero byte.
 * @param size_t length
 *   How many of its characters are read.
 * @param size_t expected_value
 *   The size that they are.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_size(const char *text, size_t length, size_t expected_value) {
  size_t value = UNTOUCHED_SIZE;
  enum str_status status = str_parse_size(text, length, &value);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%zu characters are the size %zu (%d, %zu)", length, expected_value, (int)status, value);
  return unit_test_report("str_parse_size()", name, status == STR_OK && value == expected_value);
}

/**
 * Tell whether the first characters of a text are refused for a reason, and the caller's
 * variable stays as it was.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param size_t length
 *   How many of its characters are read.
 * @param enum str_status reason
 *   The reason.
 *
 * @return bool
 *   True when both are true.
 */
static bool is_size_refused(const char *text, size_t length, enum str_status reason) {
  size_t value = UNTOUCHED_SIZE;
  enum str_status status = str_parse_size(text, length, &value);
  return status == reason && value == UNTOUCHED_SIZE;
}

/**
 * Check texts that are a size, or begin with one.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_sizes(void) {
  static const struct size_case cases[] = {
    {"0", 1, 0},
    {"7", 1, 7},
    {"10", 2, 10},
    {"007", 3, 7},
    {"0000000000000000000000000000000000000042", 40, 42},
    {"123,456", 3, 123},
    {"123", 2, 12},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_size(cases[i].text, cases[i].length, cases[i].value);
  }
  return failure_count;
}

/**
 * Check what str_parse_size() does when something is missing.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_missing_size_arguments(void) {
  bool is_refused = is_size_refused("5", 0, STR_WRONG_FORM);
  size_t failure_count = unit_test_report("str_parse_size()", "no characters are refused", is_refused);
  is_refused = is_size_refused(NULL, 1, STR_BAD_ARGUMENT);
  failure_count += unit_test_report("str_parse_size()", "no text is refused", is_refused);
  enum str_status status = str_parse_size("5", 1, NULL);
  failure_count += unit_test_report("str_parse_size()", "no place for the value is refused", status == STR_BAD_ARGUMENT);
  return failure_count;
}

/**
 * Write the largest size as a text.
 *
 * @param char text[NUMBER_TEXT_SIZE]
 *   Receives the text.
 *
 * @return size_t
 *   Its length.
 */
static size_t write_largest_size(char text[NUMBER_TEXT_SIZE]) {
  int length = snprintf(text, NUMBER_TEXT_SIZE, "%zu", SIZE_MAX);
  return (size_t)length;
}

/**
 * Check the largest size, and the sizes that are too large.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_size_limits(void) {
  char text[NUMBER_TEXT_SIZE];
  size_t length = write_largest_size(text);
  size_t failure_count = check_size(text, length, SIZE_MAX);
  text[length] = '0';
  bool is_refused = is_size_refused(text, length + 1, STR_TOO_LARGE);
  failure_count += unit_test_report("str_parse_size()", "the largest size with one more digit is too large", is_refused);

  // Every SIZE_MAX of 16, 32 or 64 bits ends in a 5.
  text[length - 1]++;
  is_refused = is_size_refused(text, length, STR_TOO_LARGE);
  failure_count += unit_test_report("str_parse_size()", "one more than the largest size is too large", is_refused);
  memset(text, '9', sizeof(text));
  is_refused = is_size_refused(text, sizeof(text), STR_TOO_LARGE);
  failure_count += unit_test_report("str_parse_size()", "a size far beyond the largest one is too large", is_refused);
  text[sizeof(text) - 1] = 'x';
  is_refused = is_size_refused(text, sizeof(text), STR_WRONG_FORM);
  failure_count += unit_test_report("str_parse_size()", "a wrong character behind too many digits is wrong, and not too large", is_refused);
  return failure_count;
}

/**
 * Count the texts with a wrong character that are taken: with the character at each place
 * of a number, and alone.
 *
 * @param char wrong_character
 *   The character.
 *
 * @return int
 *   The number of them, which must be 0.
 */
static int count_taken_texts(char wrong_character) {
  int taken_count = 0;
  for (size_t place = 0; place < 5; place++) {
    char text[] = "12345";
    text[place] = wrong_character;
    if (!is_size_refused(text, 5, STR_WRONG_FORM)) {
      printf("  The character %d is taken at place %zu of 5.\n", wrong_character, place);
      taken_count++;
    }
  }

  // Alone, no other digit can make the text wrong.
  if (!is_size_refused(&wrong_character, 1, STR_WRONG_FORM)) {
    printf("  The character %d is taken alone.\n", wrong_character);
    taken_count++;
  }
  return taken_count;
}

/**
 * Check characters that no size has.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_wrong_characters(void) {
  // The last two are the neighbors of the digits.
  static const char wrong_characters[] = {' ', '\t', '+', '-', '.', ',', 'a', 'x', '\0', '\xc3', '/', ':'};
  int taken_count = 0;
  for (size_t i = 0; i < sizeof(wrong_characters); i++) {
    taken_count += count_taken_texts(wrong_characters[i]);
  }
  return unit_test_report("str_parse_size()", "each of 12 wrong characters is refused, at each of 5 places and alone", taken_count == 0);
}

/**
 * Check that str_parse_size() reads no character behind the given length.
 *
 * The digits fill a block of their own, so the memory checks that run the tests see a
 * read behind them.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_size_without_closing_nul(void) {
  char *digits = allocator_allocate(3, sizeof(*digits));
  if (digits == NULL) {
    return unit_test_report("allocator_allocate()", "there is memory for the digits", false);
  }
  memcpy(digits, "987", 3);
  size_t failure_count = check_size(digits, 3, 987);
  allocator_free(digits);
  return failure_count;
}

/**
 * Check the sizes in the one form that a program writes.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_plain_sizes(void) {
  static const char *const refused_texts[] = {"00", "07", "0123", "0x", "+7", "7 ", ""};
  int wrong_count = 0;
  for (size_t i = 0; i < sizeof(refused_texts) / sizeof(refused_texts[0]); i++) {
    size_t value = UNTOUCHED_SIZE;
    size_t length = strlen(refused_texts[i]);
    enum str_status status = str_parse_plain_size(refused_texts[i], length, &value);
    if (status != STR_WRONG_FORM || value != UNTOUCHED_SIZE) {
      printf("  \"%s\" is taken.\n", refused_texts[i]);
      wrong_count++;
    }
  }
  size_t failure_count = unit_test_report("str_parse_plain_size()", "a zero in front, a sign, a blank, and nothing", wrong_count == 0);
  size_t zero = UNTOUCHED_SIZE;
  size_t hundred = UNTOUCHED_SIZE;
  size_t first_digit = UNTOUCHED_SIZE;
  enum str_status zero_status = str_parse_plain_size("0", 1, &zero);
  enum str_status hundred_status = str_parse_plain_size("100", 3, &hundred);
  enum str_status first_status = str_parse_plain_size("07", 1, &first_digit);
  failure_count += unit_test_report("str_parse_plain_size()", "a zero alone", zero_status == STR_OK && zero == 0);
  failure_count += unit_test_report("str_parse_plain_size()", "zeros behind another digit", hundred_status == STR_OK && hundred == 100);
  failure_count += unit_test_report("str_parse_plain_size()", "a digit behind the length isn't read", first_status == STR_OK && first_digit == 0);
  enum str_status large_status = str_parse_plain_size("99999999999999999999999", 23, &zero);
  failure_count += unit_test_report("str_parse_plain_size()", "a number that is too large", large_status == STR_TOO_LARGE && zero == 0);
  enum str_status text_status = str_parse_plain_size(NULL, 2, &zero);
  enum str_status value_status = str_parse_plain_size("07", 2, NULL);
  bool are_refused = text_status == STR_BAD_ARGUMENT && value_status == STR_BAD_ARGUMENT;
  return failure_count + unit_test_report("str_parse_plain_size()", "no text, and no place for the value", are_refused);
}

/**
 * Check a whole number above 0 that is too large, and missing arguments.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_refused_positive_sizes(void) {
  char text[NUMBER_TEXT_SIZE];
  size_t length = write_largest_size(text);

  // Every SIZE_MAX of 16, 32 or 64 bits ends in a 5.
  text[length - 1]++;
  size_t value = UNTOUCHED_SIZE;
  enum str_status large_status = str_parse_positive_size(text, length, &value);
  enum str_status text_status = str_parse_positive_size(NULL, 2, &value);
  enum str_status place_status = str_parse_positive_size("0", 1, NULL);
  bool is_too_large = large_status == STR_TOO_LARGE && value == UNTOUCHED_SIZE;
  bool are_refused = text_status == STR_BAD_ARGUMENT && place_status == STR_BAD_ARGUMENT;
  size_t failure_count = unit_test_report("str_parse_positive_size()", "one more than the largest one", is_too_large);

  // The memory checks that run the tests see a look at the place behind the only character.
  static const char only_digit[1] = {'0'};
  enum str_status end_status = str_parse_positive_size(&only_digit[1], 0, &value);
  failure_count += unit_test_report("str_parse_positive_size()", "no character is left in the array", end_status == STR_WRONG_FORM);
  return failure_count + unit_test_report("str_parse_positive_size()", "no text, and no place for the value", are_refused);
}

/**
 * Check the whole numbers above 0.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_positive_sizes(void) {
  static const char *const refused_texts[] = {"0", "00", "07", "+7", "-7", "7 ", "7a", ""};
  int wrong_count = 0;
  for (size_t i = 0; i < sizeof(refused_texts) / sizeof(refused_texts[0]); i++) {
    size_t value = UNTOUCHED_SIZE;
    size_t length = strlen(refused_texts[i]);
    enum str_status status = str_parse_positive_size(refused_texts[i], length, &value);
    if (status != STR_WRONG_FORM || value != UNTOUCHED_SIZE) {
      printf("  \"%s\" is taken.\n", refused_texts[i]);
      wrong_count++;
    }
  }
  size_t failure_count = unit_test_report("str_parse_positive_size()", "0, a zero in front, a sign, another character, and nothing", wrong_count == 0);
  size_t one = UNTOUCHED_SIZE;
  size_t largest = UNTOUCHED_SIZE;
  size_t ten = UNTOUCHED_SIZE;
  enum str_status one_status = str_parse_positive_size("1", 1, &one);
  enum str_status ten_status = str_parse_positive_size("10-", 2, &ten);
  char largest_text[NUMBER_TEXT_SIZE];
  size_t largest_length = write_largest_size(largest_text);
  enum str_status largest_status = str_parse_positive_size(largest_text, largest_length, &largest);
  failure_count += unit_test_report("str_parse_positive_size()", "the smallest one", one_status == STR_OK && one == 1);
  failure_count += unit_test_report("str_parse_positive_size()", "a zero behind another digit, and nothing behind the length", ten_status == STR_OK && ten == 10);
  failure_count += unit_test_report("str_parse_positive_size()", "the largest one", largest_status == STR_OK && largest == SIZE_MAX);
  return failure_count + check_refused_positive_sizes();
}

/**
 * Check that a text is a number.
 *
 * @param const struct double_case *expected
 *   The text and the number.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_double(const struct double_case *expected) {
  double value = UNTOUCHED_DOUBLE;
  enum str_status status = str_parse_double(expected->text, &value);
  bool is_same = unit_test_is_same_number(value, expected->value);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "\"%s\" is %.17g (%d, %.17g)", expected->text, expected->value, (int)status, value);
  return unit_test_report("str_parse_double()", name, status == STR_OK && is_same);
}

/**
 * Read the first characters of a text from a block that ends with the last of them, so that the
 * memory checks which run the tests see a read behind them.
 *
 * @param const char *text
 *   The text.
 * @param size_t length
 *   How many of its characters to read.
 * @param double *value_out
 *   Receives the number.
 *
 * @return enum str_status
 *   What str_parse_double_characters() said. STR_NO_MEMORY also without a block for the test.
 */
static enum str_status read_from_block(const char *text, size_t length, double *value_out) {
  // One byte in front of them, because no block has 0 bytes.
  char *block = allocator_allocate(length + 1, sizeof(*block));
  if (block == NULL) {
    return STR_NO_MEMORY;
  }
  memcpy(&block[1], text, length);
  enum str_status status = str_parse_double_characters(&block[1], length, value_out);
  allocator_free(block);
  return status;
}

/**
 * Check that the characters of a number, without a closing zero byte, are the same number.
 *
 * @param const struct double_case *expected
 *   The text and the number.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_double_characters(const struct double_case *expected) {
  double value = UNTOUCHED_DOUBLE;
  size_t length = strlen(expected->text);
  enum str_status status = read_from_block(expected->text, length, &value);
  bool is_same = unit_test_is_same_number(value, expected->value);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "the %zu characters of \"%s\" are %.17g (%d, %.17g)", length, expected->text, expected->value, (int)status, value);
  return unit_test_report("str_parse_double_characters()", name, status == STR_OK && is_same);
}

/**
 * Check texts that are one number.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_doubles(void) {
  static const struct double_case cases[] = {
    {"0", 0.0}, {"-0", -0.0}, {"7", 7.0}, {"+7", 7.0}, {"-7", -7.0}, {"0012", 12.0},
    {"1.5", 1.5}, {"-1.5", -1.5}, {"1.", 1.0}, {".5", 0.5}, {"-.5", -0.5}, {"0.1", 0.1},
    {"1e3", 1000.0}, {"1E3", 1000.0}, {"1e+3", 1000.0}, {"1e-3", 0.001}, {"1e0003", 1000.0},
    {"1.5e2", 150.0}, {"1.e2", 100.0}, {".5e1", 5.0},
    {"1.7976931348623157e308", DBL_MAX}, {"2.2250738585072014e-308", DBL_MIN}, {"5e-324", DBL_TRUE_MIN},
    // Too small for a double, and a 0 with a large exponent.
    {"1e-999", 0.0}, {"-1e-999", -0.0}, {"0e999", 0.0},
    // Just above the middle of two doubles. A long double in between would be the middle itself,
    // and then become 1.
    {"1.00000000000000011102230246251565404236316680908203126", 1.0 + DBL_EPSILON},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_double(&cases[i]);
    failure_count += check_double_characters(&cases[i]);
  }
  return failure_count;
}

/**
 * Check that a text is refused for a reason, and that the caller's variable stays as it
 * was.
 *
 * @param const char *text
 *   The text.
 * @param enum str_status reason
 *   The reason.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_double(const char *text, enum str_status reason) {
  double value = UNTOUCHED_DOUBLE;
  enum str_status status = str_parse_double(text, &value);
  bool is_untouched = unit_test_is_same_number(value, UNTOUCHED_DOUBLE);
  const char *reason_name = (reason == STR_TOO_LARGE) ? "too large" : "no number";
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "\"%s\" is %s (%d, %.17g)", text, reason_name, (int)status, value);
  return unit_test_report("str_parse_double()", name, status == reason && is_untouched);
}

/**
 * Check that the characters of a text, without a closing zero byte, are refused, and that nothing
 * is written.
 *
 * @param const char *text
 *   The text.
 * @param enum str_status reason
 *   Why they are refused.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_characters(const char *text, enum str_status reason) {
  double value = UNTOUCHED_DOUBLE;
  size_t length = strlen(text);
  enum str_status status = read_from_block(text, length, &value);
  bool is_untouched = unit_test_is_same_number(value, UNTOUCHED_DOUBLE);
  const char *reason_name = (reason == STR_TOO_LARGE) ? "too large" : "no number";
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "the %zu characters of \"%s\" are %s (%d, %.17g)", length, text, reason_name, (int)status, value);
  return unit_test_report("str_parse_double_characters()", name, status == reason && is_untouched);
}

/**
 * Check texts that are no number.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_wrong_doubles(void) {
  static const char *const texts[] = {
    "", " ", ".", "-", "+", "-.", "e5", ".e5", "--1", "+-1",
    // Something around the number.
    " 1", "\t1", "\n1", "1 ", "1\n", "1a", "1-", "(1)", "$1",
    // Two points, a comma, and a cut exponent.
    "1..2", "1.2.3", "1,5", "1,000.5", "1e", "1e+", "1e-", "1e5.", "1e5.5", "1e5e5", "1e 5", "1f",
    // What strtod() reads too: hexadecimal numbers and names.
    "0x10", "0x1p3", "0x", "inf", "-inf", "INF", "infinity", "nan", "-nan", "NAN(1)",
    // Too large for a double, but for the last character.
    "1e999x", "1.8e308 ",
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    failure_count += check_refused_double(texts[i], STR_WRONG_FORM);
    failure_count += check_refused_characters(texts[i], STR_WRONG_FORM);
  }
  return failure_count;
}

/**
 * Check numbers that are too large for a double.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_large_doubles(void) {
  static const char *const texts[] = {"1e999", "-1e999", "1.8e308", "+.1E400"};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    failure_count += check_refused_double(texts[i], STR_TOO_LARGE);
    failure_count += check_refused_characters(texts[i], STR_TOO_LARGE);
  }
  return failure_count;
}

/**
 * Check texts that are one long double. The other tests of str_parse_long_double() run in several
 * languages, in number_language_unit_tests.c.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_long_doubles(void) {
  static const struct long_double_case cases[] = {
    {"0.0000000000000", 0.0L},
    {"-123.4561295663786", -123.4561295663786L},
    {"789.0123456788999", 789.0123456788999L},
    {"118.0472176809648", 118.0472176809648L},
    {"-118.0472176809648", -118.0472176809648L},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    long double value = -1.0L;
    enum str_status status = str_parse_long_double(cases[i].text, &value);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "%s is read (%d)", cases[i].text, (int)status);
    failure_count += unit_test_report("str_parse_long_double()", name, status == STR_OK && value == cases[i].value);
  }
  return failure_count;
}

/**
 * Check what str_parse_double() does when something is missing.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_missing_double_arguments(void) {
  double value = UNTOUCHED_DOUBLE;
  enum str_status status = str_parse_double(NULL, &value);
  bool is_untouched = unit_test_is_same_number(value, UNTOUCHED_DOUBLE);
  size_t failure_count = unit_test_report("str_parse_double()", "no text is refused", status == STR_BAD_ARGUMENT && is_untouched);
  status = str_parse_double("x", NULL);
  failure_count += unit_test_report("str_parse_double()", "no place for the value is refused", status == STR_BAD_ARGUMENT);
  return failure_count;
}

/**
 * The states of the second check: what of a number was read so far.
 */
enum number_state {
  STATE_START,
  STATE_SIGN,
  STATE_DIGITS,
  STATE_POINT_FIRST,
  STATE_DECIMALS,
  STATE_EXPONENT,
  STATE_EXPONENT_SIGN,
  STATE_EXPONENT_DIGITS,
  STATE_REFUSED,
  STATE_COUNT,
};

/**
 * The kinds of characters that the second check tells apart.
 */
enum character_kind {
  KIND_DIGIT,
  KIND_SIGN,
  KIND_POINT,
  KIND_EXPONENT,
  KIND_OTHER,
  KIND_COUNT,
};

/**
 * Name the kind of a character.
 *
 * @param char character
 *   The character.
 *
 * @return enum character_kind
 *   Its kind.
 */
static enum character_kind kind_of(char character) {
  if (character >= '0' && character <= '9') {
    return KIND_DIGIT;
  }
  if (character == '+' || character == '-') {
    return KIND_SIGN;
  }
  if (character == '.') {
    return KIND_POINT;
  }
  if (character == 'e' || character == 'E') {
    return KIND_EXPONENT;
  }
  return KIND_OTHER;
}

/**
 * Check the form of a number a second time, in another way than the library:
 * with a table that says for each state where each kind of character leads.
 *
 * @param const char *text
 *   The text to check.
 *
 * @return bool
 *   True when the whole text is one number; otherwise false.
 */
static bool is_number_by_table(const char *text) {
  // The columns: a digit, a sign, a point, an exponent, any other character.
  static const enum number_state next_states[STATE_COUNT][KIND_COUNT] = {
    [STATE_START] = {STATE_DIGITS, STATE_SIGN, STATE_POINT_FIRST, STATE_REFUSED, STATE_REFUSED},
    [STATE_SIGN] = {STATE_DIGITS, STATE_REFUSED, STATE_POINT_FIRST, STATE_REFUSED, STATE_REFUSED},
    [STATE_DIGITS] = {STATE_DIGITS, STATE_REFUSED, STATE_DECIMALS, STATE_EXPONENT, STATE_REFUSED},
    [STATE_POINT_FIRST] = {STATE_DECIMALS, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED},
    [STATE_DECIMALS] = {STATE_DECIMALS, STATE_REFUSED, STATE_REFUSED, STATE_EXPONENT, STATE_REFUSED},
    [STATE_EXPONENT] = {STATE_EXPONENT_DIGITS, STATE_EXPONENT_SIGN, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED},
    [STATE_EXPONENT_SIGN] = {STATE_EXPONENT_DIGITS, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED},
    [STATE_EXPONENT_DIGITS] = {STATE_EXPONENT_DIGITS, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED},
    [STATE_REFUSED] = {STATE_REFUSED, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED},
  };
  enum number_state state = STATE_START;
  for (size_t i = 0; text[i] != '\0'; i++) {
    enum character_kind kind = kind_of(text[i]);
    state = next_states[state][kind];
  }
  return state == STATE_DIGITS || state == STATE_DECIMALS || state == STATE_EXPONENT_DIGITS;
}

/**
 * Draw a random text of the characters that numbers are made of.
 *
 * @param struct prng *prng
 *   The generator.
 * @param char text[RANDOM_TEXT_MAX_LENGTH + 1]
 *   Receives the text.
 */
static void draw_text(struct prng *prng, char text[RANDOM_TEXT_MAX_LENGTH + 1]) {
  static const char alphabet[] = "0123456789.-+eEx ";
  size_t length = (size_t)prng_next_below(prng, RANDOM_TEXT_MAX_LENGTH + 1);
  for (size_t i = 0; i < length; i++) {
    uint64_t place = prng_next_below(prng, sizeof(alphabet) - 1);
    text[i] = alphabet[place];
  }
  text[length] = '\0';
}

/**
 * Find what str_parse_double() has to say about a text, with the table and strtod().
 *
 * @param const char *text
 *   The text.
 *
 * @return enum str_status
 *   What the text is.
 */
static enum str_status find_status(const char *text) {
  if (!is_number_by_table(text)) {
    return STR_WRONG_FORM;
  }
  double number = strtod(text, NULL);
  return isfinite(number) ? STR_OK : STR_TOO_LARGE;
}

/**
 * Tell whether str_parse_double() does the right thing with a text: it says what the text
 * is, and gives the value of strtod() for a number.
 *
 * @param const char *text
 *   The text.
 *
 * @return bool
 *   True when it does.
 */
static bool is_double_right(const char *text) {
  enum str_status expected_status = find_status(text);
  double expected_value = (expected_status == STR_OK) ? strtod(text, NULL) : UNTOUCHED_DOUBLE;
  double value = UNTOUCHED_DOUBLE;
  enum str_status status = str_parse_double(text, &value);
  return status == expected_status && unit_test_is_same_number(value, expected_value);
}

/**
 * Check random texts with a generator.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_texts_of(struct prng *prng) {
  int number_count = 0;
  int wrong_count = 0;
  for (int i = 0; i < RANDOM_TEXT_COUNT; i++) {
    char text[RANDOM_TEXT_MAX_LENGTH + 1];
    draw_text(prng, text);
    number_count += is_number_by_table(text);
    if (!is_double_right(text)) {
      printf("  The random text \"%s\" gives another result than the second check.\n", text);
      wrong_count++;
    }
  }
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%d random texts give what the second check says (%d don't)", RANDOM_TEXT_COUNT, wrong_count);
  size_t failure_count = unit_test_report("str_parse_double()", name, wrong_count == 0);

  // Without texts of both kinds, the line above says nothing.
  (void)snprintf(name, sizeof(name), "some of them are numbers, and some aren't (%d are)", number_count);
  failure_count += unit_test_report("str_parse_double()", name, number_count > 0 && number_count < RANDOM_TEXT_COUNT);
  return failure_count;
}

/**
 * Check random texts of the characters that numbers are made of.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_random_doubles(void) {
  struct prng prng = prng_start(RANDOM_SEED);
  size_t failure_count = check_texts_of(&prng);
  return failure_count;
}

/**
 * Check that a text which is no number is refused before anything asks for memory: a program
 * tries again when the memory is missing, and such a text stays wrong.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_wrong_texts_without_memory(void) {
  static const char *const texts[] = {"", ".", "1e", "1.5e+", "x.5", "1.5x"};
  struct allocator_counter *counter = allocator_counter_of_program();
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    double value = UNTOUCHED_DOUBLE;
    long double long_value = UNTOUCHED_DOUBLE;
    allocator_counter_fail_from(counter, 1);
    enum str_status status = str_parse_double(texts[i], &value);
    enum str_status long_status = str_parse_long_double(texts[i], &long_value);
    allocator_counter_fail_none(counter);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "\"%s\" is no number without memory either (%d, %d)", texts[i], (int)status, (int)long_status);
    failure_count += unit_test_report("str_parse_double(), str_parse_long_double()", name, status == STR_WRONG_FORM && long_status == STR_WRONG_FORM);
  }
  return failure_count;
}

/**
 * Check the same for a number of 200 characters with something behind it. Such a number needs
 * memory when it is read, so the refusal has to come before.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_long_wrong_texts_without_memory(void) {
  static const char *const ends[] = {"e", "e+", "x", ".", "e5.", "-", " "};
  struct allocator_counter *counter = allocator_counter_of_program();
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(ends) / sizeof(ends[0]); i++) {
    char text[LONG_NUMBER_SIZE];
    memset(text, '0', LONG_WRONG_LENGTH);
    memcpy(text, "1.5", 3);
    size_t end_size = strlen(ends[i]) + 1;
    memcpy(&text[LONG_WRONG_LENGTH], ends[i], end_size);
    double value = UNTOUCHED_DOUBLE;
    long double long_value = UNTOUCHED_DOUBLE;
    allocator_counter_fail_from(counter, 1);
    enum str_status status = str_parse_double(text, &value);
    enum str_status long_status = str_parse_long_double(text, &long_value);
    enum str_status part_status = str_parse_double_characters(text, LONG_WRONG_LENGTH + end_size - 1, &value);
    allocator_counter_fail_none(counter);
    bool is_refused = status == STR_WRONG_FORM && long_status == STR_WRONG_FORM && part_status == STR_WRONG_FORM;
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "200 characters of a number with \"%s\" behind them are no number without memory either (%d, %d, %d)", ends[i], (int)status, (int)long_status, (int)part_status);
    failure_count += unit_test_report("str_parse_double(), str_parse_long_double(), str_parse_double_characters()", name, is_refused);
  }
  return failure_count;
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
  for (int value = 0; value < 16; value++) {
    if (small_digits[value] == character || capital_digits[value] == character) {
      return value;
    }
  }
  return -1;
}

/**
 * Read all 256 characters as a hexadecimal number of one digit.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_hexadecimal_digits(void) {
  int wrong_count = 0;
  int digit_count = 0;
  for (int i = 0; i < CHAR_VALUE_COUNT; i++) {
    char character = (char)i;
    int digit = find_digit_value(character);
    enum str_status expected_status = (digit >= 0) ? STR_OK : STR_WRONG_FORM;
    size_t expected = (digit >= 0) ? (size_t)digit : UNTOUCHED_SIZE;
    size_t value = UNTOUCHED_SIZE;
    enum str_status status = str_parse_hexadecimal_size(&character, 1, &value);
    digit_count += (digit >= 0) ? 1 : 0;
    if (status != expected_status || value != expected) {
      printf("  The character %d gave the status %d and the value %zu.\n", i, (int)status, value);
      wrong_count++;
    }
  }
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "each of the %d characters has its value, and %d are digits", CHAR_VALUE_COUNT, digit_count);
  return unit_test_report("str_parse_hexadecimal_size()", name, wrong_count == 0 && digit_count == HEXADECIMAL_DIGIT_COUNT);
}

/**
 * Some characters that are read as a hexadecimal number, and what comes of it.
 */
struct hexadecimal_case {

  /**
   * The name of the check.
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
   * How many of them are read.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * What it should answer.
   *
   * @var enum str_status status.
   */
  enum str_status status;

  /**
   * The number that it should give.
   *
   * @var size_t value.
   */
  size_t value;
};

/**
 * Check whole hexadecimal numbers, and what is refused.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_hexadecimal_sizes(void) {
  static const struct hexadecimal_case cases[] = {
    {"four digits, as in \\u00e9", "00e9", 4, STR_OK, 233},
    {"capitals and small letters", "aBcDeF", 6, STR_OK, 11259375},
    {"a digit behind the length isn't read", "1f", 1, STR_OK, 1},
    {"the largest number", "ffffffffffffffff", 16, STR_OK, SIZE_MAX},
    {"zeros in front of the largest number", "0ffffffffffffffff", 17, STR_OK, SIZE_MAX},
    {"one digit too many", "10000000000000000", 17, STR_TOO_LARGE, UNTOUCHED_SIZE},
    {"a wrong character behind too many digits", "10000000000000000g", 18, STR_WRONG_FORM, UNTOUCHED_SIZE},
    {"a wrong character in front of right ones", "g1", 2, STR_WRONG_FORM, UNTOUCHED_SIZE},
    {"a 0x in front", "0x1f", 4, STR_WRONG_FORM, UNTOUCHED_SIZE},
    {"a sign", "-1", 2, STR_WRONG_FORM, UNTOUCHED_SIZE},
    {"a length of 0", "1", 0, STR_WRONG_FORM, UNTOUCHED_SIZE},
    {"no text", NULL, 1, STR_BAD_ARGUMENT, UNTOUCHED_SIZE},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    size_t value = UNTOUCHED_SIZE;
    enum str_status status = str_parse_hexadecimal_size(cases[i].text, cases[i].length, &value);
    failure_count += unit_test_report("str_parse_hexadecimal_size()", cases[i].name, status == cases[i].status && value == cases[i].value);
  }
  enum str_status status = str_parse_hexadecimal_size("1", 1, NULL);
  return failure_count + unit_test_report("str_parse_hexadecimal_size()", "no place for the value", status == STR_BAD_ARGUMENT);
}

/**
 * Check for all 256 characters whether they are one of the ten digits.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_digits(void) {
  int wrong_count = 0;
  for (int i = 0; i < CHAR_VALUE_COUNT; i++) {
    char character = (char)i;
    int value = find_digit_value(character);
    bool is_expected = value >= 0 && value < 10;
    bool is_digit = str_is_digit(character);
    if (is_digit != is_expected) {
      printf("  The character %d gave %d.\n", i, is_digit);
      wrong_count++;
    }
  }
  return unit_test_report("str_is_digit()", "it knows the ten digits among all characters", wrong_count == 0);
}

/**
 * Count the digits at the beginning of some texts.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_digit_counts(void) {
  static const struct digits_case cases[] = {
    {"all ten digits, and nothing behind them", "0123456789", 10},
    {"it stops at a point", "12.34", 2},
    {"it stops at the character before 0", "0/1", 1},
    {"it stops at the character behind 9", "99:1", 2},
    {"a space comes first", " 12", 0},
    {"a sign comes first", "-1", 0},
    {"it stops at a letter with an accent", "7\xC3\xA9", 1},
    {"an empty text", "", 0},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    size_t digit_count = str_digits_length(cases[i].text);
    failure_count += unit_test_report("str_digits_length()", cases[i].name, digit_count == cases[i].digit_count);
  }
  size_t missing_count = str_digits_length(NULL);
  return failure_count + unit_test_report("str_digits_length()", "a missing text", missing_count == 0);
}

/**
 * Read numbers whose length is larger than their block, with a wrong character at its end. The
 * memory checks that run the tests see a read behind it.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_end_at_wrong_character(void) {
  char *block = allocator_allocate(2, sizeof(*block));
  if (block == NULL) {
    return unit_test_report("str_parse_size()", "there is memory for a block of two bytes", false);
  }
  block[0] = '1';
  block[1] = '"';
  size_t value = UNTOUCHED_SIZE;
  enum str_status status = str_parse_size(block, 4, &value);
  size_t failure_count = unit_test_report("str_parse_size()", "nothing behind a wrong character is read", status == STR_WRONG_FORM && value == UNTOUCHED_SIZE);
  status = str_parse_hexadecimal_size(block, 4, &value);
  failure_count += unit_test_report("str_parse_hexadecimal_size()", "nothing behind a wrong character is read", status == STR_WRONG_FORM && value == UNTOUCHED_SIZE);
  allocator_free(block);
  return failure_count;
}

/**
 * Check the parts of one text: a number between other characters, and lengths that end in front of
 * its end or behind it. Each part is read from a block of its own, and inside the text.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_double_in_middle(void) {
  static const char text[] = "x=2.25e12,-73";
  static const struct part_case cases[] = {
    {"the number between other characters is read", 2, 7, STR_OK, 2.25e12},
    {"the digits of the exponent end with the length", 2, 6, STR_OK, 22.5},
    {"its first characters are a number of their own", 2, 4, STR_OK, 2.25},
    {"the digits behind the point end with the length", 2, 3, STR_OK, 2.2},
    {"a number may end with its point", 2, 2, STR_OK, 2.0},
    {"a number may begin with its point", 3, 3, STR_OK, 0.25},
    {"the digits behind a sign end with the length", 10, 2, STR_OK, -7.0},
    {"the last character of a text is read", 12, 1, STR_OK, 3.0},
    {"an exponent without digits is refused", 2, 5, STR_WRONG_FORM, UNTOUCHED_DOUBLE},
    {"a character behind the number is refused", 2, 8, STR_WRONG_FORM, UNTOUCHED_DOUBLE},
    {"a character in front of the number is refused", 1, 8, STR_WRONG_FORM, UNTOUCHED_DOUBLE},
    {"a point alone is refused", 3, 1, STR_WRONG_FORM, UNTOUCHED_DOUBLE},
    {"a sign alone is refused", 10, 1, STR_WRONG_FORM, UNTOUCHED_DOUBLE},
    {"no character is refused", 2, 0, STR_WRONG_FORM, UNTOUCHED_DOUBLE},
    {"the closing zero byte among the characters is refused", 12, 2, STR_WRONG_FORM, UNTOUCHED_DOUBLE},
  };
  size_t failure_count = 0;
  int wrong_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    double value = UNTOUCHED_DOUBLE;
    enum str_status status = read_from_block(&text[cases[i].start], cases[i].length, &value);
    bool is_same = unit_test_is_same_number(value, cases[i].value);
    failure_count += unit_test_report("str_parse_double_characters()", cases[i].name, status == cases[i].status && is_same);

    // In the text itself, the characters behind the part could be taken for a part of it.
    value = UNTOUCHED_DOUBLE;
    status = str_parse_double_characters(&text[cases[i].start], cases[i].length, &value);
    is_same = unit_test_is_same_number(value, cases[i].value);
    wrong_count += (status == cases[i].status && is_same) ? 0 : 1;
  }
  return failure_count + unit_test_report("str_parse_double_characters()", "each part is read in the same way inside its text", wrong_count == 0);
}

/**
 * Check calls without a text or without a place, a zero byte between two digits, and that nothing
 * behind the first character which fits no number is read.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_double_characters_limits(void) {
  double value = UNTOUCHED_DOUBLE;
  enum str_status text_status = str_parse_double_characters(NULL, 1, &value);
  enum str_status empty_status = str_parse_double_characters(NULL, 0, &value);
  enum str_status place_status = str_parse_double_characters("1", 1, NULL);
  bool is_refused = text_status == STR_BAD_ARGUMENT && empty_status == STR_BAD_ARGUMENT && place_status == STR_BAD_ARGUMENT;
  bool is_untouched = unit_test_is_same_number(value, UNTOUCHED_DOUBLE);
  size_t failure_count = unit_test_report("str_parse_double_characters()", "no text and no place are a bad argument, and nothing is written", is_refused && is_untouched);
  static const char with_zero_byte[] = {'1', '\0', '5'};
  enum str_status status = read_from_block(with_zero_byte, sizeof(with_zero_byte), &value);
  is_untouched = unit_test_is_same_number(value, UNTOUCHED_DOUBLE);
  failure_count += unit_test_report("str_parse_double_characters()", "a zero byte between two digits is refused", status == STR_WRONG_FORM && is_untouched);

  // The block ends behind the x, so the memory checks see a read behind it.
  static const char *const starts[] = {"x", "1x", "-x", "1.x", "1.5ex", "1e-x", "1e5x"};
  int wrong_count = 0;
  for (size_t i = 0; i < sizeof(starts) / sizeof(starts[0]); i++) {
    size_t length = strlen(starts[i]);
    char *block = allocator_allocate(length, sizeof(*block));
    if (block != NULL) {
      memcpy(block, starts[i], length);
      status = str_parse_double_characters(block, SIZE_MAX, &value);
    }
    wrong_count += (block != NULL && status == STR_WRONG_FORM) ? 0 : 1;
    allocator_free(block);
  }
  return failure_count + unit_test_report("str_parse_double_characters()", "nothing behind the first character that fits no number is read", wrong_count == 0);
}

/**
 * Check numbers around the length up to which no memory is needed, and a much longer one.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_long_double_characters(void) {
  static const size_t lengths[] = {126, 127, 128, 129, 5000};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(lengths) / sizeof(lengths[0]); i++) {
    // 12.5 with zeros behind it, and with a digit that is no part of the number.
    char text[LONG_NUMBER_SIZE];
    memset(text, '0', sizeof(text));
    memcpy(text, "12.5", 4);
    text[lengths[i]] = '9';
    double value = UNTOUCHED_DOUBLE;
    enum str_status status = read_from_block(text, lengths[i], &value);
    bool is_same = unit_test_is_same_number(value, 12.5);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "a number with %zu characters is read (%d, %.17g)", lengths[i], (int)status, value);
    failure_count += unit_test_report("str_parse_double_characters()", name, status == STR_OK && is_same);
  }
  return failure_count;
}

/** {@inheritdoc} */
size_t run_number_read_unit_tests(void) {
  size_t failure_count = check_sizes();
  failure_count += check_missing_size_arguments();
  failure_count += check_size_limits();
  failure_count += check_wrong_characters();
  failure_count += check_size_without_closing_nul();
  failure_count += check_plain_sizes();
  failure_count += check_positive_sizes();
  failure_count += check_doubles();
  failure_count += check_wrong_doubles();
  failure_count += check_large_doubles();
  failure_count += check_double_in_middle();
  failure_count += check_double_characters_limits();
  failure_count += check_long_double_characters();
  failure_count += check_long_doubles();
  failure_count += check_missing_double_arguments();
  failure_count += check_random_doubles();
  failure_count += check_wrong_texts_without_memory();
  failure_count += check_long_wrong_texts_without_memory();
  failure_count += check_hexadecimal_digits();
  failure_count += check_hexadecimal_sizes();
  failure_count += check_end_at_wrong_character();
  failure_count += check_digits();
  failure_count += check_digit_counts();
  return failure_count;
}
