#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <errno.h>
#include <float.h>
#include <allocator.h>
#include "../include/strutils.h"
#include "numeric_string_unit_tests.h"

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
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < num_tests; i++) {
    int int_value = int_values[i];
    const char *string_value = string_values[i];
    char *result = st_itos(int_value);
    if (result == NULL) {
      printf("st_itos(%d) failed: returned NULL.\n", int_value);
      exit_status = EXIT_FAILURE;
      continue;
    }
    if (strcmp(result, string_value) != 0) {
      printf("st_itos(%d) failed: expected '%s', got '%s'\n", int_value, string_value, result);
      allocator_free(result);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Print success message.
    printf("[Passed] st_itos(%d) is '%s'.\n", int_value, result);
    allocator_free(result);
  }
  printf("\n");
  // Return exist status
  return exit_status;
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
 *   Returns EXIT_SUCCESS if both conversions are complete, otherwise
 *   EXIT_FAILURE.
 */
static int check_ldtos_largest_values(void) {
  int exit_status = EXIT_SUCCESS;
  // Check the largest long double.
  char *max_string = st_ldtos(LDBL_MAX);
  if (max_string == NULL) {
    printf("[Failed] st_ldtos(LDBL_MAX) failed: returned NULL.\n");
    exit_status = EXIT_FAILURE;
  } else {
    size_t max_length = strlen(max_string);
    // The point and the 13 decimals end the conversion: 14 characters, so the
    // point sits at 4933, the 4947 characters minus the 14.
    size_t decimals_start = 4933;
    if (max_length != 4947) {
      printf("[Failed] st_ldtos(LDBL_MAX) failed: expected 4947 characters, got %zu.\n", max_length);
      exit_status = EXIT_FAILURE;
    } else if (strncmp(max_string, "118973149535723", 15) != 0) {
      printf("[Failed] st_ldtos(LDBL_MAX) failed: expected it to begin with '118973149535723'.\n");
      exit_status = EXIT_FAILURE;
    } else if (strcmp(&max_string[decimals_start], ".0000000000000") != 0) {
      printf("[Failed] st_ldtos(LDBL_MAX) failed: expected it to end with '.0000000000000'.\n");
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] st_ldtos(LDBL_MAX) is the whole conversion, %zu characters.\n", max_length);
    }
    // Free the converted string; the caller owns it.
    allocator_free(max_string);
  }
  // Check the negative of the largest long double: the sign adds one character.
  char *min_string = st_ldtos(-LDBL_MAX);
  if (min_string == NULL) {
    printf("[Failed] st_ldtos(-LDBL_MAX) failed: returned NULL.\n");
    exit_status = EXIT_FAILURE;
  } else {
    size_t min_length = strlen(min_string);
    if (min_length != 4948) {
      printf("[Failed] st_ldtos(-LDBL_MAX) failed: expected 4948 characters, got %zu.\n", min_length);
      exit_status = EXIT_FAILURE;
    } else if (min_string[0] != '-') {
      printf("[Failed] st_ldtos(-LDBL_MAX) failed: expected it to begin with '-'.\n");
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] st_ldtos(-LDBL_MAX) is the whole conversion, %zu characters.\n", min_length);
    }
    // Free the converted string; the caller owns it.
    allocator_free(min_string);
  }
  return exit_status;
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
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < num_tests; i++) {
    long double ld_value = ld_values[i];
    const char *string_value = string_values[i];
    char *result = st_ldtos(ld_value);
    if (result == NULL) {
      printf("[Failed] st_ldtos(%.13Lf) failed: returned NULL.\n", ld_value);
      exit_status = EXIT_FAILURE;
      continue;
    }
    if (strcmp(result, string_value) != 0) {
      printf("[Failed] st_ldtos(%.13Lf) failed: expected '%s', got '%s'\n", ld_value, string_value, result);
      allocator_free(result);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Print success message.
    printf("[Passed] st_ldtos(%.13Lf) is '%s'.\n", ld_value, result);
    allocator_free(result);
  }
  // Check the largest long double and its negative convert in full.
  if (check_ldtos_largest_values() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  printf("\n");
  // Return exist status
  return exit_status;
}

/**
 * Helper function to compare two floating-point numbers.
 *
 * This function compares two floating-point numbers to see if they are within a small
 * epsilon range of each other.
 *
 * @param long double a
 *   The first floating-point number.
 * @param long double b
 *   The second floating-point number.
 * @param long double epsilon
 *   The tolerance range for comparison.
 *
 * @return int
 *   Returns 1 if the numbers are within the epsilon range, otherwise returns 0.
 */
static int compare_floats(long double a, long double b, long double epsilon) {
  return fabsl(a - b) < epsilon;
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
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < num_tests; i++) {
    const char *string_value = string_values[i];
    long double ld_value = ld_values[i];
    long double result = st_stold(string_value);
    if (errno != 0 && is_refused[i] == 0) {
      printf("[Failed]  st_stold(\"%s\") failed: expected %.13Lf, got %.13Lf, and errno set to %d.\n", string_value, ld_value, result, errno);
      exit_status = EXIT_FAILURE;
      continue;
    }
    if (errno == 0 && is_refused[i] == 1) {
      printf("[Failed]  st_stold(\"%s\") failed: expected %.13Lf, got %.13Lf, and expected errno to be set.\n", string_value, ld_value, result);
      exit_status = EXIT_FAILURE;
      continue;
    }
    if (!compare_floats(result, ld_value, 0.0000000000001)) {
      printf("[Failed]  st_stold(\"%s\") failed: expected %.13Lf, got %.13Lf.\n", string_value, ld_value, result);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Print success message.
    printf("[Passed]  st_stold(\"%s\") is %.13Lf.\n", string_value, result);
  }
  printf("\n");
  // Return exist status
  return exit_status;
}

/** {@inheritdoc} */
int run_numeric_string_tests(void) {
  // Run st_itos(x) unit tests.
  if (run_itos_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run st_ldtos(x) unit tests.
  if (run_ldtos_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run st_stold(x) unit tests.
  if (run_stold_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Return success status.
  return EXIT_SUCCESS;
}
