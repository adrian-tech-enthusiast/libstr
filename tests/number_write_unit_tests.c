/**
 * @file number_write_unit_tests.c
 * @brief The tests of whole numbers and long doubles as texts, and back.
 */

#include <float.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/strutils.h"
#include "number_write_unit_tests.h"

/**
 * Room for the name of a check: a few words, and the text of a number.
 */
#define NAME_SIZE 128

/**
 * An int and its text.
 */
struct int_case {

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The number.
   *
   * @var int value.
   */
  int value;
};

/**
 * A long double and its text.
 */
struct long_double_case {

  /**
   * The text, with 13 decimals.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The number.
   *
   * @var long double value.
   */
  long double value;
};

/**
 * The long doubles that are written and read.
 */
static const struct long_double_case long_double_cases[] = {
  {"0.0000000000000", 0.0L},
  {"-123.4561295663786", -123.4561295663786L},
  {"789.0123456788999", 789.0123456788999L},
  {"118.0472176809648", 118.0472176809648L},
  {"-118.0472176809648", -118.0472176809648L},
};

/**
 * The number of them.
 */
#define LONG_DOUBLE_CASE_COUNT (sizeof(long_double_cases) / sizeof(long_double_cases[0]))

/**
 * Check the text that a function made of a number, and free it.
 *
 * @param const char *function
 *   The name of the function.
 * @param char *text
 *   The text, or NULL.
 * @param const char *expected_text
 *   The text that is right.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_text(const char *function, char *text, const char *expected_text) {
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%s: %s is written", function, expected_text);
  int failure_count = unit_test_text(name, text, expected_text);
  allocator_free(text);
  return failure_count;
}

/**
 * Check the texts of st_itos().
 *
 * @return int
 *   The number of failed checks.
 */
static int check_ints(void) {
  static const struct int_case cases[] = {
    {"0", 0},
    {"-123", -123},
    {"456", 456},
    {"2147483647", INT_MAX},
    {"-2147483648", INT_MIN},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    char *text = st_itos(cases[i].value);
    failure_count += check_text("st_itos()", text, cases[i].text);
  }
  return failure_count;
}

/**
 * Check the texts of st_ldtos().
 *
 * @return int
 *   The number of failed checks.
 */
static int check_long_doubles(void) {
  int failure_count = 0;
  for (size_t i = 0; i < LONG_DOUBLE_CASE_COUNT; i++) {
    char *text = st_ldtos(long_double_cases[i].value);
    failure_count += check_text("st_ldtos()", text, long_double_cases[i].text);
  }
  return failure_count;
}

/**
 * Check that a number too small for 13 decimals becomes 0, with its sign.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_small_long_doubles(void) {
  char *text = st_ldtos(1e-20L);
  int failure_count = check_text("st_ldtos(1e-20)", text, "0.0000000000000");
  text = st_ldtos(-1e-20L);
  failure_count += check_text("st_ldtos(-1e-20)", text, "-0.0000000000000");
  return failure_count;
}

/**
 * Check that one of the two largest long doubles is written to its end.
 *
 * @param long double value
 *   The number, which has 4933 digits before its point.
 * @param const char *beginning
 *   How its text has to begin.
 * @param size_t expected_length
 *   The number of characters that it has to have.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_largest(long double value, const char *beginning, size_t expected_length) {
  char *text = st_ldtos(value);
  if (text == NULL) {
    return unit_test_report("st_ldtos()", 0, "there is a text of the largest number");
  }
  size_t length = strlen(text);
  size_t beginning_length = strlen(beginning);
  const char *decimals = strchr(text, '.');
  int begins_right = (strncmp(text, beginning, beginning_length) == 0);
  int ends_right = decimals != NULL && strcmp(decimals, ".0000000000000") == 0;
  allocator_free(text);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "the number that begins with %s has %zu characters (%zu)", beginning, expected_length, length);
  return unit_test_report("st_ldtos()", length == expected_length && begins_right != 0 && ends_right != 0, name);
}

/**
 * Check both of the largest long doubles.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_largest_long_doubles(void) {
  // The digits before the point, the point, and 13 decimals. The sign is one more.
  int failure_count = check_largest(LDBL_MAX, "118973149535723", 4933 + 1 + 13);
  failure_count += check_largest(-LDBL_MAX, "-118973149535723", 1 + 4933 + 1 + 13);
  return failure_count;
}

/**
 * Check that st_parse_long_double() reads what st_ldtos() writes.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_parsed_long_doubles(void) {
  int failure_count = 0;
  for (size_t i = 0; i < LONG_DOUBLE_CASE_COUNT; i++) {
    const struct long_double_case *expected = &long_double_cases[i];
    long double value = -1.0L;
    int status = st_parse_long_double(expected->text, &value);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "%s is read (%d)", expected->text, status);
    failure_count += unit_test_report("st_parse_long_double()", status == 0 && value == expected->value, name);
  }
  return failure_count;
}

/** {@inheritdoc} */
int run_number_write_unit_tests(void) {
  int failure_count = check_ints();
  failure_count += check_long_doubles();
  failure_count += check_small_long_doubles();
  failure_count += check_largest_long_doubles();
  failure_count += check_parsed_long_doubles();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
