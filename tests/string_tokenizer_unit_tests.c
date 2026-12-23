#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include <errno.h>
#include <math.h>
#include <allocator.h>
#include "../include/strutils.h"
#include "string_tokenizer_unit_tests.h"

/**
 * Room for the longest test string below, "12.5,", plus its NUL terminator.
 */
#define STRING_VALUE_WIDTH 6
/**
 * Room for the longest text st_append_double() appends in the tests below,
 * the 24 characters of -DBL_MAX, plus the NUL terminator: 32 covers them.
 */
#define APPEND_BUFFER_WIDTH 32

/** {@inheritdoc} */
int run_st_create_empty_unit_tests(void) {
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
    struct string_tokenizer *tokenizer = st_create_empty(string_size);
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
      allocator_free(tokenizer->string);
      st_destroy(tokenizer);
      continue;
    }
    // The buffer must end with the closing NUL, at the requested size.
    if (tokenizer->string[string_size] != '\0') {
      printf("[Failed] st_create_empty(%zu) failed: expected '\\0' at position %zu.\n", string_size, string_size);
      exit_status = EXIT_FAILURE;
      // Free the buffer and destroy the instance before the next case.
      allocator_free(tokenizer->string);
      st_destroy(tokenizer);
      continue;
    }
    // Print success message.
    printf("[Passed] st_create_empty(%zu) is an empty string of length %zu.\n", string_size, string_size);
    // The caller owns the buffer: free it before destroying the instance,
    // because st_destroy() frees the instance only.
    allocator_free(tokenizer->string);
    st_destroy(tokenizer);
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Extracts the numbers of one string, and checks the result and the position.
 *
 * @param char *string_value
 *   The string to tokenize.
 * @param size_t start_position
 *   The position the extraction starts from.
 * @param const char *expected_value
 *   The expected numbers, or NULL when the string holds none there.
 * @param size_t expected_position
 *   The expected position after the extraction.
 *
 * @return int
 *   EXIT_SUCCESS if the case passes, otherwise EXIT_FAILURE.
 */
static int check_st_extract_numbers(char *string_value, size_t start_position, const char *expected_value, size_t expected_position) {
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    printf("[Failed] st_extract_numbers(\"%s\") failed: the tokenizer could not be created.\n", string_value);
    return EXIT_FAILURE;
  }
  // Move the position to the tested start position.
  tokenizer->position = start_position;
  // Extract the numbers from the tokenized string.
  char *numbers = st_extract_numbers(tokenizer);
  // Save the position the extraction left; the destroy below frees it.
  size_t final_position = tokenizer->position;
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Check the extraction against the expected value.
  if (expected_value == NULL) {
    // The string holds no numbers: the extraction must return NULL, and the
    // position must stay where it started.
    if (numbers != NULL || final_position != start_position) {
      printf("[Failed] st_extract_numbers(\"%s\") from %zu failed: expected NULL and position %zu, got '%s' and position %zu.\n", string_value, start_position, start_position, (numbers != NULL) ? numbers : "NULL", final_position);
      if (numbers != NULL) {
        allocator_free(numbers);
      }
      return EXIT_FAILURE;
    }
    // Print success message.
    printf("[Passed] st_extract_numbers(\"%s\") from %zu is NULL, position %zu.\n", string_value, start_position, final_position);
    return EXIT_SUCCESS;
  }
  if (numbers == NULL || strcmp(numbers, expected_value) != 0 || final_position != expected_position) {
    printf("[Failed] st_extract_numbers(\"%s\") from %zu failed: expected '%s' at position %zu, got %s at position %zu.\n", string_value, start_position, expected_value, expected_position, (numbers != NULL) ? numbers : "NULL", final_position);
    if (numbers != NULL) {
      allocator_free(numbers);
    }
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_extract_numbers(\"%s\") is '%s', position %zu.\n", string_value, numbers, final_position);
  // Free the extracted numbers; the caller owns them.
  allocator_free(numbers);
  return EXIT_SUCCESS;
}

/**
 * Check that st_extract_numbers() finds no numbers past the end of the text.
 *
 * The array holds digits after the text's closing NUL. A read past the text
 * finds them, so the check fails without a sanitizer too.
 *
 * @return int
 *   EXIT_SUCCESS if the case passes, otherwise EXIT_FAILURE.
 */
static int check_numbers_past_the_end(void) {
  char characters[] = {'a', 'b', 'c', '\0', '4', '5', '\0'};
  // The tokenizer knows the text "abc" only. The position is on the first
  // digit after it.
  return check_st_extract_numbers(characters, 4, NULL, 4);
}

