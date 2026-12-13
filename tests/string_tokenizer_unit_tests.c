#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include "../include/strutils.h"
#include "string_tokenizer_unit_tests.h"

// Room for the longest test string below, "12.5,", plus its NUL terminator.
#define STRING_VALUE_WIDTH 6
// Room for the longest text st_append_double() appends in the tests below,
// the 23 characters of DBL_MAX's conversion, plus the NUL terminator: 32
// covers the 24 the longest conversion needs.
#define APPEND_BUFFER_WIDTH 32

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
  struct StringTokenizer *tokenizer = st_create(string_value);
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
    printf("[Failed] st_next_token(\"%s\") from position %zu failed: expected %zu, got %zu.\n",
           string_value, start_position, expected_position, tokenizer->position);
    // Destroy the tokenizer; the test string is on the stack, so it is not freed.
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_next_token(\"%s\") from position %zu stops at position %zu, on the closing NUL.\n",
         string_value, start_position, expected_position);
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
 * @param struct StringTokenizer* tokenizer
 *   Pointer to the tokenizer instance, on the position to check.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the checks pass, otherwise EXIT_FAILURE.
 */
static int check_no_character_left(const char *string_value, const char *where, struct StringTokenizer *tokenizer) {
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
    free(slice);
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
  char *string_copy = strdup(string_value);
  if (string_copy == NULL) {
    printf("[Failed] End of string \"%s\": the heap copy could not be made.\n", string_value);
    return EXIT_FAILURE;
  }
  // Create the tokenizer over the heap copy.
  struct StringTokenizer *tokenizer = st_create(string_copy);
  if (tokenizer == NULL) {
    printf("[Failed] End of string \"%s\": the tokenizer could not be created.\n", string_value);
    free(string_copy);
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
  free(string_copy);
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
  char *string_copy = strdup(string_value);
  if (string_copy == NULL) {
    printf("[Failed] End of string \"%s\": the heap copy could not be made.\n", string_value);
    return EXIT_FAILURE;
  }
  // Create the tokenizer over the heap copy.
  struct StringTokenizer *tokenizer = st_create(string_copy);
  if (tokenizer == NULL) {
    printf("[Failed] End of string \"%s\": the tokenizer could not be created.\n", string_value);
    free(string_copy);
    return EXIT_FAILURE;
  }
  // Set the position past the end of the string.
  tokenizer->position = tokenizer->length + 5;
  // Check the current token and a slice past the end of the string.
  int end_status = check_no_character_left(string_value, "past the end of", tokenizer);
  // The caller owns the copy: free it, then destroy the instance, because
  // st_destroy() frees the instance only.
  free(string_copy);
  st_destroy(tokenizer);
  // Return exit status.
  return end_status;
}

/**
 * {@inheritdoc}
 */
int run_st_next_token_unit_tests() {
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
  struct StringTokenizer *tokenizer = st_create_empty(APPEND_BUFFER_WIDTH);
  if (tokenizer == NULL) {
    printf("[Failed] st_append_double(%.17g) failed: the tokenizer could not be created.\n", value);
    return EXIT_FAILURE;
  }
  // Append the value: the call must report success.
  int append_status = st_append_double(tokenizer, &value);
  if (append_status != 1) {
    printf("[Failed] st_append_double(%.17g) failed: expected 1, got %d.\n", value, append_status);
    // Free the buffer and destroy the instance before the next case.
    free(tokenizer->string);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // The appended text must be the value's decimal text, in full precision.
  if (strcmp(tokenizer->string, expected_text) != 0) {
    printf("[Failed] st_append_double(%.17g) failed: expected '%s', got '%s'.\n", value, expected_text, tokenizer->string);
    // Free the buffer and destroy the instance before the next case.
    free(tokenizer->string);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // The text must read back as the same value: the round trip is exact.
  double read_back_value = strtod(tokenizer->string, NULL);
  if (read_back_value != value) {
    printf("[Failed] st_append_double(%.17g) failed: the text '%s' reads back as %.17g.\n", value, tokenizer->string, read_back_value);
    // Free the buffer and destroy the instance before the next case.
    free(tokenizer->string);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_append_double(%.17g) is '%s', and reads back exact.\n", value, tokenizer->string);
  // The caller owns the buffer: free it before destroying the instance,
  // because st_destroy() frees the instance only.
  free(tokenizer->string);
  st_destroy(tokenizer);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * {@inheritdoc}
 */
int run_st_append_double_unit_tests() {
  // The double values to append and the text expected from them, row by row:
  // 0.123456789 is the issue's value, which gcvt() cut to "0.123457"; 0.1
  // and 1.0/3.0 need all the digits to read back exact; -123.4561295663786
  // is the ldtos() test value, negative; 1234567.0 holds 7 digits, past
  // gcvt()'s 6; DBL_MAX and 5e-324 give the longest conversions, 23
  // characters; and -0.0625 is exact in few digits, which the fix must not
  // change.
  const double double_values[] = {0.123456789, 0.1, 1.0 / 3.0, -123.4561295663786, 1234567.0, DBL_MAX, 5e-324, -0.0625};
  const char *expected_texts[] = {"0.123456789", "0.10000000000000001", "0.33333333333333331",
                                  "-123.45612956637861", "1234567", "1.7976931348623157e+308",
                                  "4.9406564584124654e-324", "-0.0625"};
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
  // Run st_append_double(x) unit tests.
  if (run_st_append_double_unit_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Return success status.
  return EXIT_SUCCESS;
}
