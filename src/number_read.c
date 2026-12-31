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
 * @file number_read.c
 * @brief Read numbers from texts, with a point as their decimal sign in every language.
 *   Only programs call it.
 *
 * A decimal number is read in two steps. First its form is looked at, because strtod() takes
 * more than a decimal number. Then strtod() reads it. It expects a closing zero byte, and the
 * decimal sign of the program's language: where that is a comma, it stops at the point. So it
 * reads a copy of characters without a zero byte, and a copy with a comma. A copy of up to 127
 * characters stands in an array, and needs no memory.
 */

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/str_long_double.h"
#include "../include/str_number.h"
#include "../include/str_status_codes.h"

/**
 * Room for the decimal sign of a language as a text: one character, which can
 * have several bytes, and what printf() writes around it for 0.5.
 */
#define DECIMAL_SIGN_SIZE (MB_LEN_MAX + 4)

/**
 * The most characters of a number that is read without new memory. A program writes 24 for a double
 * at most.
 */
#define SHORT_NUMBER_LENGTH 127

/**
 * Room for such a number with its closing zero byte, also with the decimal sign of a language in
 * the place of its point.
 */
#define SHORT_NUMBER_SIZE (SHORT_NUMBER_LENGTH + DECIMAL_SIGN_SIZE)

/**
 * What find_digit_value() assumes about the letters. C promises it only for the digits.
 */
_Static_assert('f' - 'a' == 5 && 'F' - 'A' == 5, "libstr needs the letters a to f to follow each other: it counts from the first one");

/**
 * Count the digits that some characters begin with.
 *
 * @param const char *text
 *   The characters.
 * @param size_t length
 *   How many of them may be read.
 *
 * @return size_t
 *   The number of digits in front of the first other character, at most the length.
 */
static size_t count_digits(const char *text, size_t length) {
  size_t count = 0;
  while (count < length && str_is_digit(text[count])) {
    count++;
  }
  return count;
}

/**
 * Count the characters of a sign.
 *
 * @param const char *text
 *   The characters.
 * @param size_t length
 *   How many of them may be read.
 *
 * @return size_t
 *   1 when they begin with a sign; otherwise 0.
 */
static size_t count_sign(const char *text, size_t length) {
  if (length == 0) {
    return 0;
  }
  return (text[0] == '-' || text[0] == '+') ? 1 : 0;
}

/**
 * Count digits with one point or none. They may stand on one side of the point only.
 *
 * @param const char *text
 *   The characters.
 * @param size_t length
 *   How many of them may be read.
 *
 * @return size_t
 *   The number of characters; 0 when they begin with no such digits.
 */
static size_t count_digits_with_point(const char *text, size_t length) {
  size_t whole_count = count_digits(text, length);
  if (whole_count == length || text[whole_count] != '.') {
    return whole_count;
  }
  size_t decimals_start = whole_count + 1;
  size_t decimal_count = count_digits(&text[decimals_start], length - decimals_start);

  // A point alone is no number.
  if (whole_count == 0 && decimal_count == 0) {
    return 0;
  }
  return decimals_start + decimal_count;
}

/**
 * Count the characters of an exponent: an e in either case, a sign or none, and digits.
 *
 * @param const char *text
 *   The characters.
 * @param size_t length
 *   How many of them may be read.
 *
 * @return size_t
 *   The number of characters; 0 when they begin with no whole exponent.
 */
static size_t count_exponent(const char *text, size_t length) {
  if (length == 0 || (text[0] != 'e' && text[0] != 'E')) {
    return 0;
  }
  size_t sign_count = count_sign(&text[1], length - 1);
  size_t digits_start = 1 + sign_count;
  size_t digit_count = count_digits(&text[digits_start], length - digits_start);
  return (digit_count == 0) ? 0 : digits_start + digit_count;
}

/**
 * Find the length of the decimal number that some characters begin with.
 *
 * The form is the first one that strtod() reads (C11, section 7.22.1.3): a sign or none, digits
 * with one point or none, and an exponent or none.
 *
 * @param const char *text
 *   The characters. Nothing behind the first one that fits no number is read, so a text with its
 *   closing zero byte needs no length.
 * @param size_t length
 *   How many of them may be read; SIZE_MAX for a text with its closing zero byte.
 *
 * @return size_t
 *   The number of characters of the number; 0 when they begin with none.
 */
