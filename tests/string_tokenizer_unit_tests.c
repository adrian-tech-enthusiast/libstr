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
int run_st_create_empty_unit_tests() {
  // The sizes to create empty strings of, row by row: 1 is the smallest
  // non-zero size, 4 is the size the out-of-bounds read was found with, and
  // 16 is a typical size.
  const size_t string_sizes[] = {1, 4, 16};
  // Calculate the number of cases to test.
  int num_tests = sizeof(string_sizes) / sizeof(string_sizes[0]);
  // Show friendly message.
  printf("------------------- st_create_empty(x) -------------------\n");
  // Test the cases.
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < num_tests; i++) {
    const size_t string_size = string_sizes[i];
    // Create the tokenizer over an empty string of the test size.
    struct StringTokenizer *tokenizer = st_create_empty(string_size);
    if (tokenizer == NULL) {
      printf("[Failed] st_create_empty(%zu) failed: the tokenizer could not be created.\n", string_size);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // The length must match the requested size.
    if (tokenizer->length != string_size) {
      printf("[Failed] st_create_empty(%zu) failed: expected length %zu, got %zu.\n", string_size, string_size, tokenizer->length);
      exit_status = EXIT_FAILURE;
      // Free the buffer and destroy the instance before the next case.
      free(tokenizer->string);
      st_destroy(tokenizer);
      continue;
    }
    // The buffer must end with the closing NUL, at the requested size.
    if (tokenizer->string[string_size] != '\0') {
      printf("[Failed] st_create_empty(%zu) failed: expected '\\0' at position %zu.\n", string_size, string_size);
      exit_status = EXIT_FAILURE;
      // Free the buffer and destroy the instance before the next case.
      free(tokenizer->string);
      st_destroy(tokenizer);
      continue;
    }
    // Print success message.
    printf("[Passed] st_create_empty(%zu) is an empty string of length %zu.\n", string_size, string_size);
    // The caller owns the buffer: free it before destroying the instance,
    // because st_destroy() frees the instance only.
    free(tokenizer->string);
    st_destroy(tokenizer);
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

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
  // Run st_create_empty(x) unit tests.
  if (run_st_create_empty_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run st_extract_numbers(x) unit tests.
  if (run_st_extract_numbers_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Return success status.
  return EXIT_SUCCESS;
}
