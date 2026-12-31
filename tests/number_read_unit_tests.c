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
 * @return int
 *   The number of failed checks.
 */
static int check_size(const char *text, size_t length, size_t expected_value) {
  size_t value = UNTOUCHED_SIZE;
  enum st_status status = st_parse_size(text, length, &value);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%zu characters are the size %zu (%d, %zu)", length, expected_value, (int)status, value);
  return unit_test_report("st_parse_size()", status == ST_OK && value == expected_value, name);
}

/**
 * Tell whether the first characters of a text are refused for a reason, and the caller's
 * variable stays as it was.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param size_t length
 *   How many of its characters are read.
 * @param enum st_status reason
 *   The reason.
 *
 * @return bool
 *   True when both are true.
 */
static bool is_size_refused(const char *text, size_t length, enum st_status reason) {
  size_t value = UNTOUCHED_SIZE;
  enum st_status status = st_parse_size(text, length, &value);
  return status == reason && value == UNTOUCHED_SIZE;
}

/**
 * Check texts that are a size, or begin with one.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_sizes(void) {
  static const struct size_case cases[] = {
    {"0", 1, 0},
    {"7", 1, 7},
    {"10", 2, 10},
    {"007", 3, 7},
    {"0000000000000000000000000000000000000042", 40, 42},
    {"123,456", 3, 123},
    {"123", 2, 12},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_size(cases[i].text, cases[i].length, cases[i].value);
  }
  return failure_count;
}

/**
 * Check what st_parse_size() does when something is missing.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_missing_size_arguments(void) {
  bool is_refused = is_size_refused("5", 0, ST_WRONG_FORM);
  int failure_count = unit_test_report("st_parse_size()", is_refused, "no characters are refused");
  is_refused = is_size_refused(NULL, 1, ST_BAD_ARGUMENT);
  failure_count += unit_test_report("st_parse_size()", is_refused, "no text is refused");
  enum st_status status = st_parse_size("5", 1, NULL);
  failure_count += unit_test_report("st_parse_size()", status == ST_BAD_ARGUMENT, "no place for the value is refused");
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
 * @return int
 *   The number of failed checks.
 */
static int check_size_limits(void) {
  char text[NUMBER_TEXT_SIZE];
  size_t length = write_largest_size(text);
  int failure_count = check_size(text, length, SIZE_MAX);
  text[length] = '0';
  bool is_refused = is_size_refused(text, length + 1, ST_TOO_LARGE);
  failure_count += unit_test_report("st_parse_size()", is_refused, "the largest size with one more digit is too large");

  // Every SIZE_MAX of 16, 32 or 64 bits ends in a 5.
  text[length - 1]++;
  is_refused = is_size_refused(text, length, ST_TOO_LARGE);
  failure_count += unit_test_report("st_parse_size()", is_refused, "one more than the largest size is too large");
  memset(text, '9', sizeof(text));
  is_refused = is_size_refused(text, sizeof(text), ST_TOO_LARGE);
  failure_count += unit_test_report("st_parse_size()", is_refused, "a size far beyond the largest one is too large");
  text[sizeof(text) - 1] = 'x';
  is_refused = is_size_refused(text, sizeof(text), ST_WRONG_FORM);
  failure_count += unit_test_report("st_parse_size()", is_refused, "a wrong character behind too many digits is wrong, and not too large");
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
    if (!is_size_refused(text, 5, ST_WRONG_FORM)) {
      printf("  The character %d is taken at place %zu of 5.\n", wrong_character, place);
      taken_count++;
    }
  }

  // Alone, no other digit can make the text wrong.
  if (!is_size_refused(&wrong_character, 1, ST_WRONG_FORM)) {
    printf("  The character %d is taken alone.\n", wrong_character);
    taken_count++;
  }
  return taken_count;
}