static size_t find_number_length(const char *text, size_t length) {
  size_t sign_count = count_sign(text, length);
  size_t digit_count = count_digits_with_point(&text[sign_count], length - sign_count);
  if (digit_count == 0) {
    return 0;
  }
  size_t exponent_start = sign_count + digit_count;
  size_t exponent_count = count_exponent(&text[exponent_start], length - exponent_start);
  return exponent_start + exponent_count;
}

/**
 * Give room for the text of a number: the array for a short one, and a new block for a longer one.
 *
 * @param char *short_room
 *   An array of SHORT_NUMBER_SIZE bytes.
 * @param size_t length
 *   The number of characters of the number.
 * @param size_t size
 *   The bytes that its text needs.
 *
 * @return char*
 *   The array or the block, which leave_room() frees. NULL when the memory for a block is missing.
 */
static char* find_room(char *short_room, size_t length, size_t size) {
  if (length <= SHORT_NUMBER_LENGTH) {
    return short_room;
  }
  return allocator_allocate(size, sizeof(char));
}

/**
 * Free the room of a number when it is a block.
 *
 * @param char *room
 *   What find_room() gave.
 * @param const char *short_room
 *   The array that find_room() got.
 */
static void leave_room(char *room, const char *short_room) {
  if (room != short_room) {
    allocator_free(room);
  }
}

/**
 * Find the decimal sign of the program's language: a point, a comma or another.
 *
 * printf() writes it between the two digits of 0.5. localeconv() knows it too,
 * but two threads must not call that at the same time.
 *
 * @param char *sign
 *   Receives the sign with its closing zero byte. It has room for DECIMAL_SIGN_SIZE
 *   bytes.
 */
static void find_decimal_sign(char *sign) {
  char sample[DECIMAL_SIGN_SIZE] = "";

  // snprintf() can't fail here: a text this short needs no memory. A check of its result would do
  // nothing, because gcc counts on that too and leaves the check out.
  (void)snprintf(sample, sizeof(sample), "%.1f", 0.5);
  size_t sign_length = strcspn(&sample[1], "5");
  memcpy(sign, &sample[1], sign_length);
  sign[sign_length] = '\0';
}

/**
 * Copy the text of a number, with the decimal sign of the program's language in place of its point.
 *
 * @param const char *text
 *   The text of the number, which has a point.
 * @param size_t length
 *   The number of its characters.
 * @param char *short_room
 *   An array of SHORT_NUMBER_SIZE bytes, for a short number.
 *
 * @return char*
 *   The copy, which leave_room() frees. NULL when the memory for a long number is missing.
 */
static char* copy_for_language(const char *text, size_t length, char *short_room) {
  char sign[DECIMAL_SIGN_SIZE];
  find_decimal_sign(sign);

  // The part before the point, the sign, and the part behind the point with its zero byte.
  size_t point = strcspn(text, ".");
  size_t sign_length = strlen(sign);
  size_t decimals_size = length - point;
  char *copy = find_room(short_room, length, point + sign_length + decimals_size);
  if (copy == NULL) {
    return NULL;
  }
  memcpy(copy, text, point);
  memcpy(&copy[point], sign, sign_length);
  memcpy(&copy[point + sign_length], &text[point + 1], decimals_size);
  return copy;
}

/**
 * Read a whole text as a double, with the decimal sign of the program's language.
 *
 * A double and a long double have a function of their own each, here and below. A double that is
 * read as a long double first is rounded twice, and can become the neighbor of the right one.
 *
 * @param const char *text
 *   The text.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return enum str_status
 *   What the text is. It is wrong when strtod() stops before its end.
 */
static enum str_status read_double(const char *text, double *value_out) {
  char *end = NULL;
  double value = strtod(text, &end);
  if (*end != '\0') {
    return STR_WRONG_FORM;
  }

  // A number that is too large gives infinity.
  if (!isfinite(value)) {
    return STR_TOO_LARGE;
  }
  *value_out = value;
  return STR_OK;
}

/**
 * Read a decimal number as a double. Its decimal sign is a point in every language.
 *
 * @param const char *text
 *   The text, which has the form of a decimal number.
 * @param size_t length
 *   The number of its characters.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return enum str_status
 *   What came of it.
 */
static enum str_status read_double_with_point(const char *text, size_t length, double *value_out) {
  enum str_status status = read_double(text, value_out);
  if (status != STR_WRONG_FORM) {
    return status;
  }