/** {@inheritdoc} */
int run_st_extract_numbers_unit_tests(void) {
  // The strings to tokenize, their start positions, the numbers expected from
  // them and the positions expected after them, row by row:
  // "123," stops at the comma and yields "123" (#5); "123" ends at the string's
  // last character; "12.5," keeps the decimal point; "-7," keeps the sign;
  // "abc" holds no numbers, so the extraction returns NULL and the position
  // stays at 0; "x,5" from position 1 starts on the comma: the extraction
  // returns NULL, and the position stays at 1 (#20).
  char string_values[][STRING_VALUE_WIDTH] = {"123,", "123", "12.5,", "-7,", "abc", "x,5"};
  const size_t start_positions[] = {0, 0, 0, 0, 0, 1};
  const char *expected_values[] = {"123", "123", "12.5", "-7", NULL, NULL};
  const size_t expected_positions[] = {2, 2, 3, 1, 0, 1};
  // Calculate the number of cases to test.
  int num_tests = sizeof(string_values) / sizeof(string_values[0]);
  // Show friendly message.
  printf("------------------- st_extract_numbers(x) -------------------\n");
  // Test the cases.
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < num_tests; i++) {
    char *string_value = string_values[i];
    const size_t start_position = start_positions[i];
    const char *expected_value = expected_values[i];
    const size_t expected_position = expected_positions[i];
    if (check_st_extract_numbers(string_value, start_position, expected_value, expected_position) != EXIT_SUCCESS) {
      exit_status = EXIT_FAILURE;
    }
  }
  // Test a position past the end of the text.
  if (check_numbers_past_the_end() != EXIT_SUCCESS) {
    exit_status = EXIT_FAILURE;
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
 * the whitespace, the characters at most 32, and must stop on the closing
 * NUL at the end of the string, at length, without reading past the
 * buffer: under AddressSanitizer, a read past the string fails the run.
 *
 * @param char *string_value
 *   The string to scan; a mutable array on the caller's stack, which the
 *   scan only reads.
 * @param const size_t start_position
 *   The position the scan starts from.
 * @param const size_t expected_position
 *   The position the scan must stop at, the closing NUL at the end of the
 *   string.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the scan stops as expected, otherwise EXIT_FAILURE.
 */
static int check_stops_at_end(char *string_value, const size_t start_position, const size_t expected_position) {
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    printf("[Failed] st_next_token(\"%s\") failed: the tokenizer could not be created.\n", string_value);
    return EXIT_FAILURE;
  }
  // Set the position the scan starts from.
  tokenizer->position = start_position;
  // Step to the next token: the scan reaches the end of the string.
  st_next_token(tokenizer);
  // The scan must stop on the closing NUL at the end of the string.
  if (tokenizer->position != expected_position) {
    printf("[Failed] st_next_token(\"%s\") from position %zu failed: expected %zu, got %zu.\n", string_value, start_position, expected_position, tokenizer->position);
    // Destroy the tokenizer; the test string is on the stack, so it is not freed.
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_next_token(\"%s\") from position %zu stops at position %zu, on the closing NUL.\n", string_value, start_position, expected_position);
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check the current token and a one-character slice at a position of the
 * string where no character is left: the current token must be the closing
 * NUL and the slice must return NULL, never a read past the block.
 *
 * @param const char *string_value
 *   The string under test, for the messages.
 * @param const char *where
 *   Where the position sits, "at the end of" or "past the end of", for the
 *   messages.
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance, on the position to check.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the checks pass, otherwise EXIT_FAILURE.
 */
static int check_no_character_left(const char *string_value, const char *where, struct string_tokenizer *tokenizer) {
  // The current token must be the closing NUL, not a read past the buffer.
  char token = st_current_token(tokenizer);
  if (token != '\0') {
    printf("[Failed] The current token %s \"%s\" failed: expected '\\0', got '%c'.\n", where, string_value, token);
    return EXIT_FAILURE;
  }
  printf("[Passed] The current token %s \"%s\" is '\\0'.\n", where, string_value);
  // A slice of one character must return NULL: no character is left.
  char *slice = st_slice_string(tokenizer, 1);
  if (slice != NULL) {
    printf("[Failed] st_slice_string(x, 1) %s \"%s\" failed: expected NULL, got '%s'.\n", where, string_value, slice);
    // Free the slice; the caller owns it.
    allocator_free(slice);
    return EXIT_FAILURE;
  }
  printf("[Passed] st_slice_string(x, 1) %s \"%s\" is NULL.\n", where, string_value);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check the end of the string after a scan, on a heap copy of the string:
 * the copy lets the sanitizers and Valgrind see the block's end, so a read
 * past the buffer fails the run. The scan from the start position reaches
 * the end of the string, where the current token must be the closing NUL
 * and a slice must return NULL.
 *
 * @param const char *string_value
 *   The string to test; the check copies it to the heap.
 * @param const size_t start_position
 *   The position the scan starts from; the scan must reach the end of the
 *   string.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the end of the string holds, otherwise EXIT_FAILURE.
 */
static int check_end_after_scan(const char *string_value, const size_t start_position) {
  // Copy the string to the heap, so the checks run on a block whose end the
  // sanitizers and Valgrind can see.
  char *string_copy = st_copy_string(string_value);
  if (string_copy == NULL) {
    printf("[Failed] End of string \"%s\": the heap copy could not be made.\n", string_value);
    return EXIT_FAILURE;
  }
  // Create the tokenizer over the heap copy.
  struct string_tokenizer *tokenizer = st_create(string_copy);
  if (tokenizer == NULL) {
    printf("[Failed] End of string \"%s\": the tokenizer could not be created.\n", string_value);
    allocator_free(string_copy);
    return EXIT_FAILURE;
  }
  // Set the position the scan starts from and step: the scan reaches the end
  // of the string.
  tokenizer->position = start_position;
  st_next_token(tokenizer);
  // Check the current token and a slice at the end of the string.
  int end_status = check_no_character_left(string_value, "at the end of", tokenizer);
  // The caller owns the copy: free it, then destroy the instance, because
  // st_destroy() frees the instance only.
  allocator_free(string_copy);
  st_destroy(tokenizer);
  // Return exit status.
  return end_status;
}

/**
 * Check the string with the position set past its end, on a heap copy of
 * the string: the position is a public field and a caller can set it
 * anywhere, so the current token must be the closing NUL and a slice must
 * return NULL, never a read past the block.
 *
 * @param const char *string_value
 *   The string to test; the check copies it to the heap.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the end of the string holds, otherwise EXIT_FAILURE.
 */
static int check_position_past_the_end(const char *string_value) {
  // Copy the string to the heap, so the checks run on a block whose end the
  // sanitizers and Valgrind can see.
  char *string_copy = st_copy_string(string_value);
  if (string_copy == NULL) {
    printf("[Failed] End of string \"%s\": the heap copy could not be made.\n", string_value);
    return EXIT_FAILURE;
  }
  // Create the tokenizer over the heap copy.
  struct string_tokenizer *tokenizer = st_create(string_copy);
  if (tokenizer == NULL) {
    printf("[Failed] End of string \"%s\": the tokenizer could not be created.\n", string_value);
    allocator_free(string_copy);
    return EXIT_FAILURE;
  }
  // Set the position past the end of the string.
  tokenizer->position = tokenizer->length + 5;
  // Check the current token and a slice past the end of the string.
  int end_status = check_no_character_left(string_value, "past the end of", tokenizer);
  // The caller owns the copy: free it, then destroy the instance, because
  // st_destroy() frees the instance only.
  allocator_free(string_copy);
  st_destroy(tokenizer);
  // Return exit status.
  return end_status;
}

/** {@inheritdoc} */
int run_st_next_token_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_next_token(x) -------------------\n");
  // The exit status of the checks below.
  int exit_status = EXIT_SUCCESS;
  // A string with a single character, scanned from position 0: the scan
  // crosses the character and stops on the closing NUL at the end.
  char single_character[] = "a";
  if (check_stops_at_end(single_character, 0, 1) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // A string of spaces only, scanned from position 0: the scan crosses every
  // space and stops on the closing NUL at the end.
  char spaces_only[] = "   ";
  if (check_stops_at_end(spaces_only, 0, 3) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // A word scanned from its last character, the position an extraction leaves
  // the cursor on: the scan stops on the closing NUL at the end.
  char word[] = "abc";
  if (check_stops_at_end(word, 2, 3) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // The end of each string, on a heap copy of it: after the scan reaches the
  // end, the current token must be the closing NUL and a slice must return
  // NULL.
  if (check_end_after_scan("a", 0) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_end_after_scan("   ", 0) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_end_after_scan("abc", 2) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // The same at a position set past the end: the position is a public field,
  // and a caller can set it anywhere.
  if (check_position_past_the_end("a") == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_position_past_the_end("   ") == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_position_past_the_end("abc") == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  printf("\n");
  // Return exit status.
  return exit_status;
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
 * @param struct string_tokenizer *tokenizer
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
static int check_decoded_value(struct string_tokenizer *tokenizer, const char *snippet, const char *value, const size_t last_position, const char next_token) {
  // The value must match at the tokenizer's position.
  int match_status = st_starts_with(tokenizer, value);
  if (match_status != 1) {
    printf("[Failed] st_starts_with(\"%s\") in %s failed: expected 1, got %d.\n", value, snippet, match_status);
    return EXIT_FAILURE;
  }
  printf("[Passed] st_starts_with(\"%s\") matches in %s.\n", value, snippet);
  // The position must stay on the value's last character.
  if (tokenizer->position != last_position) {
    printf("[Failed] The position after \"%s\" in %s failed: expected %zu, the value's last character, got %zu.\n", value, snippet, last_position, tokenizer->position);
    return EXIT_FAILURE;
  }
  printf("[Passed] The position after \"%s\" in %s stays on the value's last character, index %zu.\n", value, snippet, last_position);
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
static int walk_true_in_object(void) {
  // The snippet. st_create() takes a char *, so the snippet is a mutable
  // array; the walk only reads it.
  char snippet[] = "{\"a\":true}";
  // Create the tokenizer over the snippet. The snippet is on the stack, so
  // the tokenizer does not own it.
  struct string_tokenizer *tokenizer = st_create(snippet);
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
    allocator_free(key);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  printf("[Passed] Walk of {\"a\":true}: the key is 'a'.\n");
  // The caller owns the extracted key: free it.
  allocator_free(key);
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
static int walk_null_and_false_in_array(void) {
  // The snippet. st_create() takes a char *, so the snippet is a mutable
  // array; the walk only reads it.
  char snippet[] = "[null,false]";
  // Create the tokenizer over the snippet. The snippet is on the stack, so
  // the tokenizer does not own it.
  struct string_tokenizer *tokenizer = st_create(snippet);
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

/** {@inheritdoc} */
int run_st_starts_with_unit_tests(void) {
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
 * Check that st_append_double() appends a value in the full precision of a
 * double.
 *
 * The check creates a tokenizer over an empty buffer, appends the value, and
 * checks the appended text two ways: it must be the expected decimal text,
 * and it must read back as the same value through strtod(), the exact round
 * trip. It frees the buffer and destroys the instance before returning.
 *
 * @param const double value
 *   The double value to append.
 * @param const char *expected_text
 *   The decimal text the value must append, for the check and the messages.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the value appends in full precision, otherwise
 *   EXIT_FAILURE.
 */
static int check_appended_double(const double value, const char *expected_text) {
  // Create the tokenizer over an empty buffer wide enough for the text.
  struct string_tokenizer *tokenizer = st_create_empty(APPEND_BUFFER_WIDTH);
  if (tokenizer == NULL) {
    printf("[Failed] st_append_double(%.17g) failed: the tokenizer could not be created.\n", value);
    return EXIT_FAILURE;
  }
  // Append the value: the call must report success.
  int append_status = st_append_double(tokenizer, &value);
  if (append_status != 0) {
    printf("[Failed] st_append_double(%.17g) failed: expected 0, got %d.\n", value, append_status);
    // Free the buffer and destroy the instance before the next case.
    allocator_free(tokenizer->string);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // The appended text must be the value's decimal text, in full precision.
  if (strcmp(tokenizer->string, expected_text) != 0) {
    printf("[Failed] st_append_double(%.17g) failed: expected '%s', got '%s'.\n", value, expected_text, tokenizer->string);
    // Free the buffer and destroy the instance before the next case.
    allocator_free(tokenizer->string);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // The text must read back as the same value: the round trip is exact.
  double read_back_value = strtod(tokenizer->string, NULL);
  if (read_back_value != value) {
    printf("[Failed] st_append_double(%.17g) failed: the text '%s' reads back as %.17g.\n", value, tokenizer->string, read_back_value);
    // Free the buffer and destroy the instance before the next case.
    allocator_free(tokenizer->string);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_append_double(%.17g) is '%s', and reads back exact.\n", value, tokenizer->string);
  // The caller owns the buffer: free it before destroying the instance,
  // because st_destroy() frees the instance only.
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_st_append_double_unit_tests(void) {
  // The double values to append and the text expected from them, row by row:
  // 0.123456789 is the issue's value, which gcvt() cut to "0.123457"; 0.1
  // and 1.0/3.0 need all the digits to read back exact; -123.4561295663786
  // is the st_ldtos() test value, negative; 1234567.0 holds 7 digits, past
  // gcvt()'s 6; DBL_MAX and 5e-324 give 23 characters, and -DBL_MAX gives 24,
  // the longest text of all doubles; and -0.0625 is exact in few digits, which
  // the fix must not change.
  const double double_values[] = {0.123456789, 0.1, 1.0 / 3.0, -123.4561295663786, 1234567.0, DBL_MAX, -DBL_MAX, 5e-324, -0.0625};
  const char *expected_texts[] = {"0.123456789", "0.10000000000000001", "0.33333333333333331", "-123.45612956637861", "1234567", "1.7976931348623157e+308", "-1.7976931348623157e+308", "4.9406564584124654e-324", "-0.0625"};
  // Calculate the number of cases to test.
  int num_tests = sizeof(double_values) / sizeof(double_values[0]);
  // Show friendly message.
  printf("------------------- st_append_double(x) -------------------\n");
  // Test the cases; one failed case does not hide the ones after it.
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < num_tests; i++) {
    if (check_appended_double(double_values[i], expected_texts[i]) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Check whether a created tokenizer has wrong fields.
 *
 * A field is wrong when the instance does not hold the string as given, when
 * the length is not the string's length, 5 for "hello", or when the position
 * and the incremental factor are not their start values, 0.
 *
 * @param const struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance st_create() returned.
 * @param const char *string_value
 *   The string the instance must hold as given.
 *
 * @return int
 *   Returns 1 if a field is wrong, otherwise 0.
 */
static int tokenizer_fields_are_wrong(const struct string_tokenizer *tokenizer, const char *string_value) {
  if (tokenizer->string != string_value || tokenizer->length != 5 || tokenizer->position != 0 || tokenizer->incremental_factor != 0) {
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
int run_st_create_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_create(x) -------------------\n");
  // Keep the exit status of every check.
  int exit_status = EXIT_SUCCESS;
  // The NULL string: the creation must fail cleanly.
  char *null_string = NULL;
  struct string_tokenizer *null_tokenizer = st_create(null_string);
  if (null_tokenizer != NULL) {
    printf("[Failed] st_create(NULL) failed: expected NULL, got an instance.\n");
    st_destroy(null_tokenizer);
    exit_status = EXIT_FAILURE;
  } else {
    // Print success message.
    printf("[Passed] st_create(NULL) is NULL.\n");
  }
  // The empty string: the creation must fail cleanly, because there is
  // nothing to tokenize.
  char empty_string[] = "";
  struct string_tokenizer *empty_tokenizer = st_create(empty_string);
  if (empty_tokenizer != NULL) {
    printf("[Failed] st_create(\"\") failed: expected NULL, got an instance.\n");
    st_destroy(empty_tokenizer);
    exit_status = EXIT_FAILURE;
  } else {
    // Print success message.
    printf("[Passed] st_create(\"\") is NULL.\n");
  }
  // A normal string: the instance must hold the string as given, with the
  // length of the string, the position and the incremental factor at their
  // start values.
  char string_value[] = "hello";
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    printf("[Failed] st_create(\"hello\") failed: the tokenizer could not be created.\n");
    exit_status = EXIT_FAILURE;
  } else if (tokenizer_fields_are_wrong(tokenizer, string_value) != 0) {
    printf("[Failed] st_create(\"hello\") failed: expected the string as given, length 5, position 0 and incremental factor 0; got length %zu, position %zu and incremental factor %zu.\n", tokenizer->length, tokenizer->position, tokenizer->incremental_factor);
    st_destroy(tokenizer);
    exit_status = EXIT_FAILURE;
  } else {
    // Print success message.
    printf("[Passed] st_create(\"hello\") holds the string, length 5, position 0 and incremental factor 0.\n");
    // Destroy the instance; the test string is on the stack, so it is not freed.
    st_destroy(tokenizer);
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/** {@inheritdoc} */
int run_st_destroy_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_destroy(x) -------------------\n");
  // Create an instance over a string the caller owns, and destroy it: the
  // instance must free cleanly, and the caller's string must stay intact.
  char string_value[] = "destroy me";
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    printf("[Failed] st_destroy check: the tokenizer could not be created.\n");
    printf("\n");
    return EXIT_FAILURE;
  }
  // Destroy the instance: it frees the instance only.
  st_destroy(tokenizer);
  // The caller's string must be intact after the destroy.
  if (strcmp(string_value, "destroy me") != 0) {
    printf("[Failed] st_destroy(x) failed: the caller's string changed.\n");
    printf("\n");
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_destroy(x) frees an st_create() instance; the caller's string is intact.\n");
  // Create an instance over a buffer the caller owns after st_create_empty(),
  // free the buffer, and destroy the instance: the instance must free
  // cleanly.
  struct string_tokenizer *empty_tokenizer = st_create_empty(8);
  if (empty_tokenizer == NULL) {
    printf("[Failed] st_destroy check: the empty tokenizer could not be created.\n");
    printf("\n");
    return EXIT_FAILURE;
  }
  // Save the buffer pointer before the destroy, which frees the instance only.
  char *buffer = empty_tokenizer->string;
  st_destroy(empty_tokenizer);
  // The caller owns the buffer: free it.
  allocator_free(buffer);
  // Print success message.
  printf("[Passed] st_destroy(x) frees an st_create_empty() instance too.\n");
  // The leak checks run under Valgrind and LeakSanitizer: a destroy that
  // misses the instance, or frees it twice, fails those runs.
  printf("\n");
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check st_current_token() at one position of one string.
 *
 * The check creates a tokenizer over the string, moves the position to the
 * tested position, reads the current token, and checks it against the
 * expected character.
 *
 * @param char *string_value
 *   The string under test; a mutable array on the caller's stack, which the
 *   read only reads.
 * @param const size_t position
 *   The position the current token must be read at.
 * @param const char expected_token
 *   The character the read must return.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the read holds, otherwise EXIT_FAILURE.
 */
static int check_current_token_case(char *string_value, const size_t position, const char expected_token) {
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    printf("[Failed] st_current_token(\"%s\") failed: the tokenizer could not be created.\n", string_value);
    return EXIT_FAILURE;
  }
  // Move the position to the tested position.
  tokenizer->position = position;
  // Read the current token.
  char current_token = st_current_token(tokenizer);
  if (current_token != expected_token) {
    printf("[Failed] st_current_token(\"%s\") at position %zu failed: expected code %d, got code %d.\n", string_value, position, (int)expected_token, (int)current_token);
    // Destroy the tokenizer; the test string is on the stack, so it is not freed.
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_current_token(\"%s\") at position %zu is '%c' (code %d).\n", string_value, position, current_token, (int)current_token);
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check st_current_token() after st_next_token() has stepped once.
 *
 * The check creates a tokenizer over the string, steps to the next token,
 * and checks that the current token is the expected character: the scan
 * steps over the whitespace, the characters at most 32, so the space
 * between the letters is skipped and a run of spaces is skipped whole,
 * while the comma of "a,b" would stop the scan where it sits.
 *
 * @param char *string_value
 *   The string under test; a mutable array on the caller's stack, which the
 *   scan only reads.
 * @param const char expected_token
 *   The character the scan must stop on.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the token holds, otherwise EXIT_FAILURE.
 */
static int check_current_token_after_next_token(char *string_value, const char expected_token) {
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    printf("[Failed] st_current_token after st_next_token(\"%s\"): the tokenizer could not be created.\n", string_value);
    return EXIT_FAILURE;
  }
  // Step to the next token.
  st_next_token(tokenizer);
  // Read the current token.
  char stepped_token = st_current_token(tokenizer);
  if (stepped_token != expected_token) {
    printf("[Failed] st_current_token after st_next_token(\"%s\") failed: expected '%c', got '%c'.\n", string_value, expected_token, stepped_token);
    // Destroy the tokenizer; the test string is on the stack, so it is not freed.
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_current_token after st_next_token(\"%s\") is '%c'.\n", string_value, expected_token);
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_st_current_token_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_current_token(x) -------------------\n");
  // The strings, the positions and the characters expected from them, row by
  // row: every position is on the string or on its closing NUL, where the
  // read stays inside the buffer. The read one past the end is not a case:
  // the scan of st_next_token() stops there, and reading it would run past
  // the buffer.
  char string_values[][4] = {"a,b", "a,b", "a,b", "ab"};
  const size_t positions[] = {0, 1, 2, 2};
  const char expected_tokens[] = {'a', ',', 'b', '\0'};
  // Calculate the number of cases to test.
  int num_tests = sizeof(string_values) / sizeof(string_values[0]);
  // Test the cases.
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < num_tests; i++) {
    char *string_value = string_values[i];
    const size_t position = positions[i];
    const char expected_token = expected_tokens[i];
    if (check_current_token_case(string_value, position, expected_token) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  // After st_next_token(), the current token is the character the scan
  // stops on: the scan steps over the whitespace at most 32, so the space
  // between the letters is skipped, and the comma of "a,b" would stop the
  // scan where it sits.
  char stepped_string[] = "a b";
  if (check_current_token_after_next_token(stepped_string, 'b') == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // A string of two spaces and a letter: the scan skips both spaces and
  // stops on the letter.
  char spaces_string[] = "  x";
  if (check_current_token_after_next_token(spaces_string, 'x') == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Extracts the substring of one string, and checks the result and the position.
 *
 * @param char *string_value
 *   The string to tokenize.
 * @param char start_delim
 *   The character the substring starts after.
 * @param char end_delim
 *   The character the substring ends before.
 * @param const char *expected_value
 *   The expected substring, or NULL when the string has no start delimiter there.
 * @param size_t expected_position
 *   The expected position after the extraction.
 *
 * @return int
 *   EXIT_SUCCESS if the case passes, otherwise EXIT_FAILURE.
 */
static int check_st_sub_string(char *string_value, char start_delim, char end_delim, const char *expected_value, size_t expected_position) {
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    printf("[Failed] st_sub_string(\"%s\", '%c', '%c') failed: the tokenizer could not be created.\n", string_value, start_delim, end_delim);
    return EXIT_FAILURE;
  }
  // Extract the sub string.
  char *sub_string = st_sub_string(tokenizer, start_delim, end_delim);
  // Check the extraction against the expected value.
  if (expected_value == NULL) {
    // The string does not start with the start delimiter: the extraction
    // must return NULL, and the position must not move.
    if (sub_string != NULL || tokenizer->position != 0) {
      printf("[Failed] st_sub_string(\"%s\", '%c', '%c') failed: expected NULL and position 0, got '%s' and position %zu.\n", string_value, start_delim, end_delim, (sub_string != NULL) ? sub_string : "NULL", tokenizer->position);
      if (sub_string != NULL) {
        allocator_free(sub_string);
      }
      st_destroy(tokenizer);
      return EXIT_FAILURE;
    }
    // Print success message.
    printf("[Passed] st_sub_string(\"%s\", '%c', '%c') is NULL, position 0.\n", string_value, start_delim, end_delim);
    // Destroy the tokenizer; the test string is on the stack, so it is not freed.
    st_destroy(tokenizer);
    return EXIT_SUCCESS;
  }
  if (sub_string == NULL || strcmp(sub_string, expected_value) != 0 || tokenizer->position != expected_position) {
    printf("[Failed] st_sub_string(\"%s\", '%c', '%c') failed: expected '%s' at position %zu, got '%s' at position %zu.\n", string_value, start_delim, end_delim, expected_value, expected_position, (sub_string != NULL) ? sub_string : "NULL", tokenizer->position);
    if (sub_string != NULL) {
      allocator_free(sub_string);
    }
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_sub_string(\"%s\", '%c', '%c') is '%s', position %zu.\n", string_value, start_delim, end_delim, sub_string, tokenizer->position);
  // Free the extracted sub string; the caller owns it.
  allocator_free(sub_string);
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  return EXIT_SUCCESS;
}

/**
 * Check that st_sub_string() finds nothing at the end of the text or past it.
 *
 * The array holds a key between quotes after the text's closing NUL. A read
 * past the text finds it, so the check fails without a sanitizer too.
 *
 * @param const size_t position
 *   The position to start from: the text's length, or more.
 * @param const char start_delim
 *   The character the substring starts after.
 * @param const char end_delim
 *   The end delimiter to give it.
 *
 * @return int
 *   EXIT_SUCCESS if the case passes, otherwise EXIT_FAILURE.
 */
static int check_sub_string_past_the_end(const size_t position, const char start_delim, const char end_delim) {
  // The tokenizer knows the text ab" only, of length 3.
  char characters[] = {'a', 'b', '"', '\0', '"', 'k', 'e', 'y', '"', '\0'};
  struct string_tokenizer *tokenizer = st_create(characters);
  if (tokenizer == NULL) {
    printf("[Failed] st_sub_string() past the end failed: the tokenizer could not be created.\n");
    return EXIT_FAILURE;
  }
  tokenizer->position = position;
  char *sub_string = st_sub_string(tokenizer, start_delim, end_delim);
  // Save the position the extraction left; the destroy below frees it.
  size_t final_position = tokenizer->position;
  st_destroy(tokenizer);
  // There is nothing to extract, and the position must not move.
  if (sub_string != NULL || final_position != position) {
    printf("[Failed] st_sub_string() with the delimiters %d and %d at position %zu of 3: expected NULL and position %zu, got '%s' and position %zu.\n", start_delim, end_delim, position, position, (sub_string != NULL) ? sub_string : "NULL", final_position);
    allocator_free(sub_string);
    return EXIT_FAILURE;
  }
  printf("[Passed] st_sub_string() with the delimiters %d and %d at position %zu of 3 is NULL, position %zu.\n", start_delim, end_delim, position, final_position);
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_st_sub_string_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_sub_string(x) -------------------\n");
  // The strings, the delimiters, the expected results and the positions
  // expected after them, row by row:
  // - "\"key\"" is a key between matching double quotes: the extraction
  //   returns the key, and the position stays on the closing quote;
  // - "(key)" uses two different delimiters;
  // - "\"\"" holds an empty substring;
  // - "\"" and "\"abc" hold no end delimiter: the extraction returns NULL, and
  //   the position does not move;
  // - "\"abc" with the closing NUL as its end delimiter gives the rest;
  // - "abc" does not start with the start delimiter: the extraction returns
  //   NULL, and the position does not move.
  char string_values[][8] = {"\"key\"", "(key)", "\"\"", "\"", "\"abc", "\"abc", "abc"};
  const char start_delimiters[] = {'"', '(', '"', '"', '"', '"', '"'};
  const char end_delimiters[] = {'"', ')', '"', '"', '"', '\0', '"'};
  const char *expected_values[] = {"key", "key", "", NULL, NULL, "abc", NULL};
  const size_t expected_positions[] = {4, 4, 1, 0, 0, 4, 0};
  // Calculate the number of cases to test.
  int num_tests = sizeof(string_values) / sizeof(string_values[0]);
  // Test the cases.
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < num_tests; i++) {
    char *string_value = string_values[i];
    const char start_delim = start_delimiters[i];
    const char end_delim = end_delimiters[i];
    const char *expected_value = expected_values[i];
    const size_t expected_position = expected_positions[i];
    if (check_st_sub_string(string_value, start_delim, end_delim, expected_value, expected_position) != EXIT_SUCCESS) {
      exit_status = EXIT_FAILURE;
    }
  }
  // Test the end of the text and a position past it. The closing NUL is no
  // start delimiter, although it is the character that stands there.
  const size_t end_positions[] = {3, 4, 4, 3};
  const char end_start_delimiters[] = {'\0', '"', '\0', '\0'};
  const char end_end_delimiters[] = {'"', '"', '"', '\0'};
  const size_t end_count = sizeof(end_positions) / sizeof(end_positions[0]);
  for (size_t i = 0; i < end_count; i++) {
    if (check_sub_string_past_the_end(end_positions[i], end_start_delimiters[i], end_end_delimiters[i]) != EXIT_SUCCESS) {
      exit_status = EXIT_FAILURE;
    }
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Check st_slice_string() for one case of the test table.
 *
 * The check creates a tokenizer over the string, moves the position to the
 * tested start position, extracts the slice, and checks the slice and the
 * position against the expected values: a NULL expectation must return NULL
 * with the position unmoved, and a value expectation must return the value
 * with the position at its expected end.
 *
 * @param char *string_value
 *   The string under test; a mutable array on the caller's stack, which the
 *   slice only reads.
 * @param const size_t start_position
 *   The position the slice starts from.
 * @param const int length
 *   The requested slice length.
 * @param const char *expected_value
 *   The slice text the extraction must return, or NULL when it must return
 *   NULL.
 * @param const size_t expected_position
 *   The position the extraction must leave, for a value expectation.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the slice holds, otherwise EXIT_FAILURE.
 */
static int check_slice_string_case(char *string_value, const size_t start_position, const int length, const char *expected_value, const size_t expected_position) {
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    printf("[Failed] st_slice_string(\"%s\", %d) failed: the tokenizer could not be created.\n", string_value, length);
    return EXIT_FAILURE;
  }
  // Move the position to the tested start position.
  tokenizer->position = start_position;
  // Extract the slice.
  char *slice = st_slice_string(tokenizer, length);
  // Check the slice against the expected value.
  if (expected_value == NULL) {
    // The slice must return NULL, and the position must not move.
    if (slice != NULL || tokenizer->position != start_position) {
      printf("[Failed] st_slice_string(\"%s\", %d) from %zu failed: expected NULL and position %zu, got '%s' and position %zu.\n", string_value, length, start_position, start_position, (slice != NULL) ? slice : "NULL", tokenizer->position);
      if (slice != NULL) {
        allocator_free(slice);
      }
      st_destroy(tokenizer);
      return EXIT_FAILURE;
    }
    // Print success message.
    printf("[Passed] st_slice_string(\"%s\", %d) from %zu is NULL, position %zu.\n", string_value, length, start_position, start_position);
    // Destroy the tokenizer; the test string is on the stack, so it is not freed.
    st_destroy(tokenizer);
    return EXIT_SUCCESS;
  }
  if (slice == NULL || strcmp(slice, expected_value) != 0 || tokenizer->position != expected_position) {
    printf("[Failed] st_slice_string(\"%s\", %d) from %zu failed: expected '%s' at position %zu, got '%s' at position %zu.\n", string_value, length, start_position, expected_value, expected_position, (slice != NULL) ? slice : "NULL", tokenizer->position);
    if (slice != NULL) {
      allocator_free(slice);
    }
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_slice_string(\"%s\", %d) from %zu is '%s', position %zu.\n", string_value, length, start_position, slice, tokenizer->position);
  // Free the extracted slice; the caller owns it.
  allocator_free(slice);
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_st_slice_string_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_slice_string(x) -------------------\n");
  // The strings, the start positions, the lengths, the expected results and
  // the positions expected after them, row by row:
  // - length 0 at the start and at the end: the slice is empty, and the
  //   position does not move;
  // - length 2 and length 3 at the start: the first characters, and the
  //   position moves to the slice's end;
  // - the whole string at the start: the last character is inside the
  //   buffer, and the position lands on the closing NUL;
  // - one character at the end: nothing remains, and the slice must return
  //   NULL with the position unchanged;
  // - one past the remaining characters: the slice must return NULL, and
  //   the position must not move;
  // - a negative length: the slice must return NULL, and the position must
  //   not move.
  char string_values[][7] = {"abcdef", "abcdef", "abcdef", "abcdef", "abcdef", "abcdef", "abcdef"};
  const size_t start_positions[] = {0, 0, 0, 0, 6, 6, 0};
  const int lengths[] = {0, 2, 3, 6, 0, 1, -1};
  const char *expected_values[] = {"", "ab", "abc", "abcdef", "", NULL, NULL};
  const size_t expected_positions[] = {0, 2, 3, 6, 6, 6, 0};
  // Calculate the number of cases to test.
  int num_tests = sizeof(string_values) / sizeof(string_values[0]);
  // Test the cases.
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < num_tests; i++) {
    char *string_value = string_values[i];
    const size_t start_position = start_positions[i];
    const int length = lengths[i];
    const char *expected_value = expected_values[i];
    const size_t expected_position = expected_positions[i];
    if (check_slice_string_case(string_value, start_position, length, expected_value, expected_position) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/** {@inheritdoc} */
int run_st_extract_double_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_extract_double(x) -------------------\n");
  // The strings and the values expected from them, row by row:
  // - "12.5," and "12.5" keep the decimal point, with and without the
  //   delimiter that stops the scan;
  // - "-7," and "-7" keep the sign, with and without the delimiter;
  // - "1e3," and "1e5" keep the exponent, which the conversion reads as
  //   1000 and 100000;
  // - "2E-3" keeps a negative exponent in the uppercase form;
  // - "0," and ".5," are the boundary forms of a number, and ".5" keeps
  //   the point form at the string's end;
  // - "12.," is a malformed run that is still one number: the point with
  //   no decimals reads as 12 through the conversion the function uses;
  // - "-", "+", "-," and "e5" are runs that hold no number at all: the
  //   extraction returns NULL;
  // - "1.2.3" and "1-2" are runs with a point or a sign in the middle: the
  //   conversion stops before the run's end, and the extraction returns
  //   NULL;
  // - "1e" and "1e+" are incomplete exponents: the conversion stops before
  //   the run's end, and the extraction returns NULL;
  // - "1e999" overflows a double: the extraction returns NULL;
  // - "abc," holds no numeric characters: the extraction returns NULL.
  char string_values[][6] = {"12.5,", "-7,", "-7", "1e3,", "1e5", "2E-3", "0,", ".5,", ".5", "12.,", "-", "+", "-,", "e5", "1.2.3", "1-2", "1e", "1e+", "1e999", "abc,", "12.5"};
  const double expected_values[] = {12.5, -7.0, -7.0, 1000.0, 100000.0, 0.002, 0.0, 0.5, 0.5, 12.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 12.5};
  // Whether the string holds a numeric run and the extraction returns a
  // value: the rows whose run is not one number, or that overflow a double,
  // return NULL.
  const int value_flags[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
  // Calculate the number of cases to test.
  int num_tests = sizeof(string_values) / sizeof(string_values[0]);
  // Test the cases.
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < num_tests; i++) {
    char *string_value = string_values[i];
    const double expected_value = expected_values[i];
    const int value_flag = value_flags[i];
    // Create the tokenizer over the test string.
    struct string_tokenizer *tokenizer = st_create(string_value);
    if (tokenizer == NULL) {
      printf("[Failed] st_extract_double(\"%s\") failed: the tokenizer could not be created.\n", string_value);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Extract the double value.
    double *value = st_extract_double(tokenizer);
    // Check the extraction against the expected value.
    if (value_flag == 0) {
      // The string holds no numbers: the extraction must return NULL.
      if (value != NULL) {
        printf("[Failed] st_extract_double(\"%s\") failed: expected NULL, got %g.\n", string_value, *value);
        allocator_free(value);
        st_destroy(tokenizer);
        exit_status = EXIT_FAILURE;
        continue;
      }
      // Print success message.
      printf("[Passed] st_extract_double(\"%s\") is NULL.\n", string_value);
      // Destroy the tokenizer; the test string is on the stack, so it is not freed.
      st_destroy(tokenizer);
      continue;
    }
    if (value == NULL) {
      printf("[Failed] st_extract_double(\"%s\") failed: expected %g, got NULL.\n", string_value, expected_value);
      st_destroy(tokenizer);
      exit_status = EXIT_FAILURE;
      continue;
    }
    if (*value != expected_value) {
      printf("[Failed] st_extract_double(\"%s\") failed: expected %g, got %g.\n", string_value, expected_value, *value);
      allocator_free(value);
      st_destroy(tokenizer);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Print success message.
    printf("[Passed] st_extract_double(\"%s\") is %g.\n", string_value, *value);
    // Free the extracted value; the caller owns it.
    allocator_free(value);
    // Destroy the tokenizer; the test string is on the stack, so it is not freed.
    st_destroy(tokenizer);
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Check st_extract_boolean() for one case of the test table.
 *
 * The check creates a tokenizer over the string, extracts the boolean value
 * with the needle and the int value, and checks the extraction against the
 * expected match: a case that must not match returns NULL with the position
 * unmoved, and a case that must match returns the int value at the expected
 * position.
 *
 * @param char *string_value
 *   The string under test; a mutable array on the caller's stack, which the
 *   extraction only reads.
 * @param const char *needle
 *   The string the extraction must match.
 * @param const int int_value
 *   The int value the extraction must return on a match.
 * @param const int match_flag
 *   Whether the case must match: 1 returns the value, 0 returns NULL.
 * @param const int expected_value
 *   The value the extraction must return on a match.
 * @param const size_t expected_position
 *   The position the extraction must leave on a match.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the extraction holds, otherwise EXIT_FAILURE.
 */
static int check_extract_boolean_case(char *string_value, const char *needle, const int int_value, const int match_flag, const int expected_value, const size_t expected_position) {
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    printf("[Failed] st_extract_boolean(\"%s\", \"%s\") failed: the tokenizer could not be created.\n", string_value, needle);
    return EXIT_FAILURE;
  }
  // Extract the boolean value.
  int *value = st_extract_boolean(tokenizer, needle, int_value);
  // Check the extraction against the expected match.
  if (match_flag == 0) {
    // No match: the extraction must return NULL, and the position must
    // not move.
    if (value != NULL || tokenizer->position != 0) {
      printf("[Failed] st_extract_boolean(\"%s\", \"%s\") failed: expected NULL and position 0, got position %zu.\n", string_value, needle, tokenizer->position);
      if (value != NULL) {
        allocator_free(value);
      }
      st_destroy(tokenizer);
      return EXIT_FAILURE;
    }
    // Print success message.
    printf("[Passed] st_extract_boolean(\"%s\", \"%s\") is NULL, position 0.\n", string_value, needle);
    // Destroy the tokenizer; the test string is on the stack, so it is not freed.
    st_destroy(tokenizer);
    return EXIT_SUCCESS;
  }
  if (value == NULL) {
    printf("[Failed] st_extract_boolean(\"%s\", \"%s\") failed: expected %d at position %zu, got NULL.\n", string_value, needle, expected_value, expected_position);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  if (*value != expected_value || tokenizer->position != expected_position) {
    printf("[Failed] st_extract_boolean(\"%s\", \"%s\") failed: expected %d at position %zu, got %d at position %zu.\n", string_value, needle, expected_value, expected_position, *value, tokenizer->position);
    allocator_free(value);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_extract_boolean(\"%s\", \"%s\") is %d, position %zu.\n", string_value, needle, *value, tokenizer->position);
  // Free the extracted value; the caller owns it.
  allocator_free(value);
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_st_extract_boolean_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_extract_boolean(x) -------------------\n");
  // The strings, the needles, the int values, the expected matches and the
  // positions and values expected from them, row by row:
  // - "true," with "true" matches, and the position stays on the value's
  //   last character;
  // - "false," with "true" does not match: the extraction returns NULL, and
  //   the position does not move;
  // - "true" with "true" matches at the string's end;
  // - "ab," with "true" holds a needle longer than the string: no match;
  // - "true," with the empty needle matches without moving the position,
  //   as st_starts_with() promises;
  // - "TRUE," with "true" does not match: the match is bytewise;
  // - "false," with "false" extracts the value 0.
  char string_values[][7] = {"true,", "false,", "true", "ab,", "true,", "TRUE,", "false,"};
  const char *needles[] = {"true", "true", "true", "true", "", "true", "false"};
  const int int_values[] = {1, 1, 1, 1, 7, 1, 0};
  const int match_flags[] = {1, 0, 1, 0, 1, 0, 1};
  const int expected_values[] = {1, 0, 1, 0, 7, 0, 0};
  const size_t expected_positions[] = {3, 0, 3, 0, 0, 0, 4};
  // Calculate the number of cases to test.
  int num_tests = sizeof(string_values) / sizeof(string_values[0]);
  // Test the cases.
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < num_tests; i++) {
    char *string_value = string_values[i];
    const char *needle = needles[i];
    const int int_value = int_values[i];
    const int match_flag = match_flags[i];
    const int expected_value = expected_values[i];
    const size_t expected_position = expected_positions[i];
    if (check_extract_boolean_case(string_value, needle, int_value, match_flag, expected_value, expected_position) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Check one expansion step and print the result.
 *
 * The check calls st_expand_string() with the requested size and checks
 * that the call reports success and that the buffer holds the expected
 * length afterwards.
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance whose buffer grows.
 * @param const size_t expand_size
 *   The size the step requests.
 * @param const size_t expected_length
 *   The buffer length the step must leave.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the step holds, otherwise EXIT_FAILURE.
 */
static int check_expand_step(struct string_tokenizer *tokenizer, const size_t expand_size, const size_t expected_length) {
  // Run the expansion step.
  int expand_status = st_expand_string(tokenizer, expand_size);
  if (expand_status != 0 || tokenizer->length != expected_length) {
    printf("[Failed] st_expand_string(%zu) failed: expected 0 and length %zu, got %d and length %zu.\n", expand_size, expected_length, expand_status, tokenizer->length);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_expand_string(%zu) returns 0, length %zu.\n", expand_size, tokenizer->length);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Walk one tokenizer through the expansion steps, as the JSON encoder's
 * buffer grows.
 *
 * The steps check the room rule at the start and past the position, the
 * growth at and past the buffer's end, the content the growth keeps, and a
 * position past the start counting towards the room the size needs.
 *
 * @return int
 *   Returns EXIT_SUCCESS if every step holds, otherwise EXIT_FAILURE.
 */
static int check_expand_string_sequence(void) {
  // Create the tokenizer over an empty buffer of size 4: the length is 4,
  // the incremental factor is 4, and the buffer holds four spaces and the
  // closing NUL.
  struct string_tokenizer *tokenizer = st_create_empty(4);
  if (tokenizer == NULL) {
    printf("[Failed] st_expand_string sequence: the tokenizer could not be created.\n");
    return EXIT_FAILURE;
  }
  // The size below the buffer fits at the start: 0 + 3 < 4, so the buffer
  // stays as it is.
  int step_status = check_expand_step(tokenizer, 3, 4);
  // The empty size always fits.
  if (step_status == EXIT_SUCCESS) {
    step_status = check_expand_step(tokenizer, 0, 4);
  }
  // The size at the buffer's end needs a growth: 0 + 4 < 4 does not hold,
  // and the new length is 4 + max(4, 4) = 8.
  if (step_status == EXIT_SUCCESS) {
    step_status = check_expand_step(tokenizer, 4, 8);
  }
  // The growth must keep the content: four spaces and the closing NUL. The
  // bytes past the NUL are not read: realloc may leave them uninitialized.
  if (step_status == EXIT_SUCCESS) {
    int content_ok = 1;
    for (size_t i = 0; i < 4; i++) {
      if (tokenizer->string[i] != ' ') {
        content_ok = 0;
      }
    }
    if (tokenizer->string[4] != '\0') {
      content_ok = 0;
    }
    if (content_ok == 0) {
      printf("[Failed] st_expand_string sequence failed: the growth did not keep '    \\0'.\n");
      step_status = EXIT_FAILURE;
    } else {
      printf("[Passed] The growth kept the buffer's content.\n");
    }
  }
  // A position past the start counts towards the room the size needs:
  // 4 + 3 < 8 still fits, so the buffer stays at length 8.
  if (step_status == EXIT_SUCCESS) {
    // Move the position to the middle of the buffer.
    tokenizer->position = 4;
    step_status = check_expand_step(tokenizer, 3, 8);
  }
  // At the middle, the size at the buffer's end needs a growth: 4 + 4 < 8
  // does not hold, and the new length is 8 + max(4, 4) = 12.
  if (step_status == EXIT_SUCCESS) {
    step_status = check_expand_step(tokenizer, 4, 12);
  }
  // Free the buffer and destroy the instance: the caller owns the buffer,
  // and st_destroy() frees the instance only.
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
  // Return the step status.
  return step_status;
}

/** {@inheritdoc} */
int run_st_expand_string_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_expand_string(x) -------------------\n");
  // Walk the steps; the walk stops at its first failed step, because the
  // steps after it assume the result of this one.
  int exit_status = check_expand_string_sequence();
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Check whether an append holds the expected result.
 *
 * The append holds the expected result when it reported success, the buffer
 * holds the expected content, the position is the expected one, and the
 * buffer is closed with the NUL at that position.
 *
 * @param const struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance whose buffer holds the appended text.
 * @param const int append_status
 *   The status the append call reported.
 * @param const char *expected_content
 *   The buffer content the append must leave.
 * @param const size_t expected_position
 *   The position the append must leave, where the buffer's closing NUL sits.
 *
 * @return int
 *   Returns 1 if the append holds the expected result, otherwise 0.
 */
static int append_holds_expected_result(const struct string_tokenizer *tokenizer, const int append_status, const char *expected_content, const size_t expected_position) {
  if (append_status == 0 && strcmp(tokenizer->string, expected_content) == 0 && tokenizer->position == expected_position && tokenizer->string[expected_position] == '\0') {
    return 1;
  }
  return 0;
}

/**
 * Check st_append_string() for one case of the test table.
 *
 * The check creates a tokenizer over an empty buffer of the tested size,
 * appends the string, and checks the append with append_holds_expected_result().
 *
 * @param const size_t buffer_size
 *   The size of the empty buffer to append into.
 * @param const char *string_value
 *   The string to append.
 * @param const char *expected_content
 *   The buffer content the append must leave.
 * @param const size_t expected_position
 *   The position the append must leave.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the append holds, otherwise EXIT_FAILURE.
 */
static int check_append_string_case(const size_t buffer_size, const char *string_value, const char *expected_content, const size_t expected_position) {
  // Create the tokenizer over an empty buffer of the test size.
  struct string_tokenizer *tokenizer = st_create_empty(buffer_size);
  if (tokenizer == NULL) {
    printf("[Failed] st_append_string(\"%s\") failed: the tokenizer could not be created.\n", string_value);
    return EXIT_FAILURE;
  }
  // Append the string.
  int append_status = st_append_string(tokenizer, string_value);
  if (append_holds_expected_result(tokenizer, append_status, expected_content, expected_position) == 0) {
    printf("[Failed] st_append_string(\"%s\") failed: expected 0, '%s' at position %zu, got %d, '%s' at position %zu.\n", string_value, expected_content, expected_position, append_status, tokenizer->string, tokenizer->position);
    // Free the buffer and destroy the instance before the next case.
    allocator_free(tokenizer->string);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_append_string(\"%s\") is '%s', position %zu.\n", string_value, tokenizer->string, tokenizer->position);
  // Free the buffer and destroy the instance: the caller owns the buffer,
  // and st_destroy() frees the instance only.
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check a sequence of appends on one tokenizer.
 *
 * The buffer grows twice, and every append keeps the text appended before
 * it: the three appends leave "abcdefghij" at position 10.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the sequence holds, otherwise EXIT_FAILURE.
 */
static int check_append_string_sequence(void) {
  // Create the tokenizer over an empty buffer of size 4.
  struct string_tokenizer *tokenizer = st_create_empty(4);
  if (tokenizer == NULL) {
    printf("[Failed] st_append_string sequence: the tokenizer could not be created.\n");
    return EXIT_FAILURE;
  }
  // The first append fits the buffer of size 4.
  int append_status = st_append_string(tokenizer, "abc");
  if (append_status == 0) {
    append_status = st_append_string(tokenizer, "de");
  }
  if (append_status == 0) {
    // The second append grows the buffer: 3 + 2 < 4 does not hold, and the
    // new length is 4 + max(2, 4) = 8. The third grows it again: 5 + 5 < 8
    // does not hold, and the new length is 8 + max(5, 4) = 13.
    append_status = st_append_string(tokenizer, "fghij");
  }
  if (append_holds_expected_result(tokenizer, append_status, "abcdefghij", 10) == 0) {
    printf("[Failed] st_append_string sequence failed: expected 0, 'abcdefghij' at position 10, got %d, '%s' at position %zu.\n", append_status, tokenizer->string, tokenizer->position);
    // Free the buffer and destroy the instance: the caller owns the buffer,
    // and st_destroy() frees the instance only.
    allocator_free(tokenizer->string);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] The sequence of appends is 'abcdefghij', position 10.\n");
  // Free the buffer and destroy the instance: the caller owns the buffer,
  // and st_destroy() frees the instance only.
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_st_append_string_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_append_string(x) -------------------\n");
  // The buffer sizes, the strings, the contents and the positions expected
  // after them, row by row:
  // - "ab" fits the buffer of size 4: no growth;
  // - the empty string fits everywhere: it closes the buffer at the
  //   position;
  // - "abcdefgh" is longer than the buffer: the growth adds max(8, 4) = 8,
  //   so the length becomes 12;
  // - "x" fits the buffer of size 2: no growth.
  size_t buffer_sizes[] = {4, 4, 4, 2};
  char string_values[][9] = {"ab", "", "abcdefgh", "x"};
  const char *expected_contents[] = {"ab", "", "abcdefgh", "x"};
  const size_t expected_positions[] = {2, 0, 8, 1};
  // Calculate the number of cases to test.
  int num_tests = sizeof(buffer_sizes) / sizeof(buffer_sizes[0]);
  // Test the cases.
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < num_tests; i++) {
    const size_t buffer_size = buffer_sizes[i];
    char *string_value = string_values[i];
    const char *expected_content = expected_contents[i];
    const size_t expected_position = expected_positions[i];
    if (check_append_string_case(buffer_size, string_value, expected_content, expected_position) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  // A sequence of appends on one tokenizer: the buffer grows twice, and
  // every append keeps the text appended before it.
  if (check_append_string_sequence() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Check st_append_quoted_string() for one case of the test table.
 *
 * The check creates a tokenizer over an empty buffer of the tested size,
 * appends the quoted string, and checks the append with
 * append_holds_expected_result().
 *
 * @param const size_t buffer_size
 *   The size of the empty buffer to append into.
 * @param const char *string_value
 *   The string to append.
 * @param const char *expected_content
 *   The buffer content the append must leave.
 * @param const size_t expected_position
 *   The position the append must leave.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the append holds, otherwise EXIT_FAILURE.
 */
static int check_append_quoted_string_case(const size_t buffer_size, const char *string_value, const char *expected_content, const size_t expected_position) {
  // Create the tokenizer over an empty buffer of the test size.
  struct string_tokenizer *tokenizer = st_create_empty(buffer_size);
  if (tokenizer == NULL) {
    printf("[Failed] st_append_quoted_string(\"%s\") failed: the tokenizer could not be created.\n", string_value);
    return EXIT_FAILURE;
  }
  // Append the quoted string.
  int append_status = st_append_quoted_string(tokenizer, string_value);
  if (append_holds_expected_result(tokenizer, append_status, expected_content, expected_position) == 0) {
    printf("[Failed] st_append_quoted_string(\"%s\") failed: expected 0, '%s' at position %zu, got %d, '%s' at position %zu.\n", string_value, expected_content, expected_position, append_status, tokenizer->string, tokenizer->position);
    // Free the buffer and destroy the instance before the next case.
    allocator_free(tokenizer->string);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_append_quoted_string(\"%s\") is '%s', position %zu.\n", string_value, tokenizer->string, tokenizer->position);
  // Free the buffer and destroy the instance: the caller owns the buffer,
  // and st_destroy() frees the instance only.
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check st_append_quoted_string() when the quoted string is longer than
 * the buffer.
 *
 * The growth adds max(5, 4) = 5 to the length of 4, so the length becomes
 * 9, and the quotes append in full.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the growth holds, otherwise EXIT_FAILURE.
 */
static int check_append_quoted_string_growth(void) {
  // Create the tokenizer over an empty buffer of size 4.
  struct string_tokenizer *tokenizer = st_create_empty(4);
  if (tokenizer == NULL) {
    printf("[Failed] st_append_quoted_string growth: the tokenizer could not be created.\n");
    return EXIT_FAILURE;
  }
  // Append the quoted string.
  int append_status = st_append_quoted_string(tokenizer, "hello");
  if (append_holds_expected_result(tokenizer, append_status, "\"hello\"", 7) == 0) {
    printf("[Failed] st_append_quoted_string growth failed: expected 0, '\"hello\"' at position 7, got %d, '%s' at position %zu.\n", append_status, tokenizer->string, tokenizer->position);
    // Free the buffer and destroy the instance: the caller owns the buffer,
    // and st_destroy() frees the instance only.
    allocator_free(tokenizer->string);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] The quoted string longer than the buffer is '\"hello\"', position 7.\n");
  // Free the buffer and destroy the instance: the caller owns the buffer,
  // and st_destroy() frees the instance only.
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_st_append_quoted_string_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_append_quoted_string(x) -------------------\n");
  // The buffer sizes, the strings, the contents and the positions expected
  // after them, row by row:
  // - "hi" becomes the quoted string of four characters;
  // - the empty string becomes two quotes;
  // - "a" fits the buffer of size 4: no growth.
  size_t buffer_sizes[] = {8, 8, 4};
  char string_values[][5] = {"hi", "", "a"};
  const char *expected_contents[] = {"\"hi\"", "\"\"", "\"a\""};
  const size_t expected_positions[] = {4, 2, 3};
  // Calculate the number of cases to test.
  int num_tests = sizeof(buffer_sizes) / sizeof(buffer_sizes[0]);
  // Test the cases.
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < num_tests; i++) {
    const size_t buffer_size = buffer_sizes[i];
    char *string_value = string_values[i];
    const char *expected_content = expected_contents[i];
    const size_t expected_position = expected_positions[i];
    if (check_append_quoted_string_case(buffer_size, string_value, expected_content, expected_position) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  // A quoted string longer than the buffer: the growth adds max(5, 4) = 5
  // to the length of 4, so the length becomes 9, and the quotes append in
  // full.
  if (check_append_quoted_string_growth() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * The random input settings: the number of random strings one run walks
 * through the tokenizer, the longest random string, and the longest random
 * needle. They are run-size choices, not derived from the code.
 */
#define RANDOM_STRING_COUNT 256
#define RANDOM_STRING_MAX_LENGTH 40
#define RANDOM_NEEDLE_MAX_LENGTH 8
/**
 * The random alphabet: the printable ASCII characters, from ' ' (32) to
 * '~' (126). Printable-only keeps the expected values independent of the
 * platform's signed-char behaviour; the control characters, the NUL and the
 * bytes above 126 are covered by the malformed-input cases above.
 */
#define RANDOM_FIRST_CHARACTER 32
#define RANDOM_CHARACTER_COUNT 95

/**
 * The seed of the random run: the seed is fixed, and the failure lines
 * print it, so the same run always walks the same random strings and a
 * failed case replays from the seed on every platform and every run.
 */
#define RANDOM_SEED 1ULL
/**
 * The random state of the linear congruential generator below: it starts at
 * the fixed seed.
 */
static unsigned long long random_state = RANDOM_SEED;

/**
 * Advance the random state and return the next random value.
 *
 * A linear congruential generator with Knuth's 64-bit constants:
 * state = state * 6364136223846793005 + 1442695040888963407, modulo 2^64.
 * The unsigned arithmetic wraps by definition, so the run is deterministic
 * on every platform.
 *
 * @return unsigned long long
 *   The next random value.
 */
static unsigned long long next_random_value(void) {
  // Knuth's 64-bit LCG constants.
  const unsigned long long multiplier = 6364136223846793005ULL;
  const unsigned long long increment = 1442695040888963407ULL;
  // Scale the state by the multiplier.
  unsigned long long scaled_state = random_state * multiplier;
  // Advance the state by the increment.
  random_state = scaled_state + increment;
  // Return the new state as the random value.
  return random_state;
}

/**
 * Return a random value below the given limit.
 *
 * @param const size_t upper_exclusive
 *   The limit: the value is in [0, upper_exclusive). upper_exclusive must
 *   be greater than 0.
 *
 * @return size_t
 *   The random value.
 */
static size_t next_random_below(const size_t upper_exclusive) {
  // The random value modulo the limit; the bias of the modulo is irrelevant
  // for the test.
  size_t random_value = (size_t)(next_random_value() % (unsigned long long)upper_exclusive);
  // Return the random value.
  return random_value;
}

/**
 * Return a random character of the printable alphabet.
 *
 * @return char
 *   A random character from ' ' (32) to '~' (126).
 */
static char next_random_character(void) {
  // The offset of the character in the alphabet.
  size_t offset = next_random_below(RANDOM_CHARACTER_COUNT);
  // The character as a printable ASCII code.
  int char_code = RANDOM_FIRST_CHARACTER + (int)offset;
  // The character the tokenizer sees.
  return (char)char_code;
}

/**
 * Walk a random string through st_current_token() and st_next_token().
 *
 * The current token must be the string's first character. st_next_token()
 * must stop on the first character that is not a space — the space is the
 * alphabet's only whitespace — at or after position 1, or on the closing
 * NUL at the string's end when every character from 1 is a space; the scan
 * must not read past the buffer, which AddressSanitizer checks. The cursor
 * stops on the closing NUL and never steps past the string's end.
 *
 * @param char *string
 *   The random string, a mutable array on the caller's stack.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the walk holds, otherwise EXIT_FAILURE.
 */
static int check_random_token_walk(char *string) {
  // The length of the random string: the alphabet holds no NUL, so the
  // string's length is its character count.
  size_t length = strlen(string);
  // Create the tokenizer over the random string.
  struct string_tokenizer *tokenizer = st_create(string);
  if (tokenizer == NULL) {
    printf("[Failed] random token walk of '%s': the tokenizer could not be created.\n", string);
    return EXIT_FAILURE;
  }
  // The current token must be the string's first character.
  char first_token = st_current_token(tokenizer);
  if (first_token != string[0]) {
    printf("[Failed] random token walk of '%s': expected '%c' at position 0, got '%c'.\n", string, string[0], first_token);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // The expected stop: the first character that is not a space from
  // position 1, or the closing NUL at the string's end when there is none.
  // The scan stops on the closing NUL and never steps past it.
  size_t expected_stop = length;
  for (size_t i = 1; i < length; i++) {
    if (string[i] != ' ') {
      expected_stop = i;
      break;
    }
  }
  // Step to the next token: the scan must stop on the expected position.
  st_next_token(tokenizer);
  if (tokenizer->position != expected_stop) {
    printf("[Failed] random token walk of '%s': expected stop %zu, got %zu.\n", string, expected_stop, tokenizer->position);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Destroy the tokenizer; the random string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Walk a random string through st_sub_string() with random delimiters.
 *
 * The extraction must return NULL when the string does not start with the
 * start delimiter, or has no end delimiter after it, and the position must
 * stay; otherwise it must return the run between the first character and the
 * first end delimiter, and the position must stay on that end delimiter.
 *
 * @param char *string
 *   The random string, a mutable array on the caller's stack.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the extraction holds, otherwise EXIT_FAILURE.
 */
static int check_random_sub_string(char *string) {
  // The length of the random string.
  size_t length = strlen(string);
  // The random delimiters of the extraction.
  char start_delim = next_random_character();
  char end_delim = next_random_character();
  // Create the tokenizer over the random string.
  struct string_tokenizer *tokenizer = st_create(string);
  if (tokenizer == NULL) {
    printf("[Failed] random st_sub_string of '%s': the tokenizer could not be created.\n", string);
    return EXIT_FAILURE;
  }
  // Extract the sub string.
  char *sub_string = st_sub_string(tokenizer, start_delim, end_delim);
  // Where the first end delimiter is, or the string's end when there is none.
  size_t end = 1;
  while (end < length && string[end] != end_delim) {
    end++;
  }
  // The string does not start with the start delimiter, or has no end
  // delimiter: the extraction must return NULL, and the position must not move.
  if (string[0] != start_delim || end == length) {
    if (sub_string != NULL || tokenizer->position != 0) {
      printf("[Failed] random st_sub_string('%s', '%c', '%c'): expected NULL and position 0.\n", string, start_delim, end_delim);
      if (sub_string != NULL) {
        allocator_free(sub_string);
      }
      st_destroy(tokenizer);
      return EXIT_FAILURE;
    }
    // Destroy the tokenizer; the random string is on the stack, so it is not freed.
    st_destroy(tokenizer);
    // Return success status.
    return EXIT_SUCCESS;
  }
  // The expected substring: the characters from index 1 up to the first end
  // delimiter; the position stays on it.
  size_t expected_length = end - 1;
  char expected[RANDOM_STRING_MAX_LENGTH + 1];
  memcpy(expected, string + 1, expected_length);
  expected[expected_length] = '\0';
  // Check the extraction against the expected substring and position.
  if (sub_string == NULL || strcmp(sub_string, expected) != 0 || tokenizer->position != end) {
    printf("[Failed] random st_sub_string('%s', '%c', '%c'): expected '%s' at position %zu, got '%s' at position %zu.\n", string, start_delim, end_delim, expected, end, (sub_string != NULL) ? sub_string : "NULL", tokenizer->position);
    if (sub_string != NULL) {
      allocator_free(sub_string);
    }
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Free the extracted sub string; the caller owns it.
  allocator_free(sub_string);
  // Destroy the tokenizer; the random string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check whether an extracted slice holds the expected result.
 *
 * The slice holds the expected result when it is not NULL, its length is the
 * requested one, its characters are the string's first characters, and the
 * position moved to the slice's end.
 *
 * @param const char *slice
 *   The slice the extraction returned.
 * @param const char *string
 *   The random string the slice was cut from.
 * @param const size_t slice_length
 *   The requested slice length.
 * @param const struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance the slice moved the position on.
 *
 * @return int
 *   Returns 1 if the slice holds the expected result, otherwise 0.
 */
static int slice_holds_expected_result(const char *slice, const char *string, const size_t slice_length, const struct string_tokenizer *tokenizer) {
  if (slice != NULL && strlen(slice) == slice_length && strncmp(slice, string, slice_length) == 0 && tokenizer->position == slice_length) {
    return 1;
  }
  return 0;
}

/**
 * Walk a random string through st_slice_string() with a random length.
 *
 * The slice must return the string's first characters and no more, and the
 * position must move to the slice's end; a length past the string's end
 * must return NULL, and the position must stay.
 *
 * @param char *string
 *   The random string, a mutable array on the caller's stack.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the slice holds, otherwise EXIT_FAILURE.
 */
static int check_random_slice(char *string) {
  // The length of the random string.
  size_t length = strlen(string);
  // A random slice length, up to one past the string's end.
  size_t slice_length = next_random_below(length + 2);
  // Create the tokenizer over the random string.
  struct string_tokenizer *tokenizer = st_create(string);
  if (tokenizer == NULL) {
    printf("[Failed] random st_slice_string of '%s': the tokenizer could not be created.\n", string);
    return EXIT_FAILURE;
  }
  // Extract the slice; the API takes the length as an int, and the random
  // length is far below it.
  char *slice = st_slice_string(tokenizer, (int)slice_length);
  // The slice longer than the string: the extraction must return NULL, and
  // the position must not move.
  if (slice_length > length) {
    if (slice != NULL || tokenizer->position != 0) {
      printf("[Failed] random st_slice_string('%s', %zu): expected NULL and position 0.\n", string, slice_length);
      if (slice != NULL) {
        allocator_free(slice);
      }
      st_destroy(tokenizer);
      return EXIT_FAILURE;
    }
    // Destroy the tokenizer; the random string is on the stack, so it is not freed.
    st_destroy(tokenizer);
    // Return success status.
    return EXIT_SUCCESS;
  }
  // The slice must be the string's first characters and no more, and the
  // position must move to the slice's end: the predicate names the check.
  if (slice_holds_expected_result(slice, string, slice_length, tokenizer) == 0) {
    printf("[Failed] random st_slice_string('%s', %zu): expected the first %zu characters at position %zu, got '%s' at position %zu.\n", string, slice_length, slice_length, slice_length, (slice != NULL) ? slice : "NULL", tokenizer->position);
    if (slice != NULL) {
      allocator_free(slice);
    }
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Free the extracted slice; the caller owns it.
  allocator_free(slice);
  // Destroy the tokenizer; the random string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Walk a random string through st_extract_numbers().
 *
 * The extraction must return the run of numeric characters at the start of
 * the string, and the position must stay on the run's last character; a
 * string with no numeric characters must return NULL, and the position must
 * not move. The scan below uses st_is_numeric(), which its own tests check.
 *
 * @param char *string
 *   The random string, a mutable array on the caller's stack.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the extraction holds, otherwise EXIT_FAILURE.
 */
static int check_random_extract_numbers(char *string) {
  // The length of the random string.
  size_t length = strlen(string);
  // The expected run: the characters from the start while they are numeric
  // tokens.
  size_t run_length = 0;
  while (run_length < length && st_is_numeric(string[run_length]) == 1) {
    run_length++;
  }
  // Build the expected run.
  char expected_run[RANDOM_STRING_MAX_LENGTH + 1];
  memcpy(expected_run, string, run_length);
  expected_run[run_length] = '\0';
  // Create the tokenizer over the random string.
  struct string_tokenizer *tokenizer = st_create(string);
  if (tokenizer == NULL) {
    printf("[Failed] random st_extract_numbers of '%s': the tokenizer could not be created.\n", string);
    return EXIT_FAILURE;
  }
  // Extract the numbers.
  char *numbers = st_extract_numbers(tokenizer);
  // No numeric characters: the extraction must return NULL, and the position
  // must not move (#20).
  if (run_length == 0) {
    if (numbers != NULL || tokenizer->position != 0) {
      printf("[Failed] random st_extract_numbers('%s'): expected NULL and position 0, got '%s' at position %zu.\n", string, (numbers != NULL) ? numbers : "NULL", tokenizer->position);
      if (numbers != NULL) {
        allocator_free(numbers);
      }
      st_destroy(tokenizer);
      return EXIT_FAILURE;
    }
    // Destroy the tokenizer; the random string is on the stack, so it is not freed.
    st_destroy(tokenizer);
    // Return success status.
    return EXIT_SUCCESS;
  }
  // The extraction must return the run, and the position must stay on its
  // last character.
  if (numbers == NULL || strcmp(numbers, expected_run) != 0 || tokenizer->position != run_length - 1) {
    printf("[Failed] random st_extract_numbers('%s'): expected '%s' at position %zu, got '%s' at position %zu.\n", string, expected_run, run_length - 1, (numbers != NULL) ? numbers : "NULL", tokenizer->position);
    if (numbers != NULL) {
      allocator_free(numbers);
    }
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Free the extracted numbers; the caller owns them.
  allocator_free(numbers);
  // Destroy the tokenizer; the random string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check whether an expected run is one number that fits a double.
 *
 * The run is one number when the conversion's end pointer reaches the run's
 * closing NUL. A result that overflows a double sets ERANGE with HUGE_VAL or
 * -HUGE_VAL, and then the run is not one number that fits; a value that
 * underflows toward 0 stays accepted, as the conversion returns it.
 *
 * @param const char *end
 *   The end pointer strtod() set, on the first character after the number.
 * @param const char *expected_run
 *   The expected numeric run the conversion read.
 * @param const size_t run_length
 *   The length of the expected run.
 * @param const double expected_value
 *   The value the conversion returned.
 * @param const int errno_value
 *   The errno the conversion set.
 *
 * @return int
 *   Returns 1 if the run is one number that fits a double, otherwise 0.
 */
static int expected_run_is_one_number(const char *end, const char *expected_run, const size_t run_length, const double expected_value, const int errno_value) {
  if (end == expected_run + run_length && !(errno_value == ERANGE && (expected_value == HUGE_VAL || expected_value == -HUGE_VAL))) {
    return 1;
  }
  return 0;
}

/**
 * Walk a random string through st_extract_double().
 *
 * The extraction must return the value of the run of numeric characters at
 * the start of the string, and NULL when the string holds no numeric
 * characters, when the run is not one number, or when the run overflows a
 * double; a value that underflows toward 0 stays accepted. The scan below
 * uses st_is_numeric(), which its own tests check, and the conversion's end
 * pointer and errno, which the contract defines.
 *
 * @param char *string
 *   The random string, a mutable array on the caller's stack.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the extraction holds, otherwise EXIT_FAILURE.
 */
static int check_random_extract_double(char *string) {
  // The length of the random string.
  size_t length = strlen(string);
  // The expected run: the characters from the start while they are numeric
  // tokens.
  size_t run_length = 0;
  while (run_length < length && st_is_numeric(string[run_length]) == 1) {
    run_length++;
  }
  // Build the expected run.
  char expected_run[RANDOM_STRING_MAX_LENGTH + 1];
  memcpy(expected_run, string, run_length);
  expected_run[run_length] = '\0';
  // The value the run converts to, and whether the run is one number: the
  // extraction reads the run with the same conversion, so the value must
  // match it exactly. The conversion's end pointer and errno decide the
  // rest: the end pointer must reach the run's closing NUL, and a result
  // that overflows a double sets ERANGE with HUGE_VAL or -HUGE_VAL. A value
  // that underflows toward 0 stays accepted, as the conversion returns it.
  char *end = NULL;
  errno = 0;
  double expected_value = strtod(expected_run, &end);
  int run_is_number = expected_run_is_one_number(end, expected_run, run_length, expected_value, errno);
  // Create the tokenizer over the random string.
  struct string_tokenizer *tokenizer = st_create(string);
  if (tokenizer == NULL) {
    printf("[Failed] random st_extract_double of '%s': the tokenizer could not be created.\n", string);
    return EXIT_FAILURE;
  }
  // Extract the double value.
  double *value = st_extract_double(tokenizer);
  // No numeric characters: the extraction must return NULL.
  if (run_length == 0) {
    if (value != NULL) {
      printf("[Failed] random st_extract_double('%s'): expected NULL, got a value.\n", string);
      allocator_free(value);
      st_destroy(tokenizer);
      return EXIT_FAILURE;
    }
    // Destroy the tokenizer; the random string is on the stack, so it is not freed.
    st_destroy(tokenizer);
    // Return success status.
    return EXIT_SUCCESS;
  }
  // The run is not one number, or it overflows a double: the extraction
  // must return NULL.
  if (run_is_number == 0) {
    if (value != NULL) {
      printf("[Failed] random st_extract_double('%s'): expected NULL for the run '%s', got a value.\n", string, expected_run);
      allocator_free(value);
      st_destroy(tokenizer);
      return EXIT_FAILURE;
    }
    // Destroy the tokenizer; the random string is on the stack, so it is not freed.
    st_destroy(tokenizer);
    // Return success status.
    return EXIT_SUCCESS;
  }
  // The extraction must return the run's value.
  if (value == NULL || *value != expected_value) {
    printf("[Failed] random st_extract_double('%s'): expected %g, got %s.\n", string, expected_value, (value != NULL) ? "a value" : "NULL");
    if (value != NULL) {
      allocator_free(value);
    }
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Free the extracted value; the caller owns it.
  allocator_free(value);
  // Destroy the tokenizer; the random string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Walk a random string through st_starts_with() and st_extract_boolean()
 * with a random needle.
 *
 * The match rule is the needle's fit and bytewise equality with the
 * string's first characters; the empty needle always matches. On a match
 * both functions leave the position on the needle's last character, and
 * st_extract_boolean() returns the int value it was given; on a mismatch
 * both leave the position unchanged, and st_extract_boolean() returns NULL.
 *
 * @param char *string
 *   The random string, a mutable array on the caller's stack.
 *
 * @return int
 *   Returns EXIT_SUCCESS if both functions hold, otherwise EXIT_FAILURE.
 */
static int check_random_match(char *string) {
  // The length of the random string.
  size_t length = strlen(string);
  // A random needle, up to the maximum needle length; the empty needle is
  // a boundary case, so length 0 is in the range.
  size_t needle_length = next_random_below(RANDOM_NEEDLE_MAX_LENGTH + 1);
  char needle[RANDOM_NEEDLE_MAX_LENGTH + 1];
  for (size_t i = 0; i < needle_length; i++) {
    needle[i] = next_random_character();
  }
  needle[needle_length] = '\0';
  // The expected match: the needle fits in the string and equals its first
  // characters, bytewise.
  int expected_match = 0;
  if (needle_length <= length && strncmp(string, needle, needle_length) == 0) {
    expected_match = 1;
  }
  // The position the match leaves: on the needle's last character, or at
  // the start for the empty needle; unchanged on a mismatch.
  size_t expected_position = 0;
  if (expected_match == 1 && needle_length > 0) {
    expected_position = needle_length - 1;
  }
  // Create the tokenizer over the random string.
  struct string_tokenizer *tokenizer = st_create(string);
  if (tokenizer == NULL) {
    printf("[Failed] random match of '%s': the tokenizer could not be created.\n", string);
    return EXIT_FAILURE;
  }
  // Check st_starts_with(): it must return the match and leave the position
  // as expected.
  int match = st_starts_with(tokenizer, needle);
  if (match != expected_match || tokenizer->position != expected_position) {
    printf("[Failed] random st_starts_with('%s', \"%s\"): expected %d at position %zu, got %d at position %zu.\n", string, needle, expected_match, expected_position, match, tokenizer->position);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Move the position back to the start for the boolean extraction.
  tokenizer->position = 0;
  // Check st_extract_boolean(): it must return the int value on a match and
  // NULL on a mismatch, and leave the position as st_starts_with() does.
  int *value = st_extract_boolean(tokenizer, needle, 3);
  int value_returned = (value != NULL) ? 1 : 0;
  if (value_returned != expected_match || tokenizer->position != expected_position) {
    printf("[Failed] random st_extract_boolean('%s', \"%s\"): expected %d at position %zu, got %d at position %zu.\n", string, needle, expected_match, expected_position, value_returned, tokenizer->position);
    if (value != NULL) {
      allocator_free(value);
    }
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // On a match the value must be the int value the extraction was given.
  if (expected_match == 1 && *value != 3) {
    printf("[Failed] random st_extract_boolean('%s', \"%s\"): expected 3, got %d.\n", string, needle, *value);
    allocator_free(value);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Free the extracted value; the caller owns it.
  if (value != NULL) {
    allocator_free(value);
  }
  // Destroy the tokenizer; the random string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Walk a random string through st_append_string().
 *
 * The append must report success, hold the random string at the position,
 * and close the buffer with the NUL, whichever the random length is: the
 * append grows the buffer of size 4 when the string is longer.
 *
 * @param char *string
 *   The random string, a mutable array on the caller's stack.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the append holds, otherwise EXIT_FAILURE.
 */
static int check_random_append(char *string) {
  // The length of the random string.
  size_t length = strlen(string);
  // Create the tokenizer over an empty buffer of size 4.
  struct string_tokenizer *tokenizer = st_create_empty(4);
  if (tokenizer == NULL) {
    printf("[Failed] random st_append_string of '%s': the tokenizer could not be created.\n", string);
    return EXIT_FAILURE;
  }
  // Append the random string.
  int append_status = st_append_string(tokenizer, string);
  if (append_holds_expected_result(tokenizer, append_status, string, length) == 0) {
    printf("[Failed] random st_append_string('%s'): expected 0, '%s' at position %zu, got %d, '%s' at position %zu.\n", string, string, length, append_status, tokenizer->string, tokenizer->position);
    // Free the buffer and destroy the instance before returning.
    allocator_free(tokenizer->string);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Free the buffer and destroy the instance: the caller owns the buffer,
  // and st_destroy() frees the instance only.
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Fill a buffer with a random string and return its length.
 *
 * The string is a random length of random printable characters, closed with
 * the NUL.
 *
 * @param char *string
 *   The buffer to fill; it holds at least RANDOM_STRING_MAX_LENGTH + 1
 *   characters.
 *
 * @return size_t
 *   The length of the random string.
 */
static size_t fill_random_string(char *string) {
  // A random length, up to the maximum string length.
  size_t length = next_random_below(RANDOM_STRING_MAX_LENGTH + 1);
  // Fill the buffer with random printable characters.
  for (size_t i = 0; i < length; i++) {
    string[i] = next_random_character();
  }
  // Close the string with the NUL.
  string[length] = '\0';
  // Return the length.
  return length;
}

/**
 * Walk one random string through the tokenizer checks.
 *
 * The empty string must make st_create() fail cleanly, because there is
 * nothing to tokenize; any other string is walked through every random
 * check, and a failed check does not hide the ones after it.
 *
 * @param char *string
 *   The random string, a mutable array on the caller's stack.
 * @param const size_t length
 *   The length of the random string.
 * @param const int case_index
 *   The index of the case, printed with a failure.
 *
 * @return int
 *   Returns EXIT_FAILURE if the case failed, otherwise EXIT_SUCCESS.
 */
static int check_random_case(char *string, const size_t length, const int case_index) {
  // The empty string: st_create() must fail cleanly, because there is
  // nothing to tokenize; the walk below needs at least one character.
  if (length == 0) {
    struct string_tokenizer *tokenizer = st_create(string);
    if (tokenizer != NULL) {
      printf("[Failed] random case %d: st_create(\"\") returned an instance.\n", case_index);
      st_destroy(tokenizer);
      return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
  }
  // Walk the string through every random check; a failed check does not
  // hide the ones after it.
  int case_failed = 0;
  if (check_random_token_walk(string) == EXIT_FAILURE) {
    case_failed = 1;
  }
  if (check_random_sub_string(string) == EXIT_FAILURE) {
    case_failed = 1;
  }
  if (check_random_slice(string) == EXIT_FAILURE) {
    case_failed = 1;
  }
  if (check_random_extract_numbers(string) == EXIT_FAILURE) {
    case_failed = 1;
  }
  if (check_random_extract_double(string) == EXIT_FAILURE) {
    case_failed = 1;
  }
  if (check_random_match(string) == EXIT_FAILURE) {
    case_failed = 1;
  }
  if (check_random_append(string) == EXIT_FAILURE) {
    case_failed = 1;
  }
  // Report the failed case with the string that failed it.
  if (case_failed != 0) {
    printf("[Failed] random case %d ('%s') failed.\n", case_index, string);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_tokenizer_random_input_unit_tests(void) {
  // Show friendly message.
  printf("------------------- random input -------------------\n");
  // The number of failed cases; the run prints one line per failed case and
  // one summary at the end.
  int failed_cases = 0;
  // Walk the random strings through the tokenizer functions.
  for (int case_index = 0; case_index < RANDOM_STRING_COUNT; case_index++) {
    // Generate the random string and walk it through the checks.
    char string[RANDOM_STRING_MAX_LENGTH + 1];
    size_t length = fill_random_string(string);
    if (check_random_case(string, length, case_index) == EXIT_FAILURE) {
      failed_cases++;
    }
  }
  // Report the summary: the seed prints with it, so a failed run replays the
  // same random strings from the fixed seed.
  if (failed_cases != 0) {
    printf("[Failed] %d of %d random cases failed with seed %llu.\n", failed_cases, RANDOM_STRING_COUNT, RANDOM_SEED);
    printf("\n");
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] %d random strings walked the tokenizer functions without a finding.\n", RANDOM_STRING_COUNT);
  printf("\n");
  // Return success status.
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_string_tokenizer_tests(void) {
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
  // Run st_append_double(x) unit tests.
  if (run_st_append_double_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run st_create(x) unit tests.
  if (run_st_create_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run st_destroy(x) unit tests.
  if (run_st_destroy_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run st_current_token(x) unit tests.
  if (run_st_current_token_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run st_sub_string(x) unit tests.
  if (run_st_sub_string_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run st_slice_string(x) unit tests.
  if (run_st_slice_string_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run st_extract_double(x) unit tests.
  if (run_st_extract_double_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run st_extract_boolean(x) unit tests.
  if (run_st_extract_boolean_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run st_expand_string(x) unit tests.
  if (run_st_expand_string_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run st_append_string(x) unit tests.
  if (run_st_append_string_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run st_append_quoted_string(x) unit tests.
  if (run_st_append_quoted_string_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run the random input checks; they walk the functions above with random
  // strings.
  if (run_tokenizer_random_input_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Return success status.
  return EXIT_SUCCESS;
}
