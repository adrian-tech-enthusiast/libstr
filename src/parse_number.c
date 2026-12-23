#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../include/strutils.h"

/** {@inheritdoc} */
int st_parse_size(const char *text, size_t length, size_t *value_out) {
  if (text == NULL || value_out == NULL || length == 0) {
    return 1;
  }
  size_t value = 0;
  for (size_t i = 0; i < length; ++i) {
    if (text[i] < '0' || text[i] > '9') {
      return 1;
    }
    // Refuse the digit when the value would not fit with it.
    const size_t digit = (size_t)(text[i] - '0');
    if (value > (SIZE_MAX - digit) / 10) {
      return 1;
    }
    value = value * 10 + digit;
  }
  *value_out = value;
  return 0;
}

/**
 * Counts the digits at the start of a text.
 *
 * @param const char *text
 *   The text.
 *
 * @return size_t
 *   The number of digits before the first other character.
 */
static size_t count_digits(const char *text) {
  return strspn(text, "0123456789");
}

/**
 * Checks whether a whole text has the form of a decimal number.
 *
 * The form is: a sign or none, digits with one point or none, and an exponent or
 * none. The digits may stand on one side of the point only. The exponent is an e
 * in either case, a sign or none, and digits.
 *
 * @param const char *text
 *   The text to check.
 *
 * @return int
 *   1 when the whole text is one number, otherwise 0.
 */
static int is_decimal_number(const char *text) {
  size_t position = 0;
  if (text[position] == '-' || text[position] == '+') {
    position++;
  }
  // Count the digits on both sides of the point: there must be one at least.
  size_t digit_count = count_digits(&text[position]);
  position += digit_count;
  if (text[position] == '.') {
    position++;
    const size_t decimal_count = count_digits(&text[position]);
    position += decimal_count;
    digit_count += decimal_count;
  }
  if (digit_count == 0) {
    return 0;
  }
  // An exponent needs a digit too.
  if (text[position] == 'e' || text[position] == 'E') {
    position++;
    if (text[position] == '-' || text[position] == '+') {
      position++;
    }
    const size_t exponent_digit_count = count_digits(&text[position]);
    if (exponent_digit_count == 0) {
      return 0;
    }
    position += exponent_digit_count;
  }
  return text[position] == '\0';
}

/** {@inheritdoc} */
int st_parse_double(const char *text, double *value_out) {
  if (text == NULL || value_out == NULL) {
    return 1;
  }
  // strtod() takes more than a decimal number, such as spaces and "inf".
  if (is_decimal_number(text) == 0) {
    return 1;
  }
  char *end = NULL;
  const double value = strtod(text, &end);
  // In a language that writes a decimal comma, strtod() stops at the point.
  if (*end != '\0') {
    return 1;
  }
  // A number that is too large gives infinity.
  if (isfinite(value) == 0) {
    return 1;
  }
  *value_out = value;
  return 0;
}
