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
 * Check that st_next_token() scans to the end of the string and stops.
 *
 * The check creates a tokenizer over the string, sets the position to the
 * start position, and steps once with st_next_token(). The scan crosses
 * the characters at most 32, the whitespace and the closing NUL, and must
 * stop one past the string's end, at length + 1, without reading past the
 * buffer: under AddressSanitizer, a read past the string fails the run.
 *
 * @param char *string_value
 *   The string to scan; a mutable array on the caller's stack, which the
 *   scan only reads.
 * @param const size_t start_position
 *   The position the scan starts from.
 * @param const size_t expected_position
 *   The position the scan must stop at, one past the string's end.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the scan stops as expected, otherwise EXIT_FAILURE.
 */
static int check_stops_at_end(char *string_value, const size_t start_position, const size_t expected_position) {
  // Create the tokenizer over the test string.
  struct StringTokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    printf("[Failed] st_next_token(\"%s\") failed: the tokenizer could not be created.\n", string_value);
    return EXIT_FAILURE;
  }
  // Set the position the scan starts from.
  tokenizer->position = start_position;
  // Step to the next token: the scan reaches the end of the string.
  st_next_token(tokenizer);
  // The scan must stop one past the string's end.
  if (tokenizer->position != expected_position) {
    printf("[Failed] st_next_token(\"%s\") from position %zu failed: expected %zu, got %zu.\n",
           string_value, start_position, expected_position, tokenizer->position);
    // Destroy the tokenizer; the test string is on the stack, so it is not freed.
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_next_token(\"%s\") from position %zu stops at position %zu, one past the end.\n",
         string_value, start_position, expected_position);
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * {@inheritdoc}
 */
int run_st_next_token_unit_tests() {
  // Show friendly message.
  printf("------------------- st_next_token(x) -------------------\n");
  // A string with a single character, scanned from position 0: the scan
  // crosses the character and the closing NUL, and stops one past the end.
  char single_character[] = "a";
  int single_character_status = check_stops_at_end(single_character, 0, 2);
  // A string of spaces only, scanned from position 0: the scan crosses every
  // character and the closing NUL, and stops one past the end.
  char spaces_only[] = "   ";
  int spaces_only_status = check_stops_at_end(spaces_only, 0, 4);
  // A word scanned from its last character, the position an extraction leaves
  // the cursor on: the scan crosses the closing NUL and stops one past the end.
  char word[] = "abc";
  int word_status = check_stops_at_end(word, 2, 4);
  printf("\n");
  // Return exit status.
  if (single_character_status == EXIT_FAILURE || spaces_only_status == EXIT_FAILURE || word_status == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check the value that starts at the tokenizer's position, as the JSON
 * decoder checks it.
 *
 * The value must match with st_starts_with(). After the match, the position
 * must stay on the value's last character, as st_extract_numbers() and
 * st_sub_string() leave it, and the next st_next_token() must land on the
 * structural character that follows the value, so the value's end does not
 * hide it. Each check prints its result, and the walk stops at the first
 * failed check: the checks after it walk on from the position this one
 * checks.
 *
 * @param struct StringTokenizer* tokenizer
 *   Pointer to the tokenizer instance, on the value's first character.
 * @param const char *snippet
 *   The JSON snippet being walked, for the messages.
 * @param const char *value
 *   The value the tokenizer must match, for the messages.
 * @param const size_t last_position
 *   The index of the value's last character in the snippet.
 * @param const char next_token
 *   The character the next st_next_token() must land on.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all the checks pass, otherwise EXIT_FAILURE.
 */
static int check_decoded_value(struct StringTokenizer *tokenizer, const char *snippet,
                               const char *value, const size_t last_position, const char next_token) {
  // The value must match at the tokenizer's position.
  int match_status = st_starts_with(tokenizer, value);
  if (match_status != 1) {
    printf("[Failed] st_starts_with(\"%s\") in %s failed: expected 1, got %d.\n", value, snippet, match_status);
    return EXIT_FAILURE;
  }
  printf("[Passed] st_starts_with(\"%s\") matches in %s.\n", value, snippet);
  // The position must stay on the value's last character.
  if (tokenizer->position != last_position) {
    printf("[Failed] The position after \"%s\" in %s failed: expected %zu, the value's last character, got %zu.\n",
           value, snippet, last_position, tokenizer->position);
    return EXIT_FAILURE;
  }
  printf("[Passed] The position after \"%s\" in %s stays on the value's last character, index %zu.\n",
         value, snippet, last_position);
  // Step to the next token: the character that follows the value must not be
  // skipped.
  st_next_token(tokenizer);
  char token = st_current_token(tokenizer);
  if (token != next_token) {
    printf("[Failed] The next token after \"%s\" in %s failed: expected '%c', got '%c'.\n", value, snippet, next_token, token);
    return EXIT_FAILURE;
  }
  printf("[Passed] The next token after \"%s\" in %s is '%c'.\n", value, snippet, next_token);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Walk the object snippet {"a":true} through the tokenizer, as the JSON
 * decoder walks it: past the opening brace, the key with st_sub_string(),
 * the colon, and the value with check_decoded_value().
 *
 * The snippet holds the indices:
 * {  "  a  "  :  t  r  u  e  }
 * 0  1  2  3  4  5  6  7  8  9
 *
 * @return int
 *   Returns EXIT_SUCCESS if every step holds, otherwise EXIT_FAILURE.
 */
static int walk_true_in_object() {
  // The snippet. st_create() takes a char *, so the snippet is a mutable
  // array; the walk only reads it.
  char snippet[] = "{\"a\":true}";
  // Create the tokenizer over the snippet. The snippet is on the stack, so
  // the tokenizer does not own it.
  struct StringTokenizer *tokenizer = st_create(snippet);
  if (tokenizer == NULL) {
    printf("[Failed] Walk of {\"a\":true}: the tokenizer could not be created.\n");
    return EXIT_FAILURE;
  }
  // The walk starts on the object's opening brace.
  char first_token = st_current_token(tokenizer);
  if (first_token != '{') {
    printf("[Failed] Walk of {\"a\":true}: expected '{' at position 0, got '%c'.\n", first_token);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  printf("[Passed] Walk of {\"a\":true}: starts on '{'.\n");
  // Step to the key and check it. st_sub_string() leaves the position on the
  // key's closing double quote.
  st_next_token(tokenizer);
  char *key = st_sub_string(tokenizer, '"', '"');
  if (key == NULL) {
    printf("[Failed] Walk of {\"a\":true}: the key could not be extracted.\n");
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  if (strcmp(key, "a") != 0) {
    printf("[Failed] Walk of {\"a\":true}: expected the key 'a', got '%s'.\n", key);
    free(key);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  printf("[Passed] Walk of {\"a\":true}: the key is 'a'.\n");
  // The caller owns the extracted key: free it.
  free(key);
  // Step to the colon that follows the key and check it.
  st_next_token(tokenizer);
  char colon_token = st_current_token(tokenizer);
  if (colon_token != ':') {
    printf("[Failed] Walk of {\"a\":true}: expected ':' after the key, got '%c'.\n", colon_token);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  printf("[Passed] Walk of {\"a\":true}: the key is followed by ':'.\n");
  // Step to the value and check it; the next token must be the object's
  // closing brace.
  st_next_token(tokenizer);
  if (check_decoded_value(tokenizer, snippet, "true", 8, '}') == EXIT_FAILURE) {
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Destroy the tokenizer; the snippet is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Walk the array snippet [null,false] through the tokenizer, as the JSON
 * decoder walks it: past the opening bracket, the two values with
 * check_decoded_value(), and the comma between them.
 *
 * The snippet holds the indices:
 * [  n  u  l  l  ,  f  a  l  s  e  ]
 * 0  1  2  3  4  5  6  7  8  9  10 11
 *
 * @return int
 *   Returns EXIT_SUCCESS if every step holds, otherwise EXIT_FAILURE.
 */
static int walk_null_and_false_in_array() {
  // The snippet. st_create() takes a char *, so the snippet is a mutable
  // array; the walk only reads it.
  char snippet[] = "[null,false]";
  // Create the tokenizer over the snippet. The snippet is on the stack, so
  // the tokenizer does not own it.
  struct StringTokenizer *tokenizer = st_create(snippet);
  if (tokenizer == NULL) {
    printf("[Failed] Walk of [null,false]: the tokenizer could not be created.\n");
    return EXIT_FAILURE;
  }
  // The walk starts on the array's opening bracket.
  char first_token = st_current_token(tokenizer);
  if (first_token != '[') {
    printf("[Failed] Walk of [null,false]: expected '[' at position 0, got '%c'.\n", first_token);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  printf("[Passed] Walk of [null,false]: starts on '['.\n");
  // Step to the first value and check it; the next token must be the comma.
  st_next_token(tokenizer);
  if (check_decoded_value(tokenizer, snippet, "null", 4, ',') == EXIT_FAILURE) {
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Step past the comma to the second value and check it; the next token must
  // be the array's closing bracket.
  st_next_token(tokenizer);
  if (check_decoded_value(tokenizer, snippet, "false", 10, ']') == EXIT_FAILURE) {
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Destroy the tokenizer; the snippet is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * {@inheritdoc}
 */
int run_st_starts_with_unit_tests() {
  // Show friendly message.
  printf("------------------- st_starts_with(x) -------------------\n");
  // Walk the object snippet; the walk fails on its first failed check.
  int object_walk_status = walk_true_in_object();
  // Walk the array snippet, even if the object walk failed, so one run
  // reports every walk that fails.
  int array_walk_status = walk_null_and_false_in_array();
  printf("\n");
  // Return exit status.
  if (object_walk_status == EXIT_FAILURE || array_walk_status == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Return success status.
  return EXIT_SUCCESS;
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
  // Run st_next_token(x) unit tests.
  if (run_st_next_token_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run st_starts_with(x) unit tests.
  if (run_st_starts_with_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Return success status.
  return EXIT_SUCCESS;
}
