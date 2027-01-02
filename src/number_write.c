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
#include <num.h>
#include "../include/str_long_double.h"
#include "../include/str_number.h"

/**
 * What libstr assumes about the machine. A compiler that has it otherwise stops
 * here with the message.
 */
_Static_assert(CHAR_BIT == 8, "libstr needs bytes of 8 bits: it reads and writes UTF-8, and the sizes of its numbers are counted in them");
_Static_assert(INT_MAX == 2147483647, "libstr needs an int of 32 bits: STR_INT_TEXT_SIZE has room for 10 digits");
_Static_assert(SIZE_MAX <= UINT64_MAX, "libstr needs a size_t of 64 bits at most: STR_SIZE_TEXT_SIZE has room for 20 digits");
_Static_assert(DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024, "libstr needs the usual double of 64 bits (IEEE 754): STR_DOUBLE_TEXT_SIZE has room for its exponents");
_Static_assert(DBL_DECIMAL_DIG == 17, "libstr needs a double of 17 digits: STR_DOUBLE_TEXT_SIZE has room for them");

/**
 * The number of decimals that str_write_long_double() writes.
 */
#define LONG_DOUBLE_DECIMALS 13

/**
 * Room for a double as printf() writes it: its text, and the decimal sign of every
 * language.
 */
#define WRITTEN_DOUBLE_SIZE (STR_DOUBLE_TEXT_SIZE + MB_LEN_MAX)

/**
 * Room for a long double as printf() writes it, in the same way.
 */
#define WRITTEN_LONG_DOUBLE_SIZE (STR_LONG_DOUBLE_TEXT_SIZE + MB_LEN_MAX)

/**
 * The largest whole number that str_write_short_double() writes in full: 2^53. A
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
 * Write a double with printf(), and with the decimal sign of the program's language.
 *
 * @param double value
 *   The number.
 * @param int digit_count
 *   The number of significant digits, from 1 to 17. Zeros at the end of the decimals are left out.
 * @param char number_out[static WRITTEN_DOUBLE_SIZE]
 *   Receives the text with its closing zero byte.
 */
static void write_digits(double value, int digit_count, char number_out[static WRITTEN_DOUBLE_SIZE]) {
  // The array has room for every double, and a text this short needs no memory. So snprintf()
  // can't fail.
  (void)snprintf(number_out, WRITTEN_DOUBLE_SIZE, "%.*g", digit_count, value);
}

/**
 * Give the caller a number that printf() wrote, with a point as its decimal sign.
 *
 * @param char *number
 *   What write_digits() wrote. It is changed.
 * @param char *text_out
 *   Receives the text with its closing zero byte. It has room for STR_DOUBLE_TEXT_SIZE bytes.
 */
