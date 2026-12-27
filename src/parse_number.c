/**
 * @file parse_number.c
 * @brief Read numbers from texts, with a point as their decimal sign in every language.
 */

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

/**
 * Append a digit to a whole number, or refuse it.
 *
 * @param size_t *value
 *   The number. It changes on success only.
 * @param char character
 *   The digit.
 *
 * @return int
 *   0 on success. 1 when the character is no digit, or the number doesn't fit a size_t
 *   with it.
 */
static int append_digit(size_t *value, char character) {
  if (character < '0' || character > '9') {
    return 1;
  }
  size_t digit = (size_t)(character - '0');
  if (*value > (SIZE_MAX - digit) / 10) {
    return 1;
  }
  *value = *value * 10 + digit;
  return 0;
}

/** {@inheritdoc} */
int st_parse_size(const char *text, size_t length, size_t *value_out) {
  if (text == NULL || value_out == NULL || length == 0) {
    return 1;
  }
  size_t value = 0;
  for (size_t i = 0; i < length; ++i) {
    if (append_digit(&value, text[i]) != 0) {
      return 1;
    }
  }
  *value_out = value;
  return 0;
}

/**
 * Skip the sign of a number.
 *
 * @param const char *text
 *   The text.
 *
 * @return const char*
 *   The place behind the sign, or text itself when it starts with none.
 */
static const char *skip_sign(const char *text) {
  if (*text == '-' || *text == '+') {
    return &text[1];
  }
  return text;
}

/**
 * Skip digits.
 *
 * @param const char *text
 *   The text.
 *
 * @return const char*
 *   The first place without a digit.
 */
static const char *skip_digits(const char *text) {
  return &text[strspn(text, "0123456789")];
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
static const char *skip_digits_with_point(const char *text) {
  const char *end = skip_digits(text);
  if (*end != '.') {
    return end;
  }
  const char *decimals = &end[1];
  const char *decimals_end = skip_digits(decimals);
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
static const char *skip_exponent(const char *text) {
  if (*text != 'e' && *text != 'E') {
    return text;
  }
  const char *digits = skip_sign(&text[1]);
  const char *end = skip_digits(digits);
  return (end == digits) ? text : end;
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
 * @return int
 *   1 when the whole text is one number, otherwise 0.
 */
static int is_decimal_number(const char *text) {
  const char *digits = skip_sign(text);
  const char *exponent = skip_digits_with_point(digits);
  if (exponent == digits) {
    return 0;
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
 *   Receives the sign with its closing NUL. It has room for DECIMAL_SIGN_SIZE
 *   bytes.
 */
static void find_decimal_sign(char *sign) {
  char sample[DECIMAL_SIGN_SIZE] = "";
  (void)snprintf(sample, sizeof(sample), "%.1f", 0.5);
  size_t sign_length = strcspn(&sample[1], "5");
  memcpy(sign, &sample[1], sign_length);
  sign[sign_length] = '\0';
}

/**
 * Copy the text of a number, with another decimal sign in place of its point.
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
  size_t size = strlen(text) + 1;
  size_t sign_length = strlen(sign);
  char *copy = allocator_allocate(size + sign_length, sizeof(char));
  if (copy == NULL) {
    return NULL;
  }
  size_t point = strcspn(text, ".");
  if (text[point] == '\0') {
    memcpy(copy, text, size);
    return copy;
  }
  // The part before the point, the sign, and the part behind the point with its NUL.
  size_t decimals = point + 1;
  memcpy(copy, text, point);
  memcpy(&copy[point], sign, sign_length);
  memcpy(&copy[point + sign_length], &text[decimals], size - decimals);
  return copy;
}

/**
 * Read a whole text as a double, with the decimal sign of the program's language.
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
  double value = strtod(text, &end);
  if (*end != '\0') {
    return 1;
  }
  *value_out = value;
  return 0;
}

/**
 * Read a decimal number as a double. Its decimal sign is a point in every language.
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
  int status = read_double(copy, value_out);
  allocator_free(copy);
  return status;
}

/** {@inheritdoc} */
int st_parse_double(const char *text, double *value_out) {
  if (text == NULL || value_out == NULL) {
    return 1;
  }
  // strtod() takes more than a decimal number, such as spaces and "inf" (C11,
  // section 7.22.1.3).
  if (!is_decimal_number(text)) {
    return 1;
  }
  double value = 0.0;
  if (read_double_with_point(text, &value) != 0) {
    return 1;
  }
  // A number that is too large gives infinity.
  if (!isfinite(value)) {
    return 1;
  }
  *value_out = value;
  return 0;
}

/**
 * Read a whole text as a long double, with the decimal sign of the program's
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
  long double value = strtold(text, &end);
  int error = errno;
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
 * Read a whole text as a long double in a language that has another decimal sign than
 * a point. The text has a point all the same.
 *
 * @param const char *text
 *   The text.
 * @param const char *sign
 *   The decimal sign of the language.
 * @param long double *value_out
 *   Receives the number, on success only.
 *
 * @return int
 *   0 on success, otherwise the reason as errno has it: one of read_long_double(), or
 *   ENOMEM.
 */
static int read_long_double_with_sign(const char *text, const char *sign, long double *value_out) {
  // strtold() would take the sign of this language for the point.
  if (strstr(text, sign) != NULL) {
    return EINVAL;
  }
  char *copy = copy_with_sign(text, sign);
  if (copy == NULL) {
    return ENOMEM;
  }
  int error = read_long_double(copy, value_out);
  allocator_free(copy);
  return error;
}

/** {@inheritdoc} */
long double st_stold(const char *numeric_string) {
  if (numeric_string == NULL) {
    errno = EINVAL;
    return 0;
  }
  char sign[DECIMAL_SIGN_SIZE];
  find_decimal_sign(sign);
  long double value = 0;
  int error = 0;
  if (strcmp(sign, ".") == 0) {
    error = read_long_double(numeric_string, &value);
  } else {
    error = read_long_double_with_sign(numeric_string, sign, &value);
  }
  errno = error;
  return value;
}