  // The text is a number, so strtod() can only have stopped at its point: this language has
  // another decimal sign.
  char short_room[SHORT_NUMBER_SIZE];
  char *copy = copy_for_language(text, length, short_room);
  if (copy == NULL) {
    return STR_NO_MEMORY;
  }
  status = read_double(copy, value_out);
  leave_room(copy, short_room);
  return status;
}

/**
 * Read a whole text as a long double, with the decimal sign of the program's language.
 *
 * @param const char *text
 *   The text.
 * @param long double *value_out
 *   Receives the number, on success only.
 *
 * @return enum str_status
 *   What the text is. It is wrong when strtold() stops before its end.
 */
static enum str_status read_long_double(const char *text, long double *value_out) {
  char *end = NULL;
  long double value = strtold(text, &end);
  if (*end != '\0') {
    return STR_WRONG_FORM;
  }

  // A number that is too large gives infinity, which minus itself is no number. isfinite()
  // is wrong for a long double under Valgrind, which calculates it with 64 bits.
  if (value - value != 0.0L) {
    return STR_TOO_LARGE;
  }
  *value_out = value;
  return STR_OK;
}

/**
 * Read a decimal number as a long double. Its decimal sign is a point in every language.
 *
 * @param const char *text
 *   The text, which has the form of a decimal number.
 * @param size_t length
 *   The number of its characters.
 * @param long double *value_out
 *   Receives the number, on success only.
 *
 * @return enum str_status
 *   What came of it.
 */
static enum str_status read_long_double_with_point(const char *text, size_t length, long double *value_out) {
  enum str_status status = read_long_double(text, value_out);
  if (status != STR_WRONG_FORM) {
    return status;
  }

  // The text is a number, so strtold() can only have stopped at its point: this language has
  // another decimal sign.
  char short_room[SHORT_NUMBER_SIZE];
  char *copy = copy_for_language(text, length, short_room);
  if (copy == NULL) {
    return STR_NO_MEMORY;
  }
  status = read_long_double(copy, value_out);
  leave_room(copy, short_room);
  return status;
}

/**
 * What find_digit_value() gives for a character that is no digit: every value of one is smaller.
 */
#define NO_DIGIT 16

/**
 * Find the value of a hexadecimal digit.
 *
 * @param char digit
 *   The digit. A letter can be a capital or not.
 *
 * @return size_t
 *   The value from 0 to 15, or NO_DIGIT when the character is no such digit.
 */
static size_t find_digit_value(char digit) {
  if (str_is_digit(digit)) {
    return (size_t)(digit - '0');
  }
  if (digit >= 'a' && digit <= 'f') {
    return (size_t)(digit - 'a') + 10;
  }
  if (digit >= 'A' && digit <= 'F') {
    return (size_t)(digit - 'A') + 10;
  }
  return NO_DIGIT;
}

/**
 * Append a hexadecimal digit to a whole number, or refuse it.
 *
 * @param size_t *value
 *   The number. It changes on success only.
 * @param char character
 *   The digit.
 *
 * @return enum str_status
 *   STR_OK. STR_WRONG_FORM when the character is no digit, and STR_TOO_LARGE when the number doesn't
 *   fit a size_t with it.
 */
static enum str_status append_hexadecimal_digit(size_t *value, char character) {
  size_t digit = find_digit_value(character);
  if (digit == NO_DIGIT) {
    return STR_WRONG_FORM;
  }
  if (*value > SIZE_MAX / 16) {
    return STR_TOO_LARGE;
  }
  *value = *value * 16 + digit;
  return STR_OK;
}

/**
 * Tell whether the first characters of a text are digits from 0 to 9.
 *
 * @param const char *text
 *   The text. It may have no closing zero byte.
 * @param size_t length
 *   How many of its characters are looked at.
 *
 * @return bool
 *   True when all of them are.
 */
static bool are_digits(const char *text, size_t length) {
  for (size_t i = 0; i < length; i++) {
    if (!str_is_digit(text[i])) {
      return false;
    }
  }
  return true;
}

/** {@inheritdoc} */
enum str_status str_parse_size(const char *text, size_t length, size_t *value_out) {
  if (text == NULL || value_out == NULL) {
    return STR_BAD_ARGUMENT;
  }

