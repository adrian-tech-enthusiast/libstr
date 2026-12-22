#include <stdio.h>
#include <stdlib.h>
#include "../include/strutils.h"
#include "is_numeric_unit_tests.h"

/**
 * The character values the contract lists as numeric tokens: the ten
 * digits, the two sign characters, the decimal point and the two exponent
 * letters. Every other character value is not a numeric token.
 */
static const char numeric_token_values[] = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', '-', '+', '.', 'e', 'E'};
/**
 * The number of entries in the table above.
 */
#define NUMERIC_TOKEN_VALUE_COUNT (sizeof(numeric_token_values) / sizeof(numeric_token_values[0]))
/**
 * The characters that are not numeric tokens, for the readable checks
 * below: letters, the space, punctuation and the quote. The sweep covers
 * the control characters and the rest.
 */
static const char non_numeric_token_values[] = {'a', 'Z', ' ', ',', ';', '!', '"'};
/**
 * The number of entries in the table above.
 */
#define NON_NUMERIC_TOKEN_VALUE_COUNT (sizeof(non_numeric_token_values) / sizeof(non_numeric_token_values[0]))
/**
 * The number of byte values the sweep covers: a char holds 0 to 255 on the
 * family's targets.
 */
#define BYTE_VALUE_COUNT 256

/**
 * Say whether a character value is one of the contract's numeric tokens.
 *
 * The table of numeric token values is the contract itself: a character
 * value is a numeric token when the table holds it.
 *
 * @param const int char_value
 *   The character value to look up, 0 to 255.
 *
 * @return int
 *   Returns 1 when the table holds the value, otherwise 0.
 */
static int is_in_numeric_token_table(const int char_value) {
  // Search the table for the value.
  for (size_t i = 0; i < NUMERIC_TOKEN_VALUE_COUNT; i++) {
    if (numeric_token_values[i] == (char)char_value) {
      // The table holds the value: it is a numeric token.
      return 1;
    }
  }
  // The table does not hold the value: it is not a numeric token.
  return 0;
}

/** {@inheritdoc} */
int run_is_numeric_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_is_numeric(x) -------------------\n");
  // Keep the exit status of every check.
  int exit_status = EXIT_SUCCESS;
  // Check the characters of the contract's table: each must return 1.
  for (size_t i = 0; i < NUMERIC_TOKEN_VALUE_COUNT; i++) {
    char token = numeric_token_values[i];
    int result = st_is_numeric(token);
    if (result != 1) {
      printf("[Failed] st_is_numeric('%c') failed: expected 1, got %d.\n", token, result);
      exit_status = EXIT_FAILURE;
    } else {
      // Print success message.
      printf("[Passed] st_is_numeric('%c') is 1.\n", token);
    }
  }
  // Check characters that are not numeric tokens: each must return 0.
  for (size_t i = 0; i < NON_NUMERIC_TOKEN_VALUE_COUNT; i++) {
    char token = non_numeric_token_values[i];
    int result = st_is_numeric(token);
    if (result != 0) {
      printf("[Failed] st_is_numeric('%c') failed: expected 0, got %d.\n", token, result);
      exit_status = EXIT_FAILURE;
    } else {
      // Print success message.
      printf("[Passed] st_is_numeric('%c') is 0.\n", token);
    }
  }
  // Sweep every byte value against the contract's table: the function must
  // return 1 exactly for the table's characters. The message names the byte
  // value, because most of the values are not printable.
  int failed_value_count = 0;
  for (int char_value = 0; char_value < BYTE_VALUE_COUNT; char_value++) {
    // The character as st_is_numeric() takes it.
    char token = (char)char_value;
    // The value the contract requires for this character.
    int expected_value = is_in_numeric_token_table(char_value);
    int result = st_is_numeric(token);
    if (result != expected_value) {
      printf("[Failed] st_is_numeric(byte %d) failed: expected %d, got %d.\n", char_value, expected_value, result);
      exit_status = EXIT_FAILURE;
      failed_value_count = failed_value_count + 1;
    }
  }
  // Print the sweep summary when every value holds.
  if (failed_value_count == 0) {
    printf("[Passed] st_is_numeric() returns 1 for the contract's %d characters and 0 for the other %d byte values.\n", (int)NUMERIC_TOKEN_VALUE_COUNT, BYTE_VALUE_COUNT - (int)NUMERIC_TOKEN_VALUE_COUNT);
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}
