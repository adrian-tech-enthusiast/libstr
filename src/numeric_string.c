#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/strutils.h"

/**
 * What libstr assumes about the machine. A compiler that has it otherwise stops
 * here with the message.
 */
_Static_assert(CHAR_BIT == 8, "libstr needs bytes of 8 bits: it reads and writes UTF-8, and the sizes of its numbers are counted in them");
_Static_assert(INT_MAX == 2147483647, "libstr needs an int of 32 bits: ITOS_MAX_SIZE has room for 10 digits");
_Static_assert(DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024, "libstr needs the usual double of 64 bits (IEEE 754): ST_DOUBLE_TEXT_SIZE has room for its exponents");
_Static_assert(DBL_DECIMAL_DIG == 17, "libstr needs a double of 17 digits: ST_DOUBLE_TEXT_SIZE has room for them");

/**
 * Room for any int as a string: the sign, up to 10 digits, and the NUL terminator.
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
 * The largest whole number that st_write_short_double() writes in full: 2^53. A
 * double has every whole number up to here, and only some of the larger ones.
 */
#define LARGEST_FULL_NUMBER 9007199254740992.0

/**
 * Puts a point where a written number has the decimal sign of the program's
 * language.
 *
 * That sign can have several bytes. The text gets shorter then.
 *
 * @param char *number
 *   The text that printf() wrote for a number, with its closing NUL.
 */
static void put_point(char *number) {
  // The sign follows the first digits. "inf" and "nan" have none.
  const size_t digits_start = (number[0] == '-') ? 1 : 0;
  size_t sign_start = digits_start;
  while (number[sign_start] >= '0' && number[sign_start] <= '9') {
    sign_start++;
  }
  if (sign_start == digits_start) {
    return;
  }
  // Most languages have a point already. A whole number ends here, or goes on
  // with its exponent.
  char *sign = &number[sign_start];
  if (*sign == '.' || *sign == '\0' || *sign == 'e') {
    return;
  }
  // The decimals follow the point, with the closing NUL.
  const size_t sign_length = strcspn(sign, "0123456789");
  const size_t rest_size = strlen(&sign[sign_length]) + 1;
  sign[0] = '.';
  memmove(&sign[1], &sign[sign_length], rest_size);
}

/** {@inheritdoc} */
char *st_itos(int value) {
  // Allocate room for the converted value.
  char *str = allocator_allocate(ITOS_MAX_SIZE, sizeof(char));
  if (str == NULL) {
    return NULL; // Memory allocation failed
  }
  // Write the string; the allocation covers every int, so nothing is truncated.
  (void)snprintf(str, ITOS_MAX_SIZE, "%d", value);
  return str;
}

/** {@inheritdoc} */
char *st_ldtos(long double value) {
  // Ask for the length first: the largest numbers have 4933 digits before the
  // point, and most have only a few. After an error the length is negative, and
  // the allocator refuses the size that this gives.
  const int length = snprintf(NULL, 0, "%.*Lf", NUMERIC_STRING_PRECISION, value);
  const size_t size = (size_t)length + 1;
  char *text = allocator_allocate(size, sizeof(char));
  if (text == NULL) {
    return NULL;
  }
  const int written = snprintf(text, size, "%.*Lf", NUMERIC_STRING_PRECISION, value);
  if (written != length) {
    allocator_free(text);
    return NULL;
  }
  put_point(text);
  return text;
}

/**
 * Writes a double with a number of digits, and a point as its decimal sign.
 *
 * @param double value
 *   The number.
 * @param int digit_count
 *   The number of significant digits, from 1 to 17. Zeros at the end of the
 *   decimals are left out.
 * @param char *text
 *   Receives the text with its closing NUL, on success only.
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
  if (isnan(value) != 0) {
    // printf() writes its sign too, which says nothing.
    (void)snprintf(number, sizeof(number), "nan");
  } else {
    (void)snprintf(number, sizeof(number), "%.*g", digit_count, value);
  }
  put_point(number);
  // Leave the caller's place alone when the text doesn't fit.
  const size_t number_size = strlen(number) + 1;
  if (number_size > size) {
    return 1;
  }
  memcpy(text, number, number_size);
  return 0;
}

/**
 * Tells whether a number is a whole one that is written in full.
 *
 * @param double value
 *   The number.
 *
 * @return int
 *   1 for a whole number from -2^53 to 2^53, otherwise 0.
 */
static int is_full_number(double value) {
  // Infinity and "not a number" stop here, and the rest fits the whole type.
  if (!(value >= -LARGEST_FULL_NUMBER && value <= LARGEST_FULL_NUMBER)) {
    return 0;
  }
  const int64_t whole = (int64_t)value;
  return (double)whole == value;
}

/**
 * Finds the fewest digits with which printf() writes a text that reads back as the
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
  const int error = errno;
  int digit_count = 0;
  double value_back = 0.0;
  do {
    digit_count++;
    // Both functions have the decimal sign of the program's language here, so the
    // text needs no change before it is read, and no memory.
    char number[WRITTEN_DOUBLE_SIZE];
    (void)snprintf(number, sizeof(number), "%.*g", digit_count, value);
    value_back = strtod(number, NULL);
  } while (value_back != value && digit_count < DBL_DECIMAL_DIG);
  errno = error;
  return digit_count;
}

/** {@inheritdoc} */
int st_write_double(double value, char *text, size_t size) {
  // So many digits always read back as the same value (C11, section 5.2.4.2.2).
  return write_digits(value, DBL_DECIMAL_DIG, text, size);
}

/** {@inheritdoc} */
int st_write_short_double(double value, char *text, size_t size) {
  // With all the digits, printf() writes a whole number without an exponent.
  if (is_full_number(value) == 1) {
    return write_digits(value, DBL_DECIMAL_DIG, text, size);
  }
  const int digit_count = count_needed_digits(value);
  return write_digits(value, digit_count, text, size);
}
