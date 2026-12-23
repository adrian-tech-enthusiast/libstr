#include <float.h>
#include <limits.h>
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

/** {@inheritdoc} */
int st_write_double(double value, char *text, size_t size) {
  if (text == NULL) {
    return 1;
  }
  // DBL_DECIMAL_DIG significant digits always read back as the same value. The
  // text always fits: there is room for every double, and for the decimal sign of
  // every language.
  char number[ST_DOUBLE_TEXT_SIZE + MB_LEN_MAX];
  (void)snprintf(number, sizeof(number), "%.*g", DBL_DECIMAL_DIG, value);
  put_point(number);
  // Leave the caller's place alone when the text doesn't fit.
  const size_t number_size = strlen(number) + 1;
  if (number_size > size) {
    return 1;
  }
  memcpy(text, number, number_size);
  return 0;
}
