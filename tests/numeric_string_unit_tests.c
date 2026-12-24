#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <float.h>
#include <allocator.h>
#include <test.h>
#include "../include/strutils.h"
#include "numeric_string_unit_tests.h"

/**
 * Room for the name of a check: its text, a number, and two texts of numbers.
 */
#define NAME_SIZE 256

/**
 * Checks the text that a function gave for a number.
 *
 * @param const char *subject
 *   The function that is tested.
 * @param const char *expected_text
 *   The text that is expected.
 * @param const char *text
 *   The text that came, or NULL.
 *
 * @return int
 *   0 when the texts are the same, otherwise 1.
 */
static int check_number_text(const char *subject, const char *expected_text, const char *text) {
  const char *shown_text = (text != NULL) ? text : "NULL";
  const int is_right = (text != NULL && strcmp(text, expected_text) == 0);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "%s comes out as a text (%s)", expected_text, shown_text);
  return unit_test_report(subject, is_right, name);
}

/** {@inheritdoc} */
int run_itos_unit_tests(void) {
  // Define int and expected string values used for testing.
  int int_values[] = {0, -123, 456, 2147483647, -2147483648};
  const char *string_values[] = {"0", "-123", "456", "2147483647", "-2147483648"};
  // Calculate the number of values to test.
  int num_tests = sizeof(int_values) / sizeof(int_values[0]);
  // Show friendly message.
  printf("------------------- st_itos(x) -------------------\n");
  // Test the values.
  int failures = 0;
  for (int i = 0; i < num_tests; i++) {
    char *result = st_itos(int_values[i]);
    failures += check_number_text("st_itos()", string_values[i], result);
    allocator_free(result);
  }
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/**
 * Checks that st_ldtos converts the largest long double in full.
 *
 * The conversion of LDBL_MAX holds 4933 integer digits, the point and 13
 * decimals: 4947 characters. The library formatted it into a 100-byte buffer
 * before and truncated it; the whole conversion must come back. The negative
 * value adds the sign: 4948 characters.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_ldtos_largest_values(void) {
  int failures = 0;
  char name[NAME_SIZE];
  // Check the largest long double.
  char *max_string = st_ldtos(LDBL_MAX);
  if (max_string == NULL) {
    failures += unit_test_report("st_ldtos()", 0, "LDBL_MAX comes out as a text");
  } else {
    size_t max_length = strlen(max_string);
    snprintf(name, sizeof(name), "LDBL_MAX has 4947 characters (%zu)", max_length);
    failures += unit_test_report("st_ldtos()", max_length == 4947, name);
    const int beginning_is_right = (strncmp(max_string, "118973149535723", 15) == 0);
    failures += unit_test_report("st_ldtos()", beginning_is_right, "LDBL_MAX begins with 118973149535723");
    // The point and the 13 decimals end the conversion: 14 characters, so the
    // point sits at 4933, the 4947 characters minus the 14.
    const size_t decimals_start = 4933;
    const int ending_is_right = (max_length == 4947 && strcmp(&max_string[decimals_start], ".0000000000000") == 0);
    failures += unit_test_report("st_ldtos()", ending_is_right, "LDBL_MAX ends with .0000000000000");
    // Free the converted string; the caller owns it.
    allocator_free(max_string);
  }
  // Check the negative of the largest long double: the sign adds one character.
  char *min_string = st_ldtos(-LDBL_MAX);
  if (min_string == NULL) {
    failures += unit_test_report("st_ldtos()", 0, "-LDBL_MAX comes out as a text");
  } else {
    size_t min_length = strlen(min_string);
    snprintf(name, sizeof(name), "-LDBL_MAX has 4948 characters (%zu)", min_length);
    failures += unit_test_report("st_ldtos()", min_length == 4948, name);
    failures += unit_test_report("st_ldtos()", min_string[0] == '-', "-LDBL_MAX begins with a minus");
    // Free the converted string; the caller owns it.
    allocator_free(min_string);
  }
  return failures;
}

/** {@inheritdoc} */
int run_ldtos_unit_tests(void) {
  // Define long double and expected string values used for testing.
  long double ld_values[] = {0.0000000000000L, -123.4561295663786L, 789.0123456788999L, 118.0472176809648L, -118.0472176809648L};
  const char *string_values[] = {"0.0000000000000", "-123.4561295663786", "789.0123456788999", "118.0472176809648", "-118.0472176809648"};
  // Calculate the number of values to test.
  int num_tests = sizeof(ld_values) / sizeof(ld_values[0]);
  // Show friendly message.
  printf("------------------- st_ldtos(x) -------------------\n");
  // Test the values.
  int failures = 0;
  for (int i = 0; i < num_tests; i++) {
    char *result = st_ldtos(ld_values[i]);
    failures += check_number_text("st_ldtos()", string_values[i], result);
    allocator_free(result);
  }
  // Check the largest long double and its negative convert in full.
  failures += check_ldtos_largest_values();
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/** {@inheritdoc} */
int run_stold_unit_tests(void) {
  // Define string and expected long double values used for testing.
  const char *string_values[] = {"0.0000000000000", "-123.4561295663786", "789.0123456788999", "118.0472176809648", "-118.0472176809648", "invalid"};
  long double ld_values[] = {0.0000000000000L, -123.4561295663786L, 789.0123456788999L, 118.0472176809648L, -118.0472176809648L, 0.0L};
  // Says for each text whether it is refused, with errno set.
  const int is_refused[] = {0, 0, 0, 0, 0, 1};
  // Calculate the number of values to test.
  int num_tests = sizeof(string_values) / sizeof(string_values[0]);
  // Show friendly message.
  printf("------------------- st_stold(x) -------------------\n");
  // Test the values.
  int failures = 0;
  for (int i = 0; i < num_tests; i++) {
    long double result = st_stold(string_values[i]);
    const int error = errno;
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "st_stold(): the value of \"%s\"", string_values[i]);
    failures += unit_test_valuel(name, result, ld_values[i], 0.0L);
    snprintf(name, sizeof(name), "\"%s\" %s (errno %d)", string_values[i], (is_refused[i] == 1) ? "sets errno" : "leaves errno at 0", error);
    failures += unit_test_report("st_stold()", (error != 0) == (is_refused[i] == 1), name);
  }
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/** {@inheritdoc} */
int run_numeric_string_tests(void) {
  // Every test runs, also after one that failed.
  const int itos_status = run_itos_unit_tests();
  const int ldtos_status = run_ldtos_unit_tests();
  const int stold_status = run_stold_unit_tests();
  if (itos_status != EXIT_SUCCESS || ldtos_status != EXIT_SUCCESS || stold_status != EXIT_SUCCESS) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