/**
 * Check characters that no size has.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_wrong_characters(void) {
  // The last two are the neighbors of the digits.
  static const char wrong_characters[] = {' ', '\t', '+', '-', '.', ',', 'a', 'x', '\0', '\xc3', '/', ':'};
  int taken_count = 0;
  for (size_t i = 0; i < sizeof(wrong_characters); i++) {
    taken_count += count_taken_texts(wrong_characters[i]);
  }
  return unit_test_report("st_parse_size()", taken_count == 0, "each of 12 wrong characters is refused, at each of 5 places and alone");
}

/**
 * Check that st_parse_size() reads no character behind the given length.
 *
 * The digits fill a block of their own, so the memory checks that run the tests see a
 * read behind them.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_size_without_closing_nul(void) {
  char *digits = allocator_allocate(3, sizeof(char));
  if (digits == NULL) {
    return unit_test_report("allocator_allocate()", 0, "there is memory for the digits");
  }
  memcpy(digits, "987", 3);
  int failure_count = check_size(digits, 3, 987);
  allocator_free(digits);
  return failure_count;
}

/**
 * Check the sizes in the one form that a program writes.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_plain_sizes(void) {
  static const char *const refused_texts[] = {"00", "07", "0123", "0x", "+7", "7 ", ""};
  int wrong_count = 0;
  for (size_t i = 0; i < sizeof(refused_texts) / sizeof(refused_texts[0]); i++) {
    size_t value = UNTOUCHED_SIZE;
    size_t length = strlen(refused_texts[i]);
    enum st_status status = st_parse_plain_size(refused_texts[i], length, &value);
    if (status != ST_WRONG_FORM || value != UNTOUCHED_SIZE) {
      printf("  \"%s\" is taken.\n", refused_texts[i]);
      wrong_count++;
    }
  }
  int failure_count = unit_test_report("st_parse_plain_size()", wrong_count == 0, "a zero in front, a sign, a blank, and nothing");
  size_t zero = UNTOUCHED_SIZE;
  size_t hundred = UNTOUCHED_SIZE;
  size_t first_digit = UNTOUCHED_SIZE;
  enum st_status zero_status = st_parse_plain_size("0", 1, &zero);
  enum st_status hundred_status = st_parse_plain_size("100", 3, &hundred);
  enum st_status first_status = st_parse_plain_size("07", 1, &first_digit);
  failure_count += unit_test_report("st_parse_plain_size()", zero_status == ST_OK && zero == 0, "a zero alone");
  failure_count += unit_test_report("st_parse_plain_size()", hundred_status == ST_OK && hundred == 100, "zeros behind another digit");
  failure_count += unit_test_report("st_parse_plain_size()", first_status == ST_OK && first_digit == 0, "a digit behind the length isn't read");
  enum st_status large_status = st_parse_plain_size("99999999999999999999999", 23, &zero);
  failure_count += unit_test_report("st_parse_plain_size()", large_status == ST_TOO_LARGE && zero == 0, "a number that is too large");
  enum st_status text_status = st_parse_plain_size(NULL, 2, &zero);
  enum st_status value_status = st_parse_plain_size("07", 2, NULL);
  bool are_refused = text_status == ST_BAD_ARGUMENT && value_status == ST_BAD_ARGUMENT;
  return failure_count + unit_test_report("st_parse_plain_size()", are_refused, "no text, and no place for the value");
}

/**
 * Check a whole number above 0 that is too large, and missing arguments.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_refused_positive_sizes(void) {
  char text[NUMBER_TEXT_SIZE];
  size_t length = write_largest_size(text);

  // Every SIZE_MAX of 16, 32 or 64 bits ends in a 5.
  text[length - 1]++;
  size_t value = UNTOUCHED_SIZE;
  enum st_status large_status = st_parse_positive_size(text, length, &value);
  enum st_status text_status = st_parse_positive_size(NULL, 2, &value);
  enum st_status place_status = st_parse_positive_size("0", 1, NULL);
  bool is_too_large = large_status == ST_TOO_LARGE && value == UNTOUCHED_SIZE;
  bool are_refused = text_status == ST_BAD_ARGUMENT && place_status == ST_BAD_ARGUMENT;
  int failure_count = unit_test_report("st_parse_positive_size()", is_too_large, "one more than the largest one");

  // The memory checks that run the tests see a look at the place behind the only character.
  static const char only_digit[1] = {'0'};
  enum st_status end_status = st_parse_positive_size(&only_digit[1], 0, &value);
  failure_count += unit_test_report("st_parse_positive_size()", end_status == ST_WRONG_FORM, "no character is left in the array");
  return failure_count + unit_test_report("st_parse_positive_size()", are_refused, "no text, and no place for the value");
}

/**
 * Check the whole numbers above 0.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_positive_sizes(void) {
  static const char *const refused_texts[] = {"0", "00", "07", "+7", "-7", "7 ", "7a", ""};
  int wrong_count = 0;
  for (size_t i = 0; i < sizeof(refused_texts) / sizeof(refused_texts[0]); i++) {
    size_t value = UNTOUCHED_SIZE;
    size_t length = strlen(refused_texts[i]);
    enum st_status status = st_parse_positive_size(refused_texts[i], length, &value);
    if (status != ST_WRONG_FORM || value != UNTOUCHED_SIZE) {
      printf("  \"%s\" is taken.\n", refused_texts[i]);
      wrong_count++;
    }
  }
  int failure_count = unit_test_report("st_parse_positive_size()", wrong_count == 0, "0, a zero in front, a sign, another character, and nothing");
  size_t one = UNTOUCHED_SIZE;
  size_t largest = UNTOUCHED_SIZE;
  size_t ten = UNTOUCHED_SIZE;
  enum st_status one_status = st_parse_positive_size("1", 1, &one);
  enum st_status ten_status = st_parse_positive_size("10-", 2, &ten);
  char largest_text[NUMBER_TEXT_SIZE];
  size_t largest_length = write_largest_size(largest_text);
  enum st_status largest_status = st_parse_positive_size(largest_text, largest_length, &largest);
  failure_count += unit_test_report("st_parse_positive_size()", one_status == ST_OK && one == 1, "the smallest one");
  failure_count += unit_test_report("st_parse_positive_size()", ten_status == ST_OK && ten == 10, "a zero behind another digit, and nothing behind the length");
  failure_count += unit_test_report("st_parse_positive_size()", largest_status == ST_OK && largest == SIZE_MAX, "the largest one");
  return failure_count + check_refused_positive_sizes();
}

/**
 * Check that a text is a number.
 *
 * @param const struct double_case *expected
 *   The text and the number.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_double(const struct double_case *expected) {
  double value = UNTOUCHED_DOUBLE;
  enum st_status status = st_parse_double(expected->text, &value);
  bool is_same = unit_test_is_same_number(value, expected->value);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "\"%s\" is %.17g (%d, %.17g)", expected->text, expected->value, (int)status, value);
  return unit_test_report("st_parse_double()", status == ST_OK && is_same, name);
}

/**
 * Check texts that are one number.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_doubles(void) {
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
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_double(&cases[i]);
  }
  return failure_count;
}

/**
 * Check that a text is refused for a reason, and that the caller's variable stays as it
 * was.
 *
 * @param const char *text
 *   The text.
 * @param enum st_status reason
 *   The reason.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_double(const char *text, enum st_status reason) {
  double value = UNTOUCHED_DOUBLE;
  enum st_status status = st_parse_double(text, &value);
  bool is_untouched = unit_test_is_same_number(value, UNTOUCHED_DOUBLE);
  const char *reason_name = (reason == ST_TOO_LARGE) ? "too large" : "no number";
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "\"%s\" is %s (%d, %.17g)", text, reason_name, (int)status, value);
  return unit_test_report("st_parse_double()", status == reason && is_untouched, name);
}

/**
 * Check texts that are no number.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_wrong_doubles(void) {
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
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    failure_count += check_refused_double(texts[i], ST_WRONG_FORM);
  }
  return failure_count;
}

/**
 * Check numbers that are too large for a double.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_large_doubles(void) {
  static const char *const texts[] = {"1e999", "-1e999", "1.8e308", "+.1E400"};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    failure_count += check_refused_double(texts[i], ST_TOO_LARGE);
  }
  return failure_count;
}

/**
 * Check texts that are one long double. The other tests of st_parse_long_double() run in several
 * languages, in number_language_unit_tests.c.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_long_doubles(void) {
  static const struct long_double_case cases[] = {
    {"0.0000000000000", 0.0L},
    {"-123.4561295663786", -123.4561295663786L},
    {"789.0123456788999", 789.0123456788999L},
    {"118.0472176809648", 118.0472176809648L},
    {"-118.0472176809648", -118.0472176809648L},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    long double value = -1.0L;
    enum st_status status = st_parse_long_double(cases[i].text, &value);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "%s is read (%d)", cases[i].text, (int)status);
    failure_count += unit_test_report("st_parse_long_double()", status == ST_OK && value == cases[i].value, name);
  }
  return failure_count;
}

/**
 * Check what st_parse_double() does when something is missing.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_missing_double_arguments(void) {
  double value = UNTOUCHED_DOUBLE;
  enum st_status status = st_parse_double(NULL, &value);
  bool is_untouched = unit_test_is_same_number(value, UNTOUCHED_DOUBLE);
  int failure_count = unit_test_report("st_parse_double()", status == ST_BAD_ARGUMENT && is_untouched, "no text is refused");
  status = st_parse_double("x", NULL);
  failure_count += unit_test_report("st_parse_double()", status == ST_BAD_ARGUMENT, "no place for the value is refused");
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
 *   True when the whole text is one number, otherwise 0.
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
 * Find what st_parse_double() has to say about a text, with the table and strtod().
 *
 * @param const char *text
 *   The text.
 *
 * @return enum st_status
 *   What the text is.
 */