static void copy_number(char *number, char *text_out) {
  put_point(number);
  size_t number_size = strlen(number) + 1;
  memcpy(text_out, number, number_size);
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
 * Write a double with a number of digits, and tell whether the text reads back as the same double.
 *
 * Both functions have the decimal sign of the program's language here, so the text
 * needs no change before it is read, and no memory.
 *
 * @param double value
 *   The number.
 * @param int digit_count
 *   The number of significant digits.
 * @param char number_out[WRITTEN_DOUBLE_SIZE]
 *   Receives the text, in both cases.
 *
 * @return bool
 *   True when it does.
 */
static bool is_written_exactly(double value, int digit_count, char number_out[WRITTEN_DOUBLE_SIZE]) {
  write_digits(value, digit_count, number_out);
  double value_back = strtod(number_out, NULL);
  return value_back == value;
}

/**
 * Write a double with the fewest digits with which printf() writes a text that reads back as the
 * same double.
 *
 * printf() gives the nearest text of each length. For a few powers of two, another
 * text of one digit less reads back too. A search for it would cost more than it
 * gives.
 *
 * @param double value
 *   The number.
 * @param char number_out[static WRITTEN_DOUBLE_SIZE]
 *   Receives the text, with the decimal sign of the program's language.
 */
static void write_fewest_digits(double value, char number_out[static WRITTEN_DOUBLE_SIZE]) {
  // A double keeps each number of up to DBL_DIG digits (C11, section 5.2.4.2.2). So when fewer
  // digits are enough, the nearest text of DBL_DIG digits is the same one with zeros at its end,
  // and printf() leaves them out. Below DBL_MIN a double has fewer bits, and each length is tried.
  int digit_count = (fabs(value) < DBL_MIN) ? 1 : DBL_DIG;

  // strtod() sets errno for the largest and the smallest numbers. Nothing is wrong
  // with them here, so the caller finds its errno as it was.
  int error = errno;
  while (digit_count < DBL_DECIMAL_DIG && !is_written_exactly(value, digit_count, number_out)) {
    digit_count++;
  }
  errno = error;

  // So many digits always read back as the same value (C11, section 5.2.4.2.2).
  if (digit_count == DBL_DECIMAL_DIG) {
    write_digits(value, digit_count, number_out);
  }
}

/**
 * Take the text with all 17 digits for a whole number above 2^53 when it is the shorter one: it
 * needs no exponent, as "90071992547409920" in place of "9.007199254740992e+16". Every other number
 * is shortest with the fewest digits.
 *
 * @param double value
 *   The number.
 * @param char number[static WRITTEN_DOUBLE_SIZE]
 *   Its text with the fewest digits. It can have the decimal sign of the program's language.
 */
static void take_shorter_text(double value, char number[static WRITTEN_DOUBLE_SIZE]) {
  if (fabs(value) <= LARGEST_FULL_NUMBER) {
    return;
  }

  // A sign of several bytes would count as several characters, so it becomes a point first.
  put_point(number);
  char all_digits[WRITTEN_DOUBLE_SIZE];
  write_digits(value, DBL_DECIMAL_DIG, all_digits);
  size_t length = strlen(all_digits);
  if (length < strlen(number)) {
    memcpy(number, all_digits, length + 1);
  }
}

/** {@inheritdoc} */
void str_write_int(int value, char text_out[static STR_INT_TEXT_SIZE]) {
  // The array has room for every int, and a text this short needs no memory. So snprintf() can't
  // fail. A check of its result would do nothing, because gcc counts on that too and leaves the
  // check out.
  (void)snprintf(text_out, STR_INT_TEXT_SIZE, "%d", value);
}

/** {@inheritdoc} */
void str_write_size(size_t value, char text_out[static STR_SIZE_TEXT_SIZE]) {
  // snprintf() can't fail here, as for an int.
  (void)snprintf(text_out, STR_SIZE_TEXT_SIZE, "%zu", value);
}

/** {@inheritdoc} */
enum str_status str_write_long_double(long double value, char text_out[STR_LONG_DOUBLE_TEXT_SIZE]) {
  if (text_out == NULL) {
    return STR_BAD_ARGUMENT;
  }

  // printf() writes the sign of a "nan" too, which says nothing.
  if (isnan(value)) {
    memcpy(text_out, "nan", sizeof("nan"));
    return STR_OK;
  }
  char number[WRITTEN_LONG_DOUBLE_SIZE];
  int length = snprintf(number, sizeof(number), "%.*Lf", LONG_DOUBLE_DECIMALS, value);

  // printf() itself needs memory for a long number.
  if (length < 0) {
    return STR_NO_MEMORY;
  }
  put_point(number);
  size_t number_size = strlen(number) + 1;
  memcpy(text_out, number, number_size);
  return STR_OK;
}

/** {@inheritdoc} */
void str_write_double(double value, char text_out[static STR_DOUBLE_TEXT_SIZE]) {
  // printf() writes the sign of a "nan" too, which says nothing.
  if (isnan(value)) {
    memcpy(text_out, "nan", sizeof("nan"));
    return;
  }

  char number[WRITTEN_DOUBLE_SIZE];
  write_digits(value, DBL_DECIMAL_DIG, number);
  copy_number(number, text_out);
}

/** {@inheritdoc} */
void str_write_short_double(double value, char text_out[static STR_DOUBLE_TEXT_SIZE]) {
  // Whole numbers up to 2^53 stand in full, also when a text with an exponent would be shorter: a
  // person reads 100000 more easily than 1e+05.
  if (isnan(value) || is_full_number(value)) {
    str_write_double(value, text_out);
    return;
  }

  char number[WRITTEN_DOUBLE_SIZE];
  write_fewest_digits(value, number);
  take_shorter_text(value, number);
  copy_number(number, text_out);
}
