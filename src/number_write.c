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
 * Find the shortest text that printf() writes with %g and that reads back as the same double.
 *
 * Each number of digits from 1 to DBL_DECIMAL_DIG is tried, and the first text of the shortest
 * length that reads back wins. When two texts have the same length, the first one tried wins,
 * which is the one with fewer digits.
 *
 * @param double value
 *   The number.
 * @param char best_out[WRITTEN_DOUBLE_SIZE]
 *   Receives the shortest text, with its closing zero byte. DBL_DECIMAL_DIG digits always read
 *   back as the same value (C11, section 5.2.4.2.2), so one is always found.
 */
static void find_shortest_text(double value, char best_out[WRITTEN_DOUBLE_SIZE]) {
  char candidate[WRITTEN_DOUBLE_SIZE];
  best_out[0] = '\0';
  size_t shortest_length = SIZE_MAX;

  // strtod() sets errno for the largest and the smallest numbers. Nothing is wrong
  // with them here, so the caller finds its errno as it was.
  int error = errno;
  for (int digit_count = 1; digit_count <= DBL_DECIMAL_DIG; digit_count++) {
    if (!is_written_exactly(value, digit_count, candidate)) {
      continue;
    }
    size_t candidate_length = strlen(candidate);
    if (candidate_length < shortest_length) {
      shortest_length = candidate_length;
      memcpy(best_out, candidate, candidate_length + 1);
    }
  }
  errno = error;
}

/**
 * Write a double with the shortest text that printf() writes with %g and that reads back as the
 * same double.
 *
 * %g writes a fixed form or an exponent form, by the number of digits. A form with more digits can
 * be shorter, when it stands without an exponent: "90071992547409920" is shorter than
 * "9.007199254740992e+16".
 *
 * @param double value
 *   The number.
 * @param char number_out[static WRITTEN_DOUBLE_SIZE]
 *   Receives the text, with the decimal sign of the program's language.
 */
static void write_shortest_text(double value, char number_out[static WRITTEN_DOUBLE_SIZE]) {
  char best[WRITTEN_DOUBLE_SIZE];
  find_shortest_text(value, best);
  size_t best_size = strlen(best) + 1;
  memcpy(number_out, best, best_size);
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
  // Whole numbers up to 2^53 stand in full, even when an exponent form is shorter. They have to be
  // gone before the search below, which would write 1e+05 for 100000.
  if (isnan(value) || is_full_number(value)) {
    str_write_double(value, text_out);
    return;
  }

  char number[WRITTEN_DOUBLE_SIZE];
  write_shortest_text(value, number);
  copy_number(number, text_out);
}