static enum st_status find_status(const char *text) {
  if (!is_number_by_table(text)) {
    return ST_WRONG_FORM;
  }
  double number = strtod(text, NULL);
  return isfinite(number) ? ST_OK : ST_TOO_LARGE;
}

/**
 * Tell whether st_parse_double() does the right thing with a text: it says what the text
 * is, and gives the value of strtod() for a number.
 *
 * @param const char *text
 *   The text.
 *
 * @return bool
 *   True when it does.
 */
static bool is_double_right(const char *text) {
  enum st_status expected_status = find_status(text);
  double expected_value = (expected_status == ST_OK) ? strtod(text, NULL) : UNTOUCHED_DOUBLE;
  double value = UNTOUCHED_DOUBLE;
  enum st_status status = st_parse_double(text, &value);
  return status == expected_status && unit_test_is_same_number(value, expected_value);
}

/**
 * Check random texts with a generator.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_texts_of(struct prng *prng) {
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
  int failure_count = unit_test_report("st_parse_double()", wrong_count == 0, name);

  // Without texts of both kinds, the line above says nothing.
  (void)snprintf(name, sizeof(name), "some of them are numbers, and some aren't (%d are)", number_count);
  failure_count += unit_test_report("st_parse_double()", number_count > 0 && number_count < RANDOM_TEXT_COUNT, name);
  return failure_count;
}

/**
 * Check random texts of the characters that numbers are made of.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_random_doubles(void) {
  struct prng *prng = prng_create(RANDOM_SEED);
  if (prng == NULL) {
    return unit_test_report("prng_create()", 0, "there is a generator");
  }
  int failure_count = check_texts_of(prng);
  prng_destroy(prng);
  return failure_count;
}

/**
 * Check that a text which is no number is refused before anything asks for memory: a program
 * tries again when the memory is missing, and such a text stays wrong.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_wrong_texts_without_memory(void) {
  static const char *const texts[] = {"", ".", "1e", "1.5e+", "x.5", "1.5x"};
  struct allocator_counter *counter = allocator_counter_of_program();
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    double value = UNTOUCHED_DOUBLE;
    long double long_value = UNTOUCHED_DOUBLE;
    allocator_counter_fail_from(counter, 1);
    enum st_status status = st_parse_double(texts[i], &value);
    enum st_status long_status = st_parse_long_double(texts[i], &long_value);
    allocator_counter_fail_none(counter);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "\"%s\" is no number without memory either (%d, %d)", texts[i], (int)status, (int)long_status);
    failure_count += unit_test_report("st_parse_double(), st_parse_long_double()", status == ST_WRONG_FORM && long_status == ST_WRONG_FORM, name);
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
 * @return int
 *   The number of failed checks.
 */
