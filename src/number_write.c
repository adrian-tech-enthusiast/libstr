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
 * @file number_write.c
 * @brief Write numbers as texts, with a point as their decimal sign in every language.
 *   Programs call it, and buffer.c for the number that it appends.
 *
 * printf() writes the digits, with the decimal sign of the program's language. put_point()
 * puts the point there.
 */

#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <num.h>
#include "../include/str_copy.h"
#include "../include/str_long_double.h"
#include "../include/str_number.h"

/**
 * What libstr assumes about the machine. A compiler that has it otherwise stops
 * here with the message.
 */
_Static_assert(CHAR_BIT == 8, "libstr needs bytes of 8 bits: it reads and writes UTF-8, and the sizes of its numbers are counted in them");
_Static_assert(INT_MAX == 2147483647, "libstr needs an int of 32 bits: ITOS_MAX_SIZE has room for 10 digits");
_Static_assert(DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024, "libstr needs the usual double of 64 bits (IEEE 754): ST_DOUBLE_TEXT_SIZE has room for its exponents");
_Static_assert(DBL_DECIMAL_DIG == 17, "libstr needs a double of 17 digits: ST_DOUBLE_TEXT_SIZE has room for them");

/**
 * Room for any int as a string: the sign, up to 10 digits, and the closing zero byte.
 */
#define ITOS_MAX_SIZE 12

/**
 * The number of decimals that st_ldtos() writes.
 */
#define NUMERIC_STRING_PRECISION 13

/**
 * Room for a double as printf() writes it: its text, and the decimal sign of every
 * language.
 */
#define WRITTEN_DOUBLE_SIZE (ST_DOUBLE_TEXT_SIZE + MB_LEN_MAX)

/**
 * Room for a long double as st_ldtos() prints it: the sign, the digits of the largest
 * one, the decimal sign of every language, the decimals, and the closing zero byte.
 */
#define WRITTEN_LONG_DOUBLE_SIZE (1 + LDBL_MAX_10_EXP + 1 + MB_LEN_MAX + NUMERIC_STRING_PRECISION + 1)

/**
 * The largest whole number that st_write_short_double() writes in full: 2^53. A
 * double has every whole number up to here, and only some of the larger ones.
 */
#define LARGEST_FULL_NUMBER 9007199254740992.0

/**
 * The digits of a decimal number.
 */
#define DIGITS "0123456789"

/**
 * Find the decimal sign in a written number when it is another one than a point.
 *
 * @param char *number
 *   The text that printf() wrote for a number, with its closing zero byte.
 *
 * @return char*
 *   The first byte of the sign, or NULL when the number has a point or no sign.
 */
static char* find_other_sign(char *number) {
  char *digits = (number[0] == '-') ? &number[1] : number;

  // The sign follows the first digits. "inf" and "nan" have none.
  char *sign = &digits[strspn(digits, DIGITS)];
  if (sign == digits) {
    return NULL;
  }

  // A whole number ends here, or goes on with its exponent.
  if (*sign == '.' || *sign == '\0' || *sign == 'e') {
    return NULL;
  }
  return sign;
}

/**
 * Put a point where a written number has the decimal sign of the program's
 * language.
 *
 * That sign can have several bytes. The text gets shorter then.
 *
 * @param char *number
 *   The text that printf() wrote for a number, with its closing zero byte.
 */
static void put_point(char *number) {
  char *sign = find_other_sign(number);
  if (sign == NULL) {
    return;
  }
  const char *decimals = &sign[strcspn(sign, DIGITS)];
  size_t decimals_size = strlen(decimals) + 1;
  sign[0] = '.';
  memmove(&sign[1], decimals, decimals_size);
}

/**
 * Print a double with a number of digits, and a point as its decimal sign.
 *
 * @param double value
 *   The number.
 * @param int digit_count
 *   The number of significant digits, from 1 to 17. Zeros at the end of the
 *   decimals are left out.
 * @param char *number
 *   Receives the text with its closing zero byte. It has room for WRITTEN_DOUBLE_SIZE bytes.
 */
static void print_digits(double value, int digit_count, char *number) {
  // printf() writes the sign of a "nan" too, which says nothing.
  if (isnan(value)) {
    memcpy(number, "nan", sizeof("nan"));
    return;
  }

  // The array has room for every double, and a text this short needs no memory. So snprintf()
  // can't fail.
  (void)snprintf(number, WRITTEN_DOUBLE_SIZE, "%.*g", digit_count, value);
  put_point(number);
}

