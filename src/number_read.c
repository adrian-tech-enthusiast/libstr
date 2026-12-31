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
 *   Programs call it, and reader.c for the number that comes next.
 *
 * A decimal number is read in two steps. First its form is looked at, because strtod() takes
 * more than a decimal number. Then strtod() reads it. It expects the decimal sign of the
 * program's language: where that is a comma, it stops at the point, and reads a copy with a
 * comma.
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
 * What find_digit_value() assumes about the letters. C promises it only for the digits.
 */
_Static_assert('f' - 'a' == 5 && 'F' - 'A' == 5, "libstr needs the letters a to f to follow each other: it counts from the first one");

/**
 * Skip the sign of a number.
 *
 * @param const char *text
 *   The text.
 *
 * @return const char*
 *   The place behind the sign, or text itself when it starts with none.
 */
static const char* skip_sign(const char *text) {
  if (*text == '-' || *text == '+') {
    return &text[1];
  }
  return text;
}

/**
 * Skip digits with one point or none. They may stand on one side of the point only.
 *
 * @param const char *text
 *   The text.
 *
 * @return const char*
 *   The place behind them, or text itself when it starts with no such digits.
 */
static const char* skip_digits_with_point(const char *text) {
  const char *end = &text[st_digits_length(text)];
  if (*end != '.') {
    return end;
  }
  const char *decimals = &end[1];
  const char *decimals_end = &decimals[st_digits_length(decimals)];

  // A point alone is no number.
  if (end == text && decimals_end == decimals) {
    return text;
  }
  return decimals_end;
}

/**
 * Skip an exponent: an e in either case, a sign or none, and digits.
 *
 * @param const char *text
 *   The text.
 *
 * @return const char*
 *   The place behind it, or text itself when it starts with no whole exponent.
 */
static const char* skip_exponent(const char *text) {
  if (*text != 'e' && *text != 'E') {
    return text;
  }
  const char *digits = skip_sign(&text[1]);
  size_t digit_count = st_digits_length(digits);
  return (digit_count == 0) ? text : &digits[digit_count];
}

/**
 * Tell whether a whole text has the form of a decimal number.
 *
 * The form is the first one that strtod() reads (C11, section 7.22.1.3): a sign or
 * none, digits with one point or none, and an exponent or none.
 *
 * @param const char *text
 *   The text.
 *
 * @return bool
 *   True when the whole text is one number.
 */