static int check_hexadecimal_digits(void) {
  int wrong_count = 0;
  int digit_count = 0;
  for (int i = 0; i < CHAR_VALUE_COUNT; i++) {
    char character = (char)i;
    int digit = find_digit_value(character);
    enum st_status expected_status = (digit >= 0) ? ST_OK : ST_WRONG_FORM;
    size_t expected = (digit >= 0) ? (size_t)digit : UNTOUCHED_SIZE;
    size_t value = UNTOUCHED_SIZE;
    enum st_status status = st_parse_hexadecimal_size(&character, 1, &value);
    digit_count += (digit >= 0) ? 1 : 0;
    if (status != expected_status || value != expected) {
      printf("  The character %d gave the status %d and the value %zu.\n", i, (int)status, value);
      wrong_count++;
    }
  }
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "each of the %d characters has its value, and %d are digits", CHAR_VALUE_COUNT, digit_count);
  return unit_test_report("st_parse_hexadecimal_size()", wrong_count == 0 && digit_count == HEXADECIMAL_DIGIT_COUNT, name);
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
   * @var enum st_status status.
   */
  enum st_status status;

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
 * @return int
 *   The number of failed checks.
 */
static int check_hexadecimal_sizes(void) {
  static const struct hexadecimal_case cases[] = {
    {"four digits, as in \\u00e9", "00e9", 4, ST_OK, 233},
    {"capitals and small letters", "aBcDeF", 6, ST_OK, 11259375},
    {"a digit behind the length isn't read", "1f", 1, ST_OK, 1},
    {"the largest number", "ffffffffffffffff", 16, ST_OK, SIZE_MAX},
    {"zeros in front of the largest number", "0ffffffffffffffff", 17, ST_OK, SIZE_MAX},
    {"one digit too many", "10000000000000000", 17, ST_TOO_LARGE, UNTOUCHED_SIZE},
    {"a wrong character behind too many digits", "10000000000000000g", 18, ST_WRONG_FORM, UNTOUCHED_SIZE},
    {"a wrong character in front of right ones", "g1", 2, ST_WRONG_FORM, UNTOUCHED_SIZE},
    {"a 0x in front", "0x1f", 4, ST_WRONG_FORM, UNTOUCHED_SIZE},
    {"a sign", "-1", 2, ST_WRONG_FORM, UNTOUCHED_SIZE},
    {"a length of 0", "1", 0, ST_WRONG_FORM, UNTOUCHED_SIZE},
    {"no text", NULL, 1, ST_BAD_ARGUMENT, UNTOUCHED_SIZE},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    size_t value = UNTOUCHED_SIZE;
    enum st_status status = st_parse_hexadecimal_size(cases[i].text, cases[i].length, &value);
    failure_count += unit_test_report("st_parse_hexadecimal_size()", status == cases[i].status && value == cases[i].value, cases[i].name);
  }
  enum st_status status = st_parse_hexadecimal_size("1", 1, NULL);
  return failure_count + unit_test_report("st_parse_hexadecimal_size()", status == ST_BAD_ARGUMENT, "no place for the value");
}