  // First of all, because a wrong character can stand behind too many digits.
  if (length == 0 || !are_digits(text, length)) {
    return STR_WRONG_FORM;
  }
  size_t value = 0;
  for (size_t i = 0; i < length; i++) {
    size_t digit = (size_t)(text[i] - '0');
    if (value > (SIZE_MAX - digit) / 10) {
      return STR_TOO_LARGE;
    }
    value = value * 10 + digit;
  }
  *value_out = value;
  return STR_OK;
}

/** {@inheritdoc} */
enum str_status str_parse_hexadecimal_size(const char *text, size_t length, size_t *value_out) {
  if (text == NULL || value_out == NULL) {
    return STR_BAD_ARGUMENT;
  }
  enum str_status status = (length == 0) ? STR_WRONG_FORM : STR_OK;
  size_t value = 0;
  for (size_t i = 0; i < length && status != STR_WRONG_FORM; i++) {
    // It goes on behind too many digits, because a wrong character can still come.
    status = append_hexadecimal_digit(&value, text[i]);
  }
  if (status == STR_OK) {
    *value_out = value;
  }
  return status;
}

/** {@inheritdoc} */
enum str_status str_parse_plain_size(const char *text, size_t length, size_t *value_out) {
  if (text == NULL || value_out == NULL) {
    return STR_BAD_ARGUMENT;
  }
  if (length > 1 && text[0] == '0') {
    return STR_WRONG_FORM;
  }
  return str_parse_size(text, length, value_out);
}

/** {@inheritdoc} */
enum str_status str_parse_positive_size(const char *text, size_t length, size_t *value_out) {
  if (text == NULL || value_out == NULL) {
    return STR_BAD_ARGUMENT;
  }

  // Without a zero in front, only 0 itself begins with one.
  if (length > 0 && text[0] == '0') {
    return STR_WRONG_FORM;
  }
  return str_parse_size(text, length, value_out);
}

/**
 * Read the first characters of a text as a double.
 *
 * @param const char *text
 *   The text.
 * @param size_t length
 *   The number of characters, which have the form of a decimal number.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return enum str_status
 *   What came of it.
 */
static enum str_status read_double_characters(const char *text, size_t length, double *value_out) {
  // strtod() needs a closing zero byte behind them.
  char short_room[SHORT_NUMBER_SIZE];
  char *number = find_room(short_room, length, length + 1);
  if (number == NULL) {
    return STR_NO_MEMORY;
  }
  memcpy(number, text, length);
  number[length] = '\0';
  enum str_status status = read_double_with_point(number, length, value_out);
  leave_room(number, short_room);
  return status;
}

/** {@inheritdoc} */
enum str_status str_parse_double(const char *text, double *value_out) {
  if (text == NULL || value_out == NULL) {
    return STR_BAD_ARGUMENT;
  }

  // strtod() takes more than a decimal number, such as spaces and "inf" (C11, section 7.22.1.3).
  size_t length = find_number_length(text, SIZE_MAX);
  if (length == 0 || text[length] != '\0') {
    return STR_WRONG_FORM;
  }

  // The caller finds errno as it was. strtod() sets it for a number that is too large, which the
  // status says already, and for one that is too small, which is no mistake here.
  int error = errno;
  enum str_status status = read_double_with_point(text, length, value_out);
  errno = error;
  return status;
}

/** {@inheritdoc} */
enum str_status str_parse_double_characters(const char *text, size_t length, double *value_out) {
  if (text == NULL || value_out == NULL) {
    return STR_BAD_ARGUMENT;
  }

  // All of the characters must be the number. A zero byte among them is none.
  size_t number_length = find_number_length(text, length);
  if (number_length == 0 || number_length != length) {
    return STR_WRONG_FORM;
  }

  // As in str_parse_double().
  int error = errno;
  enum str_status status = read_double_characters(text, length, value_out);
  errno = error;
  return status;
}

/** {@inheritdoc} */
enum str_status str_parse_long_double(const char *text, long double *value_out) {
  if (text == NULL || value_out == NULL) {
    return STR_BAD_ARGUMENT;
  }

  // strtold() takes more than a decimal number, such as spaces and "inf" (C11, section 7.22.1.3).
  size_t length = find_number_length(text, SIZE_MAX);
  if (length == 0 || text[length] != '\0') {
    return STR_WRONG_FORM;
  }

  // The caller finds errno as it was. strtold() sets it for a number that is too large, which the
  // status says already, and for one that is too small, which is no mistake here.
  int error = errno;
  enum str_status status = read_long_double_with_point(text, length, value_out);
  errno = error;
  return status;
}