static bool is_decimal_number(const char *text) {
  const char *digits = skip_sign(text);
  const char *exponent = skip_digits_with_point(digits);
  if (exponent == digits) {
    return false;
  }
  const char *end = skip_exponent(exponent);
  return *end == '\0';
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
 * Copy the text of a number, with the decimal sign of the program's language in place
 * of its point.
 *
 * @param const char *text
 *   The text of the number, which has a point.
 *
 * @return char*
 *   The copy, or NULL when there is no memory. The caller frees it.
 */
static char* copy_for_language(const char *text) {
  char sign[DECIMAL_SIGN_SIZE];
  find_decimal_sign(sign);

  // The part before the point, the sign, and the part behind the point with its zero byte.
  size_t point = strcspn(text, ".");
  size_t sign_length = strlen(sign);
  const char *decimals = &text[point + 1];
  size_t decimals_size = strlen(decimals) + 1;
  char *copy = allocator_allocate(point + sign_length + decimals_size, sizeof(char));
  if (copy == NULL) {
    return NULL;
  }
  memcpy(copy, text, point);
  memcpy(&copy[point], sign, sign_length);
  memcpy(&copy[point + sign_length], decimals, decimals_size);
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
 * @return enum st_status
 *   What the text is. It is wrong when strtod() stops before its end.
 */
static enum st_status read_double(const char *text, double *value_out) {
  char *end = NULL;
  double value = strtod(text, &end);
  if (*end != '\0') {
    return ST_WRONG_FORM;
  }

  // A number that is too large gives infinity.
  if (!isfinite(value)) {
    return ST_TOO_LARGE;
  }
  *value_out = value;
  return ST_OK;
}

/**
 * Read a decimal number as a double. Its decimal sign is a point in every language.
 *
 * @param const char *text
 *   The text, which has the form of a decimal number.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return enum st_status
 *   What came of it.
 */
static enum st_status read_double_with_point(const char *text, double *value_out) {
  enum st_status status = read_double(text, value_out);
  if (status != ST_WRONG_FORM) {
    return status;
  }

  // The text is a number, so strtod() can only have stopped at its point: this language
  // has another decimal sign.
  char *copy = copy_for_language(text);
  if (copy == NULL) {
    return ST_NO_MEMORY;
  }
  status = read_double(copy, value_out);
  allocator_free(copy);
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
 * @return enum st_status
 *   What the text is. It is wrong when strtold() stops before its end.
 */
static enum st_status read_long_double(const char *text, long double *value_out) {
  char *end = NULL;
  long double value = strtold(text, &end);
  if (*end != '\0') {
    return ST_WRONG_FORM;
  }

  // A number that is too large gives infinity, which minus itself is no number. isfinite()
  // is wrong for a long double under Valgrind, which calculates it with 64 bits.
  if (value - value != 0.0L) {
    return ST_TOO_LARGE;
  }
  *value_out = value;
  return ST_OK;
}

/**
 * Read a decimal number as a long double. Its decimal sign is a point in every language.
 *
 * @param const char *text
 *   The text, which has the form of a decimal number.
 * @param long double *value_out
 *   Receives the number, on success only.
 *
 * @return enum st_status
 *   What came of it.
 */
static enum st_status read_long_double_with_point(const char *text, long double *value_out) {
  enum st_status status = read_long_double(text, value_out);
  if (status != ST_WRONG_FORM) {
    return status;
  }

  // The text is a number, so strtold() can only have stopped at its point: this language
  // has another decimal sign.
  char *copy = copy_for_language(text);
  if (copy == NULL) {
    return ST_NO_MEMORY;
  }
  status = read_long_double(copy, value_out);
  allocator_free(copy);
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
  if (st_is_digit(digit)) {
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
 * @return enum st_status
 *   ST_OK. ST_WRONG_FORM when the character is no digit, and ST_TOO_LARGE when the number doesn't
 *   fit a size_t with it.
 */
static enum st_status append_hexadecimal_digit(size_t *value, char character) {
  size_t digit = find_digit_value(character);
  if (digit == NO_DIGIT) {
    return ST_WRONG_FORM;
  }
  if (*value > SIZE_MAX / 16) {
    return ST_TOO_LARGE;
  }
  *value = *value * 16 + digit;
  return ST_OK;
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
    if (!st_is_digit(text[i])) {
      return false;
    }
  }
  return true;
}

/** {@inheritdoc} */
enum st_status st_parse_size(const char *text, size_t length, size_t *value_out) {
  if (text == NULL || value_out == NULL) {
    return ST_BAD_ARGUMENT;
  }

  // First of all, because a wrong character can stand behind too many digits.
  if (length == 0 || !are_digits(text, length)) {
    return ST_WRONG_FORM;
  }
  size_t value = 0;
  for (size_t i = 0; i < length; i++) {
    size_t digit = (size_t)(text[i] - '0');
    if (value > (SIZE_MAX - digit) / 10) {
      return ST_TOO_LARGE;
    }
    value = value * 10 + digit;
  }
  *value_out = value;
  return ST_OK;
}

/** {@inheritdoc} */
enum st_status st_parse_hexadecimal_size(const char *text, size_t length, size_t *value_out) {
  if (text == NULL || value_out == NULL) {
    return ST_BAD_ARGUMENT;
  }
  enum st_status status = (length == 0) ? ST_WRONG_FORM : ST_OK;
  size_t value = 0;
  for (size_t i = 0; i < length && status != ST_WRONG_FORM; i++) {
    // It goes on behind too many digits, because a wrong character can still come.
    status = append_hexadecimal_digit(&value, text[i]);
  }
  if (status == ST_OK) {
    *value_out = value;
  }
  return status;
}

/** {@inheritdoc} */
enum st_status st_parse_plain_size(const char *text, size_t length, size_t *value_out) {
  if (text == NULL || value_out == NULL) {
    return ST_BAD_ARGUMENT;
  }
  if (length > 1 && text[0] == '0') {
    return ST_WRONG_FORM;
  }
  return st_parse_size(text, length, value_out);
}

/** {@inheritdoc} */
enum st_status st_parse_positive_size(const char *text, size_t length, size_t *value_out) {
  if (text == NULL || value_out == NULL) {
    return ST_BAD_ARGUMENT;
  }

  // Without a zero in front, only 0 itself begins with one.
  if (length > 0 && text[0] == '0') {
    return ST_WRONG_FORM;
  }
  return st_parse_size(text, length, value_out);
}

/** {@inheritdoc} */
enum st_status st_parse_double(const char *text, double *value_out) {
  if (text == NULL || value_out == NULL) {
    return ST_BAD_ARGUMENT;
  }

  // strtod() takes more than a decimal number, such as spaces and "inf" (C11, section 7.22.1.3).
  if (!is_decimal_number(text)) {
    return ST_WRONG_FORM;
  }

  // The caller finds errno as it was. strtod() sets it for a number that is too large, which the
  // status says already, and for one that is too small, which is no mistake here.
  int error = errno;
  enum st_status status = read_double_with_point(text, value_out);
  errno = error;
  return status;
}

/** {@inheritdoc} */
enum st_status st_parse_long_double(const char *text, long double *value_out) {
  if (text == NULL || value_out == NULL) {
    return ST_BAD_ARGUMENT;
  }

  // strtold() takes more than a decimal number, such as spaces and "inf" (C11, section 7.22.1.3).
  if (!is_decimal_number(text)) {
    return ST_WRONG_FORM;
  }

  // The caller finds errno as it was. strtold() sets it for a number that is too large, which the
  // status says already, and for one that is too small, which is no mistake here.
  int error = errno;
  enum st_status status = read_long_double_with_point(text, value_out);
  errno = error;
  return status;
}
