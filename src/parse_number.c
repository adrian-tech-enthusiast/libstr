#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/strutils.h"

/**
 * Room for the decimal sign of a language as a text: one character, which can
 * have several bytes, and what printf() writes around it for 0.5.
 */
#define DECIMAL_SIGN_SIZE (MB_LEN_MAX + 4)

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
 * The form is the first one that strtod() reads (C11, section 7.22.1.3): a sign or
 * none, digits with one point or none, and an exponent or none. The digits may
 * stand on one side of the point only. The exponent is an e in either case, a sign
 * or none, and digits.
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

/**
 * Finds the decimal sign of the program's language: a point, a comma or another.
 *
 * printf() writes it between the two digits of 0.5. localeconv() knows it too,
 * but two threads must not call that at the same time.
 *
 * @param char *sign
 *   Receives the sign with its closing NUL. It has room for DECIMAL_SIGN_SIZE
 *   bytes.
 */
static void find_decimal_sign(char *sign) {
  char sample[DECIMAL_SIGN_SIZE] = "";
  (void)snprintf(sample, sizeof(sample), "%.1f", 0.5);
  const size_t sign_length = strcspn(&sample[1], "5");
  memcpy(sign, &sample[1], sign_length);
  sign[sign_length] = '\0';
}

/**
 * Copies the text of a number, with another decimal sign in place of its point.
 *
 * Only the first point is replaced, since a number has no second one.
 *
 * @param const char *text
 *   The text of the number.
 * @param const char *sign
 *   The decimal sign for the copy.
 *
 * @return char*
 *   The copy, or NULL when there is no memory. The caller frees it.
 */
static char *copy_with_sign(const char *text, const char *sign) {
  const size_t length = strlen(text);
  const size_t sign_length = strlen(sign);
  char *copy = allocator_allocate(length + sign_length + 1, sizeof(char));
  if (copy == NULL) {
    return NULL;
  }
  // The part before the point, or all of a text without one.
  const size_t point = strcspn(text, ".");
  memcpy(copy, text, point);
  copy[point] = '\0';
  if (text[point] == '.') {
    // The sign, and the part after the point with its closing NUL.
    memcpy(&copy[point], sign, sign_length);
    memcpy(&copy[point + sign_length], &text[point + 1], length - point);
  }
  return copy;
}

/**
 * Reads a whole text as a double, with the decimal sign of the program's
 * language.
 *
 * @param const char *text
 *   The text.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return int
 *   0 on success. 1 when strtod() stops before the end of the text.
 */
static int read_double(const char *text, double *value_out) {
  char *end = NULL;
  const double value = strtod(text, &end);
  if (*end != '\0') {
    return 1;
  }
  *value_out = value;
  return 0;
}

/**
 * Reads a decimal number as a double. Its decimal sign is a point in every
 * language.
 *
 * @param const char *text
 *   The text, which has the form of a decimal number.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return int
 *   0 on success. 1 when there is no memory.
 */
static int read_double_with_point(const char *text, double *value_out) {
  if (read_double(text, value_out) == 0) {
    return 0;
  }
  // strtod() stopped at the point: this language has another decimal sign.
  char sign[DECIMAL_SIGN_SIZE];
  find_decimal_sign(sign);
  char *copy = copy_with_sign(text, sign);
  if (copy == NULL) {
    return 1;
  }
  const int status = read_double(copy, value_out);
  allocator_free(copy);
  return status;
}

/**
 * Reads a whole text as a long double, with the decimal sign of the program's
 * language.
 *
 * @param const char *text
 *   The text.
 * @param long double *value_out
 *   Receives the number, on success only.
 *
 * @return int
 *   0 on success, otherwise the reason as errno has it: EINVAL when the text
 *   isn't one number, or ERANGE when the number doesn't fit a long double.
 */
static int read_long_double(const char *text, long double *value_out) {
  char *end = NULL;
  errno = 0;
  const long double value = strtold(text, &end);
  const int error = errno;
  // Refuse a text without a number, and one that goes on after it.
  if (end == text || *end != '\0') {
    return EINVAL;
  }
  if (error != 0) {
    return error;
  }
  *value_out = value;
  return 0;
}

/**
 * Reads a whole text as a long double. Its decimal sign is a point in every
 * language.
 *
 * @param const char *text
 *   The text.
 * @param long double *value_out
 *   Receives the number, on success only.
 *
 * @return int
 *   0 on success, otherwise the reason as errno has it: EINVAL when the text
 *   isn't one number, ERANGE when the number doesn't fit a long double, or
 *   ENOMEM.
 */
static int read_long_double_with_point(const char *text, long double *value_out) {
  char sign[DECIMAL_SIGN_SIZE];
  find_decimal_sign(sign);
  if (strcmp(sign, ".") == 0) {
    return read_long_double(text, value_out);
  }
  // strtold() would take the sign of this language for the point.
  if (strstr(text, sign) != NULL) {
    return EINVAL;
  }
  char *copy = copy_with_sign(text, sign);
  if (copy == NULL) {
    return ENOMEM;
  }
  const int error = read_long_double(copy, value_out);
  allocator_free(copy);
  return error;
}

/** {@inheritdoc} */
int st_parse_double(const char *text, double *value_out) {
  if (text == NULL || value_out == NULL) {
    return 1;
  }
  // strtod() takes more than a decimal number, such as spaces and "inf" (C11,
  // section 7.22.1.3).
  if (is_decimal_number(text) == 0) {
    return 1;
  }
  double value = 0.0;
  if (read_double_with_point(text, &value) != 0) {
    return 1;
  }
  // A number that is too large gives infinity.
  if (isfinite(value) == 0) {
    return 1;
  }
  *value_out = value;
  return 0;
}

/** {@inheritdoc} */
long double st_stold(const char *numeric_string) {
  // No text is no number.
  if (numeric_string == NULL) {
    errno = EINVAL;
    return 0;
  }
  long double value = 0;
  errno = read_long_double_with_point(numeric_string, &value);
  return value;
}