/**
 * Check for all 256 characters whether they are one of the ten digits.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_digits(void) {
  int wrong_count = 0;
  for (int i = 0; i < CHAR_VALUE_COUNT; i++) {
    char character = (char)i;
    int value = find_digit_value(character);
    bool is_expected = value >= 0 && value < 10;
    bool is_digit = st_is_digit(character);
    if (is_digit != is_expected) {
      printf("  The character %d gave %d.\n", i, is_digit);
      wrong_count++;
    }
  }
  return unit_test_report("st_is_digit()", wrong_count == 0, "it knows the ten digits among all characters");
}

/**
 * Count the digits at the beginning of some texts.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_digit_counts(void) {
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
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    size_t digit_count = st_digits_length(cases[i].text);
    failure_count += unit_test_report("st_digits_length()", digit_count == cases[i].digit_count, cases[i].name);
  }
  size_t missing_count = st_digits_length(NULL);
  return failure_count + unit_test_report("st_digits_length()", missing_count == 0, "a missing text");
}

/**
 * Read numbers whose length is larger than their block, with a wrong character at its end. The
 * memory checks that run the tests see a read behind it.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_end_at_wrong_character(void) {
  char *block = allocator_allocate(2, sizeof(char));
  if (block == NULL) {
    return unit_test_report("st_parse_size()", 0, "there is memory for a block of two bytes");
  }
  block[0] = '1';
  block[1] = '"';
  size_t value = UNTOUCHED_SIZE;
  enum st_status status = st_parse_size(block, 4, &value);
  int failure_count = unit_test_report("st_parse_size()", status == ST_WRONG_FORM && value == UNTOUCHED_SIZE, "nothing behind a wrong character is read");
  status = st_parse_hexadecimal_size(block, 4, &value);
  failure_count += unit_test_report("st_parse_hexadecimal_size()", status == ST_WRONG_FORM && value == UNTOUCHED_SIZE, "nothing behind a wrong character is read");
  allocator_free(block);
  return failure_count;
}

/** {@inheritdoc} */
int run_number_read_unit_tests(void) {
  int failure_count = check_sizes();
  failure_count += check_missing_size_arguments();
  failure_count += check_size_limits();
  failure_count += check_wrong_characters();
  failure_count += check_size_without_closing_nul();
  failure_count += check_plain_sizes();
  failure_count += check_positive_sizes();
  failure_count += check_doubles();
  failure_count += check_wrong_doubles();
  failure_count += check_large_doubles();
  failure_count += check_long_doubles();
  failure_count += check_missing_double_arguments();
  failure_count += check_random_doubles();
  failure_count += check_wrong_texts_without_memory();
  failure_count += check_hexadecimal_digits();
  failure_count += check_hexadecimal_sizes();
  failure_count += check_end_at_wrong_character();
  failure_count += check_digits();
  failure_count += check_digit_counts();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