/**
 * Write a double with a number of digits, when the text fits.
 *
 * @param double value
 *   The number.
 * @param int digit_count
 *   The number of significant digits; see print_digits().
 * @param char *text
 *   Receives the text with its closing zero byte, on success only.
 * @param size_t size
 *   The number of bytes at text.
 *
 * @return int
 *   0 on success. 1 when text is NULL, or size is too small.
 */
static int write_digits(double value, int digit_count, char *text, size_t size) {
  if (text == NULL) {
    return 1;
  }
  char number[WRITTEN_DOUBLE_SIZE];
  print_digits(value, digit_count, number);
  size_t number_size = strlen(number) + 1;
  if (number_size > size) {
    return 1;
  }
  memcpy(text, number, number_size);
  return 0;
}

/**
 * Tell whether a number is a whole one that is written in full.
 *
 * @param double value
 *   The number.
 *
 * @return bool
 *   True for a whole number from -2^53 to 2^53.
 */
static bool is_full_number(double value) {
  // Infinity and "not a number" stop here, and the rest fits the whole type.
  if (!num_is_between(value, -LARGEST_FULL_NUMBER, LARGEST_FULL_NUMBER)) {
    return false;
  }
  int64_t whole = (int64_t)value;
  return (double)whole == value;
}

/**
 * Tell whether printf() writes a text with so many digits that reads back as the same
 * double.
 *
 * Both functions have the decimal sign of the program's language here, so the text
 * needs no change before it is read, and no memory.
 *
 * @param double value
 *   The number.
 * @param int digit_count
 *   The number of significant digits.
 *
 * @return bool
 *   True when it does.
 */
static bool is_read_back(double value, int digit_count) {
  char number[WRITTEN_DOUBLE_SIZE];

  // The array has room for every double, and a text this short needs no memory. So snprintf()
  // can't fail.
  (void)snprintf(number, sizeof(number), "%.*g", digit_count, value);
  double value_back = strtod(number, NULL);
  return value_back == value;
}

/**
 * Find the fewest digits with which printf() writes a text that reads back as the
 * same double.
 *
 * printf() gives the nearest text of each length. For a few powers of two, another
 * text of one digit less reads back too. A search for it would cost more than it
 * gives.
 *
 * @param double value
 *   The number.
 *
 * @return int
 *   The number of significant digits, from 1 to 17.
 */
static int count_needed_digits(double value) {
  // strtod() sets errno for the largest and the smallest numbers. Nothing is wrong
  // with them here, so the caller finds its errno as it was.
  int error = errno;
  int digit_count = 1;
  while (digit_count < DBL_DECIMAL_DIG && !is_read_back(value, digit_count)) {
    digit_count++;
  }
  errno = error;
  return digit_count;
}

/** {@inheritdoc} */
char* st_itos(int value) {
  char *text = allocator_allocate(ITOS_MAX_SIZE, sizeof(char));
  if (text == NULL) {
    return NULL;
  }

  // The block has room for every int, and a text this short needs no memory. So snprintf() can't
  // fail. A check of its result would do nothing, because gcc counts on that too and leaves the
  // check out.
  (void)snprintf(text, ITOS_MAX_SIZE, "%d", value);
  return text;
}

/** {@inheritdoc} */
char* st_ldtos(long double value) {
  // printf() writes the sign of a "nan" too, which says nothing.
  if (isnan(value)) {
    return st_copy_string("nan");
  }
  char number[WRITTEN_LONG_DOUBLE_SIZE];
  int length = snprintf(number, sizeof(number), "%.*Lf", NUMERIC_STRING_PRECISION, value);

  // printf() itself needs memory for a long number.
  if (length < 0) {
    return NULL;
  }
  put_point(number);
  return st_copy_string(number);
}

/** {@inheritdoc} */
int st_write_double(double value, char *text, size_t size) {
  // So many digits always read back as the same value (C11, section 5.2.4.2.2).
  return write_digits(value, DBL_DECIMAL_DIG, text, size);
}

/** {@inheritdoc} */
int st_write_short_double(double value, char *text, size_t size) {
  // With all the digits, printf() writes a whole number without an exponent.
  if (is_full_number(value)) {
    return write_digits(value, DBL_DECIMAL_DIG, text, size);
  }
  int digit_count = count_needed_digits(value);
  return write_digits(value, digit_count, text, size);
}
