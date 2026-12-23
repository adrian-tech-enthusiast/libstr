#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "../include/strutils.h"

/**
 * Room for any int as a string: the sign, up to 10 digits, and the NUL terminator.
 */
#define ITOS_MAX_SIZE 12
/**
 * Room for the worst case of the st_ldtos conversion below: the sign, up to 4933
 * integer digits (a long double reaches about 1.19e4932), the decimal point, the
 * NUMERIC_STRING_PRECISION decimals, and the NUL terminator.
 */
#define NUMERIC_STRING_MAX_SIZE 4950
#define NUMERIC_STRING_PRECISION 13

/** {@inheritdoc} */
char *st_itos(int value) {
  // Allocate room for the converted value.
  char *str = malloc(ITOS_MAX_SIZE);
  if (str == NULL) {
    return NULL; // Memory allocation failed
  }
  // Write the string; the allocation covers every int, so nothing is truncated.
  snprintf(str, ITOS_MAX_SIZE, "%d", value);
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
  // Allocate the exact room the conversion needs, its NUL terminator included.
  size_t size = (size_t)written + 1;
  char *str = malloc(size);
  if (str == NULL) {
    return NULL; // Memory allocation failed
  }
  // Copy the conversion into the allocated string.
  memcpy(str, buffer, size);
  return str;
}

/** {@inheritdoc} */
long double st_stold(const char *numeric_string) {
  // No text is no number.
  if (numeric_string == NULL) {
    errno = EINVAL;
    return 0;
  }
  char *endptr;
  errno = 0; // Reset errno before the call
  long double value = strtold(numeric_string, &endptr);

  if (errno != 0) {
    return 0; // Conversion error occurred
  }
  if (*endptr != '\0') {
    errno = EINVAL; // Not all input was converted
    return 0;
  }
  return value;
}
