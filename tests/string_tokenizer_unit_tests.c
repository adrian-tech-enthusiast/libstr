#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/strutils.h"
#include "string_tokenizer_unit_tests.h"

// Room for the longest test string below, "12.5,", plus its NUL terminator.
#define STRING_VALUE_WIDTH 6

/**
 * {@inheritdoc}
 */
int run_st_extract_numbers_unit_tests() {
  // The string to tokenize and the number expected from it, row by row:
  // "123," stops at the comma and yields "123" (#5); "123" ends at the string's
  // last character; "12.5," keeps the decimal point; "-7," keeps the sign;
  // "abc" holds no numbers, so the extraction returns NULL.
  char string_values[][STRING_VALUE_WIDTH] = {"123,", "123", "12.5,", "-7,", "abc"};
  const char *expected_values[] = {"123", "123", "12.5", "-7", NULL};
  // Calculate the number of cases to test.
  int num_tests = sizeof(string_values) / sizeof(string_values[0]);
  // Show friendly message.
  printf("------------------- st_extract_numbers(x) -------------------\n");
  // Test the cases.
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < num_tests; i++) {
    char *string_value = string_values[i];
    const char *expected_value = expected_values[i];
    // Create the tokenizer over the test string.
    struct StringTokenizer *tokenizer = st_create(string_value);
    if (tokenizer == NULL) {
      printf("[Failed] st_extract_numbers(\"%s\") failed: the tokenizer could not be created.\n", string_value);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Extract the numbers from the tokenized string.
    char *numbers = st_extract_numbers(tokenizer);
    // Destroy the tokenizer; the test string is on the stack, so it is not freed.
    st_destroy(tokenizer);
    // Check the extraction against the expected value.
    if (expected_value == NULL) {
      // The string holds no numbers: the extraction must return NULL.
      if (numbers != NULL) {
        printf("[Failed] st_extract_numbers(\"%s\") failed: expected NULL, got '%s'.\n", string_value, numbers);
        free(numbers);
        exit_status = EXIT_FAILURE;
        continue;
      }
      // Print success message.
      printf("[Passed] st_extract_numbers(\"%s\") is NULL.\n", string_value);
      continue;
    }
    if (numbers == NULL) {
      printf("[Failed] st_extract_numbers(\"%s\") failed: expected '%s', got NULL.\n", string_value, expected_value);
      exit_status = EXIT_FAILURE;
      continue;
    }
    if (strcmp(numbers, expected_value) != 0) {
      printf("[Failed] st_extract_numbers(\"%s\") failed: expected '%s', got '%s'.\n", string_value, expected_value, numbers);
      free(numbers);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Print success message.
    printf("[Passed] st_extract_numbers(\"%s\") is '%s'.\n", string_value, numbers);
    // Free the extracted numbers; the caller owns them.
    free(numbers);
  }
  printf("\n");
  // Return exist status
  return exit_status;
}

/**
 * {@inheritdoc}
 */
int run_string_tokenizer_tests() {
  // Run st_extract_numbers(x) unit tests.
  if (run_st_extract_numbers_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Return success status.
  return EXIT_SUCCESS;
}
