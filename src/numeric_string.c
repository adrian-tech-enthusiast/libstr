#include <float.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/strutils.h"

/**
 * Room for any int as a string: the sign, up to 10 digits, and the NUL terminator.
 */
#define ITOS_MAX_SIZE 12
/**
 * Room for the worst case of the st_ldtos conversion below: the sign, up to 4933
 * integer digits (a long double reaches about 1.19e4932), the decimal sign of the
 * program's language, the NUMERIC_STRING_PRECISION decimals, and the NUL
 * terminator.
 */
#define NUMERIC_STRING_MAX_SIZE (4950 + MB_LEN_MAX)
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
  // Format into a buffer sized for the conversion's worst case, so the string
  // is never truncated.
  char buffer[NUMERIC_STRING_MAX_SIZE];
  // Convert the value; the return value counts the characters written.
  int written = snprintf(buffer, sizeof(buffer), "%.*Lf", NUMERIC_STRING_PRECISION, value);
  // The buffer covers the worst case of today's long double, but the copy below
  // must never read past it: reject a conversion that failed or did not fit.
  if (written < 0 || written >= (int)sizeof(buffer)) {
    return NULL;
  }
  put_point(buffer);
  // Allocate the exact room the conversion needs, its NUL terminator included.
  size_t size = strlen(buffer) + 1;
  char *str = allocator_allocate(size, sizeof(char));
  if (str == NULL) {
    return NULL; // Memory allocation failed
  }
  // Copy the conversion into the allocated string.
  memcpy(str, buffer, size);
  return str;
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
