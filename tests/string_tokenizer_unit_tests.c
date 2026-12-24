#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include <errno.h>
#include <math.h>
#include <allocator.h>
#include <prng.h>
#include <test.h>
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

/**
 * Room for a call as a text, such as st_sub_string("(key)", '(', ')'): at most
 * two texts of 40 characters.
 */
#define CALL_SIZE 128

/**
 * Room for the name of a check: a call, two texts of 40 characters, and some
 * numbers.
 */
#define NAME_SIZE 384

/**
 * Whether a function took the expected text out of a string, and left the
 * position where it is expected.
 *
 * @param const struct string_tokenizer *tokenizer
 *   The tokenizer after the call.
 * @param const char *text
 *   The text that came, or NULL.
 * @param const char *expected_text
 *   The text that is expected, or NULL when there is nothing to take.
 * @param const size_t expected_position
 *   The position that is expected.
 *
 * @return int
 *   1 when both are right, otherwise 0.
 */
static int has_taken_text(const struct string_tokenizer *tokenizer, const char *text, const char *expected_text, const size_t expected_position) {
  if (tokenizer->position != expected_position) {
    return 0;
  }
  if (text == NULL || expected_text == NULL) {
    return text == expected_text;
  }
  return strcmp(text, expected_text) == 0;
}

/**
 * Reports what a function took out of a string and where it left the position.
 * It frees the text and destroys the tokenizer.
 *
 * @param const char *call
 *   The call that is tested.
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer after the call.
 * @param char *text
 *   The text that came, or NULL.
 * @param const char *expected_text
 *   The text that is expected, or NULL when there is nothing to take.
 * @param const size_t expected_position
 *   The position that is expected.
 *
 * @return int
 *   0 when both are right, otherwise 1.
 */
static int report_taken_text(const char *call, struct string_tokenizer *tokenizer, char *text, const char *expected_text, const size_t expected_position) {
  const int is_right = has_taken_text(tokenizer, text, expected_text, expected_position);
  const char *shown_text = (text != NULL) ? text : "NULL";
  const char *shown_expected = (expected_text != NULL) ? expected_text : "NULL";
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "%s at the position %zu (%s at %zu)", shown_expected, expected_position, shown_text, tokenizer->position);
  allocator_free(text);
  st_destroy(tokenizer);
  return unit_test_report(call, is_right, name);
}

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
  int failures = 0;
  for (int i = 0; i < num_tests; i++) {
    const size_t string_size = string_sizes[i];
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "an empty text of the size %zu has this length, and ends with a NUL there", string_size);
    // Create the tokenizer over an empty string of the test size.
    struct string_tokenizer *tokenizer = st_create_empty(string_size);
    if (tokenizer == NULL) {
      failures += unit_test_report("st_create_empty()", 0, name);
      continue;
    }
    const int is_right = (tokenizer->length == string_size && tokenizer->string[string_size] == '\0');
    failures += unit_test_report("st_create_empty()", is_right, name);
    // The caller owns the buffer: free it before destroying the instance,
    // because st_destroy() frees the instance only.
    allocator_free(tokenizer->string);
    st_destroy(tokenizer);
  }
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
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
 *   The number of failed checks.
 */
static int check_st_extract_numbers(char *string_value, size_t start_position, const char *expected_value, size_t expected_position) {
  char call[CALL_SIZE];
  snprintf(call, sizeof(call), "st_extract_numbers(\"%s\") from %zu", string_value, start_position);
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    return unit_test_report(call, 0, "there is no tokenizer");
  }
  // Move the position to the tested start position.
  tokenizer->position = start_position;
  char *numbers = st_extract_numbers(tokenizer);
  return report_taken_text(call, tokenizer, numbers, expected_value, expected_position);
}

/**
 * Check that st_extract_numbers() finds no numbers past the end of the text.
 *
 * The array holds digits after the text's closing NUL. A read past the text
 * finds them, so the check fails without a sanitizer too.
 *
 * @return int
 *   The number of failed checks.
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
  int failures = 0;
  for (int i = 0; i < num_tests; i++) {
    char *string_value = string_values[i];
    const size_t start_position = start_positions[i];
    const char *expected_value = expected_values[i];
    const size_t expected_position = expected_positions[i];
    failures += check_st_extract_numbers(string_value, start_position, expected_value, expected_position);
  }
  // Test a position past the end of the text.
  failures += check_numbers_past_the_end();
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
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
 *   The number of failed checks.
 */
static int check_stops_at_end(char *string_value, const size_t start_position, const size_t expected_position) {
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    return unit_test_report("st_next_token()", 0, "there is no tokenizer");
  }
  // Set the position the scan starts from.
  tokenizer->position = start_position;
  // Step to the next token: the scan must stop on the closing NUL at the end
  // of the string.
  st_next_token(tokenizer);
  const size_t position = tokenizer->position;
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "in \"%s\" the step from %zu stops at %zu, on the closing NUL (%zu)", string_value, start_position, expected_position, position);
  return unit_test_report("st_next_token()", position == expected_position, name);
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
 *   The number of failed checks.
 */
static int check_no_character_left(const char *string_value, const char *where, struct string_tokenizer *tokenizer) {
  char name[NAME_SIZE];
  // The current token must be the closing NUL, not a read past the buffer.
  char token = st_current_token(tokenizer);
  snprintf(name, sizeof(name), "%s \"%s\" the character is the closing NUL (%d)", where, string_value, token);
  int failures = unit_test_report("st_current_token()", token == '\0', name);
  // A slice of one character must return NULL: no character is left.
  char *slice = st_slice_string(tokenizer, 1);
  snprintf(name, sizeof(name), "%s \"%s\" there is no slice of one character", where, string_value);
  failures += unit_test_report("st_slice_string()", slice == NULL, name);
  allocator_free(slice);
  return failures;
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
 *   The number of failed checks.
 */
static int check_end_after_scan(const char *string_value, const size_t start_position) {
  // Copy the string to the heap, so the checks run on a block whose end the
  // sanitizers and Valgrind can see.
  char *string_copy = st_copy_string(string_value);
  if (string_copy == NULL) {
    return unit_test_report("st_copy_string()", 0, "there is no copy of the text");
  }
  // Create the tokenizer over the heap copy.
  struct string_tokenizer *tokenizer = st_create(string_copy);
  if (tokenizer == NULL) {
    allocator_free(string_copy);
    return unit_test_report("st_create()", 0, "there is no tokenizer for the copy");
  }
  // Set the position the scan starts from and step: the scan reaches the end
  // of the string.
  tokenizer->position = start_position;
  st_next_token(tokenizer);
  // Check the current token and a slice at the end of the string.
  const int failures = check_no_character_left(string_value, "at the end of", tokenizer);
  // The caller owns the copy: free it, then destroy the instance, because
  // st_destroy() frees the instance only.
  allocator_free(string_copy);
  st_destroy(tokenizer);
  return failures;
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
 *   The number of failed checks.
 */
static int check_position_past_the_end(const char *string_value) {
  // Copy the string to the heap, so the checks run on a block whose end the
  // sanitizers and Valgrind can see.
  char *string_copy = st_copy_string(string_value);
  if (string_copy == NULL) {
    return unit_test_report("st_copy_string()", 0, "there is no copy of the text");
  }
  // Create the tokenizer over the heap copy.
  struct string_tokenizer *tokenizer = st_create(string_copy);
  if (tokenizer == NULL) {
    allocator_free(string_copy);
    return unit_test_report("st_create()", 0, "there is no tokenizer for the copy");
  }
  // Set the position past the end of the string.
  tokenizer->position = tokenizer->length + 5;
  // Check the current token and a slice past the end of the string.
  const int failures = check_no_character_left(string_value, "past the end of", tokenizer);
  // The caller owns the copy: free it, then destroy the instance, because
  // st_destroy() frees the instance only.
  allocator_free(string_copy);
  st_destroy(tokenizer);
  return failures;
}

/** {@inheritdoc} */
int run_st_next_token_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_next_token(x) -------------------\n");
  int failures = 0;
  // A string with a single character, scanned from position 0: the scan
  // crosses the character and stops on the closing NUL at the end.
  char single_character[] = "a";
  failures += check_stops_at_end(single_character, 0, 1);
  // A string of spaces only, scanned from position 0: the scan crosses every
  // space and stops on the closing NUL at the end.
  char spaces_only[] = "   ";
  failures += check_stops_at_end(spaces_only, 0, 3);
  // A word scanned from its last character, the position an extraction leaves
  // the cursor on: the scan stops on the closing NUL at the end.
  char word[] = "abc";
  failures += check_stops_at_end(word, 2, 3);
  // The end of each string, on a heap copy of it: after the scan reaches the
  // end, the current token must be the closing NUL and a slice must return
  // NULL.
  failures += check_end_after_scan("a", 0);
  failures += check_end_after_scan("   ", 0);
  failures += check_end_after_scan("abc", 2);
  // The same at a position set past the end: the position is a public field,
  // and a caller can set it anywhere.
  failures += check_position_past_the_end("a");
  failures += check_position_past_the_end("   ");
  failures += check_position_past_the_end("abc");
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/**
 * Check the value that starts at the tokenizer's position, as the JSON
 * decoder checks it.
 *
 * The value must match with st_starts_with(). After the match, the position
 * must stay on the value's last character, as st_extract_numbers() and
 * st_sub_string() leave it, and the next st_next_token() must land on the
 * structural character that follows the value, so the value's end does not
 * hide it. After a failed check the ones behind it fail too, because they go on
 * from the position that this one checks.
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
 *   The number of failed checks.
 */
static int check_decoded_value(struct string_tokenizer *tokenizer, const char *snippet, const char *value, const size_t last_position, const char next_token) {
  char name[NAME_SIZE];
  // The value must match at the tokenizer's position.
  int match_status = st_starts_with(tokenizer, value);
  snprintf(name, sizeof(name), "\"%s\" is found in %s (%d)", value, snippet, match_status);
  int failures = unit_test_report("st_starts_with()", match_status == 1, name);
  // The position must stay on the value's last character.
  snprintf(name, sizeof(name), "after \"%s\" in %s the position is on its last character, %zu (%zu)", value, snippet, last_position, tokenizer->position);
  failures += unit_test_report("st_starts_with()", tokenizer->position == last_position, name);
  // Step to the next token: the character that follows the value must not be
  // skipped.
  st_next_token(tokenizer);
  char token = st_current_token(tokenizer);
  snprintf(name, sizeof(name), "after \"%s\" in %s comes '%c' ('%c')", value, snippet, next_token, token);
  failures += unit_test_report("st_next_token()", token == next_token, name);
  return failures;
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
 *   The number of failed checks.
 */
static int walk_true_in_object(void) {
  // The snippet. st_create() takes a char *, so the snippet is a mutable
  // array; the walk only reads it.
  char snippet[] = "{\"a\":true}";
  // Create the tokenizer over the snippet. The snippet is on the stack, so
  // the tokenizer does not own it.
  struct string_tokenizer *tokenizer = st_create(snippet);
  if (tokenizer == NULL) {
    return unit_test_report("the walk of {\"a\":true}", 0, "there is no tokenizer");
  }
  // The walk starts on the object's opening brace.
  char first_token = st_current_token(tokenizer);
  int failures = unit_test_report("the walk of {\"a\":true}", first_token == '{', "it starts on '{'");
  // Step to the key and check it. st_sub_string() leaves the position on the
  // key's closing double quote.
  st_next_token(tokenizer);
  char *key = st_sub_string(tokenizer, '"', '"');
  const int is_key = (key != NULL && strcmp(key, "a") == 0);
  failures += unit_test_report("the walk of {\"a\":true}", is_key, "the key is 'a'");
  // The caller owns the extracted key: free it.
  allocator_free(key);
  // Step to the colon that follows the key and check it.
  st_next_token(tokenizer);
  char colon_token = st_current_token(tokenizer);
  failures += unit_test_report("the walk of {\"a\":true}", colon_token == ':', "the key is followed by ':'");
  // Step to the value and check it; the next token must be the object's
  // closing brace.
  st_next_token(tokenizer);
  failures += check_decoded_value(tokenizer, snippet, "true", 8, '}');
  // Destroy the tokenizer; the snippet is on the stack, so it is not freed.
  st_destroy(tokenizer);
  return failures;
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
 *   The number of failed checks.
 */
static int walk_null_and_false_in_array(void) {
  // The snippet. st_create() takes a char *, so the snippet is a mutable
  // array; the walk only reads it.
  char snippet[] = "[null,false]";
  // Create the tokenizer over the snippet. The snippet is on the stack, so
  // the tokenizer does not own it.
  struct string_tokenizer *tokenizer = st_create(snippet);
  if (tokenizer == NULL) {
    return unit_test_report("the walk of [null,false]", 0, "there is no tokenizer");
  }
  // The walk starts on the array's opening bracket.
  char first_token = st_current_token(tokenizer);
  int failures = unit_test_report("the walk of [null,false]", first_token == '[', "it starts on '['");
  // Step to the first value and check it; the next token must be the comma.
  st_next_token(tokenizer);
  failures += check_decoded_value(tokenizer, snippet, "null", 4, ',');
  // Step past the comma to the second value and check it; the next token must
  // be the array's closing bracket.
  st_next_token(tokenizer);
  failures += check_decoded_value(tokenizer, snippet, "false", 10, ']');
  // Destroy the tokenizer; the snippet is on the stack, so it is not freed.
  st_destroy(tokenizer);
  return failures;
}

/** {@inheritdoc} */
int run_st_starts_with_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_starts_with(x) -------------------\n");
  // Walk both snippets, the second one also after a failure in the first.
  int failures = walk_true_in_object();
  failures += walk_null_and_false_in_array();
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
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
 *   The number of failed checks.
 */
static int check_appended_double(const double value, const char *expected_text) {
  // Create the tokenizer over an empty buffer wide enough for the text.
  struct string_tokenizer *tokenizer = st_create_empty(APPEND_BUFFER_WIDTH);
  if (tokenizer == NULL) {
    return unit_test_report("st_append_double()", 0, "there is no tokenizer");
  }
  // The call must report success, the text must be the value's decimal text in
  // full precision, and it must read back as the same value.
  int append_status = st_append_double(tokenizer, &value);
  const int is_text = (strcmp(tokenizer->string, expected_text) == 0);
  double read_back_value = strtod(tokenizer->string, NULL);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "%s stands in full, and reads back exactly (%d, %s, %.17g)", expected_text, append_status, tokenizer->string, read_back_value);
  // The caller owns the buffer: free it before destroying the instance,
  // because st_destroy() frees the instance only.
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
  return unit_test_report("st_append_double()", append_status == 0 && is_text == 1 && read_back_value == value, name);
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
  int failures = 0;
  for (int i = 0; i < num_tests; i++) {
    failures += check_appended_double(double_values[i], expected_texts[i]);
  }
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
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
static int has_wrong_fields(const struct string_tokenizer *tokenizer, const char *string_value) {
  if (tokenizer->string != string_value || tokenizer->length != 5 || tokenizer->position != 0 || tokenizer->incremental_factor != 0) {
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
int run_st_create_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_create(x) -------------------\n");
  // The NULL string: the creation must fail cleanly.
  char *null_string = NULL;
  struct string_tokenizer *null_tokenizer = st_create(null_string);
  int failures = unit_test_report("st_create()", null_tokenizer == NULL, "NULL gives NULL");
  st_destroy(null_tokenizer);
  // The empty string: the creation must fail cleanly, because there is
  // nothing to tokenize.
  char empty_string[] = "";
  struct string_tokenizer *empty_tokenizer = st_create(empty_string);
  failures += unit_test_report("st_create()", empty_tokenizer == NULL, "an empty text gives NULL");
  st_destroy(empty_tokenizer);
  // A normal string: the instance must hold the string as given, with the
  // length of the string, the position and the incremental factor at their
  // start values.
  char string_value[] = "hello";
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    failures += unit_test_report("st_create()", 0, "\"hello\" gives a tokenizer");
  } else {
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "\"hello\" is held as given, with the length 5 (%zu), the position 0 (%zu) and the incremental factor 0 (%zu)", tokenizer->length, tokenizer->position, tokenizer->incremental_factor);
    const int is_wrong = has_wrong_fields(tokenizer, string_value);
    failures += unit_test_report("st_create()", is_wrong == 0, name);
    // Destroy the instance; the test string is on the stack, so it is not freed.
    st_destroy(tokenizer);
  }
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/** {@inheritdoc} */
int run_st_destroy_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_destroy(x) -------------------\n");
  // Create an instance over a string the caller owns, and destroy it: the
  // instance must free cleanly, and the caller's string must stay intact.
  char string_value[] = "destroy me";
  struct string_tokenizer *tokenizer = st_create(string_value);
  const int is_created = (tokenizer != NULL);
  st_destroy(tokenizer);
  const int is_intact = (strcmp(string_value, "destroy me") == 0);
  int failures = unit_test_report("st_destroy()", is_created == 1 && is_intact == 1, "an instance of st_create() goes, and the caller's text stays");
  // The same over a buffer of st_create_empty(), which the caller owns too.
  struct string_tokenizer *empty_tokenizer = st_create_empty(8);
  if (empty_tokenizer == NULL) {
    failures += unit_test_report("st_create_empty()", 0, "there is no tokenizer");
  } else {
    // Save the buffer pointer before the destroy, which frees the instance only.
    char *buffer = empty_tokenizer->string;
    st_destroy(empty_tokenizer);
    const int is_kept = (strcmp(buffer, "        ") == 0);
    failures += unit_test_report("st_destroy()", is_kept, "an instance of st_create_empty() goes, and its buffer stays");
    // The caller owns the buffer: free it.
    allocator_free(buffer);
  }
  // The leak checks run under Valgrind and LeakSanitizer: a destroy that
  // misses the instance, or frees it twice, fails those runs.
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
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
 *   The number of failed checks.
 */
static int check_current_token_case(char *string_value, const size_t position, const char expected_token) {
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    return unit_test_report("st_current_token()", 0, "there is no tokenizer");
  }
  // Move the position to the tested position, and read the current token.
  tokenizer->position = position;
  char current_token = st_current_token(tokenizer);
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "in \"%s\" the character at %zu has the code %d (%d)", string_value, position, expected_token, current_token);
  return unit_test_report("st_current_token()", current_token == expected_token, name);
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
 *   The number of failed checks.
 */
static int check_current_token_after_next_token(char *string_value, const char expected_token) {
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    return unit_test_report("st_next_token()", 0, "there is no tokenizer");
  }
  // Step to the next token, and read the current one.
  st_next_token(tokenizer);
  char stepped_token = st_current_token(tokenizer);
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "in \"%s\" the first step ends on '%c' ('%c')", string_value, expected_token, stepped_token);
  return unit_test_report("st_next_token()", stepped_token == expected_token, name);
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
  int failures = 0;
  for (int i = 0; i < num_tests; i++) {
    char *string_value = string_values[i];
    const size_t position = positions[i];
    const char expected_token = expected_tokens[i];
    failures += check_current_token_case(string_value, position, expected_token);
  }
  // After st_next_token(), the current token is the character the scan
  // stops on: the scan steps over the whitespace at most 32, so the space
  // between the letters is skipped, and the comma of "a,b" would stop the
  // scan where it sits.
  char stepped_string[] = "a b";
  failures += check_current_token_after_next_token(stepped_string, 'b');
  // A string of two spaces and a letter: the scan skips both spaces and
  // stops on the letter.
  char spaces_string[] = "  x";
  failures += check_current_token_after_next_token(spaces_string, 'x');
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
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
 *   The number of failed checks.
 */
static int check_st_sub_string(char *string_value, char start_delim, char end_delim, const char *expected_value, size_t expected_position) {
  char call[CALL_SIZE];
  snprintf(call, sizeof(call), "st_sub_string(\"%s\", %d, %d)", string_value, start_delim, end_delim);
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    return unit_test_report(call, 0, "there is no tokenizer");
  }
  char *sub_string = st_sub_string(tokenizer, start_delim, end_delim);
  return report_taken_text(call, tokenizer, sub_string, expected_value, expected_position);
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
 *   The number of failed checks.
 */
static int check_sub_string_past_the_end(const size_t position, const char start_delim, const char end_delim) {
  // The tokenizer knows the text ab" only, of length 3.
  char characters[] = {'a', 'b', '"', '\0', '"', 'k', 'e', 'y', '"', '\0'};
  char call[CALL_SIZE];
  snprintf(call, sizeof(call), "st_sub_string() with %d and %d from %zu of 3", start_delim, end_delim, position);
  struct string_tokenizer *tokenizer = st_create(characters);
  if (tokenizer == NULL) {
    return unit_test_report(call, 0, "there is no tokenizer");
  }
  // There is nothing to extract, and the position must not move.
  tokenizer->position = position;
  char *sub_string = st_sub_string(tokenizer, start_delim, end_delim);
  return report_taken_text(call, tokenizer, sub_string, NULL, position);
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
  int failures = 0;
  for (int i = 0; i < num_tests; i++) {
    char *string_value = string_values[i];
    const char start_delim = start_delimiters[i];
    const char end_delim = end_delimiters[i];
    const char *expected_value = expected_values[i];
    const size_t expected_position = expected_positions[i];
    failures += check_st_sub_string(string_value, start_delim, end_delim, expected_value, expected_position);
  }
  // Test the end of the text and a position past it. The closing NUL is no
  // start delimiter, although it is the character that stands there.
  const size_t end_positions[] = {3, 4, 4, 3};
  const char end_start_delimiters[] = {'\0', '"', '\0', '\0'};
  const char end_end_delimiters[] = {'"', '"', '"', '\0'};
  const size_t end_count = sizeof(end_positions) / sizeof(end_positions[0]);
  for (size_t i = 0; i < end_count; i++) {
    failures += check_sub_string_past_the_end(end_positions[i], end_start_delimiters[i], end_end_delimiters[i]);
  }
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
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
 *   The position the extraction must leave; the start position for a NULL
 *   expectation.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_slice_string_case(char *string_value, const size_t start_position, const int length, const char *expected_value, const size_t expected_position) {
  char call[CALL_SIZE];
  snprintf(call, sizeof(call), "st_slice_string(\"%s\", %d) from %zu", string_value, length, start_position);
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    return unit_test_report(call, 0, "there is no tokenizer");
  }
  // Move the position to the tested start position.
  tokenizer->position = start_position;
  char *slice = st_slice_string(tokenizer, length);
  return report_taken_text(call, tokenizer, slice, expected_value, expected_position);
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
  int failures = 0;
  for (int i = 0; i < num_tests; i++) {
    char *string_value = string_values[i];
    const size_t start_position = start_positions[i];
    const int length = lengths[i];
    const char *expected_value = expected_values[i];
    const size_t expected_position = expected_positions[i];
    failures += check_slice_string_case(string_value, start_position, length, expected_value, expected_position);
  }
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/**
 * Check st_extract_double() for one case of the test table.
 *
 * @param char *string_value
 *   The string under test; a mutable array on the caller's stack, which the
 *   extraction only reads.
 * @param const double expected_value
 *   The number that is expected, when there is one.
 * @param const int value_flag
 *   Whether the string starts with a number: 1 returns it, 0 returns NULL.
 *
 * @return int
 *   0 when the extraction holds, otherwise 1.
 */
static int check_extract_double_case(char *string_value, const double expected_value, const int value_flag) {
  char call[NAME_SIZE];
  snprintf(call, sizeof(call), "st_extract_double(\"%s\")", string_value);
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    return unit_test_report(call, 0, "there is no tokenizer");
  }
  double *value = st_extract_double(tokenizer);
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  int failure = 0;
  if (value_flag == 0) {
    failure = unit_test_report(call, value == NULL, "there is no number, so it is NULL");
  } else if (value == NULL) {
    failure = unit_test_report(call, 0, "there is a number");
  } else {
    failure = unit_test_value(call, *value, expected_value, 0.0);
  }
  // The caller owns the extracted value: free it.
  allocator_free(value);
  return failure;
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
  int failures = 0;
  for (int i = 0; i < num_tests; i++) {
    char *string_value = string_values[i];
    const double expected_value = expected_values[i];
    const int value_flag = value_flags[i];
    failures += check_extract_double_case(string_value, expected_value, value_flag);
  }
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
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
 *   The value the extraction must return on a match; 0 without one.
 * @param const size_t expected_position
 *   The position the extraction must leave; 0 without a match.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_extract_boolean_case(char *string_value, const char *needle, const int int_value, const int match_flag, const int expected_value, const size_t expected_position) {
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    return unit_test_report("st_extract_boolean()", 0, "there is no tokenizer");
  }
  int *value = st_extract_boolean(tokenizer, needle, int_value);
  const size_t position = tokenizer->position;
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // Without a match there is no value, which counts as 0 here.
  const int is_match = (value != NULL);
  const int given_value = (value != NULL) ? *value : 0;
  // The caller owns the extracted value: free it.
  allocator_free(value);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "\"%s\" with \"%s\": match %d, value %d, position %zu (%d, %d, %zu)", string_value, needle, match_flag, expected_value, expected_position, is_match, given_value, position);
  return unit_test_report("st_extract_boolean()", is_match == match_flag && given_value == expected_value && position == expected_position, name);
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
  int failures = 0;
  for (int i = 0; i < num_tests; i++) {
    char *string_value = string_values[i];
    const char *needle = needles[i];
    const int int_value = int_values[i];
    const int match_flag = match_flags[i];
    const int expected_value = expected_values[i];
    const size_t expected_position = expected_positions[i];
    failures += check_extract_boolean_case(string_value, needle, int_value, match_flag, expected_value, expected_position);
  }
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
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
 *   The number of failed checks.
 */
static int check_expand_step(struct string_tokenizer *tokenizer, const size_t expand_size, const size_t expected_length) {
  // Run the expansion step.
  int expand_status = st_expand_string(tokenizer, expand_size);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "room for %zu gives 0 and the length %zu (%d and %zu)", expand_size, expected_length, expand_status, tokenizer->length);
  return unit_test_report("st_expand_string()", expand_status == 0 && tokenizer->length == expected_length, name);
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
 *   The number of failed checks.
 */
static int check_expand_string_sequence(void) {
  // Create the tokenizer over an empty buffer of size 4: the length is 4,
  // the incremental factor is 4, and the buffer holds four spaces and the
  // closing NUL.
  struct string_tokenizer *tokenizer = st_create_empty(4);
  if (tokenizer == NULL) {
    return unit_test_report("st_expand_string()", 0, "there is no tokenizer");
  }
  // The size below the buffer fits at the start: 0 + 3 < 4, so the buffer
  // stays as it is.
  int failures = check_expand_step(tokenizer, 3, 4);
  // The empty size always fits.
  failures += check_expand_step(tokenizer, 0, 4);
  // The size at the buffer's end needs a growth: 0 + 4 < 4 does not hold,
  // and the new length is 4 + max(4, 4) = 8.
  failures += check_expand_step(tokenizer, 4, 8);
  // The growth must keep the content: four spaces and the closing NUL. The
  // bytes past the NUL are not read: realloc may leave them uninitialized.
  const int is_kept = (strcmp(tokenizer->string, "    ") == 0);
  failures += unit_test_report("st_expand_string()", is_kept, "the growth keeps the buffer's content");
  // A position past the start counts towards the room the size needs:
  // 4 + 3 < 8 still fits, so the buffer stays at length 8.
  tokenizer->position = 4;
  failures += check_expand_step(tokenizer, 3, 8);
  // At the middle, the size at the buffer's end needs a growth: 4 + 4 < 8
  // does not hold, and the new length is 8 + max(4, 4) = 12.
  failures += check_expand_step(tokenizer, 4, 12);
  // Free the buffer and destroy the instance: the caller owns the buffer,
  // and st_destroy() frees the instance only.
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
  return failures;
}

/** {@inheritdoc} */
int run_st_expand_string_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_expand_string(x) -------------------\n");
  // Walk the steps. After a failed step the ones behind it can fail too,
  // because they go on from its result.
  const int failures = check_expand_string_sequence();
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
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
 * Reports an append with append_holds_expected_result(), then frees the buffer
 * and destroys the tokenizer.
 *
 * @param const char *subject
 *   The function that is tested.
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer after the append.
 * @param const int append_status
 *   The status the append call reported.
 * @param const char *expected_content
 *   The buffer content the append must leave.
 * @param const size_t expected_position
 *   The position the append must leave.
 *
 * @return int
 *   0 when the append holds, otherwise 1.
 */
static int report_append(const char *subject, struct string_tokenizer *tokenizer, const int append_status, const char *expected_content, const size_t expected_position) {
  const int is_right = append_holds_expected_result(tokenizer, append_status, expected_content, expected_position);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "it leaves '%s' and the position %zu ('%s' and %zu, status %d)", expected_content, expected_position, tokenizer->string, tokenizer->position, append_status);
  // The caller owns the buffer, and st_destroy() frees the instance only.
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
  return unit_test_report(subject, is_right, name);
}

/**
 * Check st_append_string() for one case of the test table.
 *
 * The check creates a tokenizer over an empty buffer of the tested size,
 * appends the string, and checks the append with report_append().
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
 *   The number of failed checks.
 */
static int check_append_string_case(const size_t buffer_size, const char *string_value, const char *expected_content, const size_t expected_position) {
  // Create the tokenizer over an empty buffer of the test size.
  struct string_tokenizer *tokenizer = st_create_empty(buffer_size);
  if (tokenizer == NULL) {
    return unit_test_report("st_append_string()", 0, "there is no tokenizer");
  }
  int append_status = st_append_string(tokenizer, string_value);
  return report_append("st_append_string()", tokenizer, append_status, expected_content, expected_position);
}

/**
 * Check a sequence of appends on one tokenizer.
 *
 * The buffer grows twice, and every append keeps the text appended before
 * it: the three appends leave "abcdefghij" at position 10.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_append_string_sequence(void) {
  // Create the tokenizer over an empty buffer of size 4.
  struct string_tokenizer *tokenizer = st_create_empty(4);
  if (tokenizer == NULL) {
    return unit_test_report("st_append_string()", 0, "there is no tokenizer");
  }
  // The first append fits the buffer of size 4.
  int append_status = st_append_string(tokenizer, "abc");
  // The second append grows the buffer: 3 + 2 < 4 does not hold, and the
  // new length is 4 + max(2, 4) = 8. The third grows it again: 5 + 5 < 8
  // does not hold, and the new length is 8 + max(5, 4) = 13.
  append_status += st_append_string(tokenizer, "de");
  append_status += st_append_string(tokenizer, "fghij");
  return report_append("st_append_string() three times", tokenizer, append_status, "abcdefghij", 10);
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
  int failures = 0;
  for (int i = 0; i < num_tests; i++) {
    const size_t buffer_size = buffer_sizes[i];
    char *string_value = string_values[i];
    const char *expected_content = expected_contents[i];
    const size_t expected_position = expected_positions[i];
    failures += check_append_string_case(buffer_size, string_value, expected_content, expected_position);
  }
  // A sequence of appends on one tokenizer: the buffer grows twice, and
  // every append keeps the text appended before it.
  failures += check_append_string_sequence();
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/**
 * Check st_append_quoted_string() for one case of the test table.
 *
 * The check creates a tokenizer over an empty buffer of the tested size,
 * appends the quoted string, and checks the append with report_append().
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
 *   The number of failed checks.
 */
static int check_append_quoted_string_case(const size_t buffer_size, const char *string_value, const char *expected_content, const size_t expected_position) {
  // Create the tokenizer over an empty buffer of the test size.
  struct string_tokenizer *tokenizer = st_create_empty(buffer_size);
  if (tokenizer == NULL) {
    return unit_test_report("st_append_quoted_string()", 0, "there is no tokenizer");
  }
  int append_status = st_append_quoted_string(tokenizer, string_value);
  return report_append("st_append_quoted_string()", tokenizer, append_status, expected_content, expected_position);
}

/**
 * Check st_append_quoted_string() when the quoted string is longer than
 * the buffer.
 *
 * The growth adds max(5, 4) = 5 to the length of 4, so the length becomes
 * 9, and the quotes append in full.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_append_quoted_string_growth(void) {
  return check_append_quoted_string_case(4, "hello", "\"hello\"", 7);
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
  int failures = 0;
  for (int i = 0; i < num_tests; i++) {
    const size_t buffer_size = buffer_sizes[i];
    char *string_value = string_values[i];
    const char *expected_content = expected_contents[i];
    const size_t expected_position = expected_positions[i];
    failures += check_append_quoted_string_case(buffer_size, string_value, expected_content, expected_position);
  }
  // A quoted string longer than the buffer: the growth adds max(5, 4) = 5
  // to the length of 4, so the length becomes 9, and the quotes append in
  // full.
  failures += check_append_quoted_string_growth();
  printf("\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/**
 * The random input settings: the number of random strings one run walks
 * through the tokenizer, the longest random string, and the longest random
 * needle. Only about one string in a thousand begins with the random delimiter
 * and holds the other one, or begins with the random needle: the count is large
 * enough for several of each kind.
 */
#define RANDOM_STRING_COUNT 10000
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
 * The seed of the random run: the seed is fixed, and the last line prints it,
 * so the same run always walks the same random strings and a failed case
 * replays from the seed on every platform and every run.
 */
#define RANDOM_SEED 1ULL

/**
 * Return a random character of the printable alphabet.
 *
 * @param struct prng *prng
 *   The generator of the random numbers.
 *
 * @return char
 *   A random character from ' ' (32) to '~' (126).
 */
static char next_random_character(struct prng *prng) {
  // The offset of the character in the alphabet.
  uint64_t offset = prng_next_below(prng, RANDOM_CHARACTER_COUNT);
  // The character as a printable ASCII code.
  int char_code = RANDOM_FIRST_CHARACTER + (int)offset;
  // The character the tokenizer sees.
  return (char)char_code;
}

/**
 * Walk a random string through st_current_token() and st_next_token().
 *
 * The current token must be the string's first character. st_next_token()
 * must stop on the first character that is not a space (the space is the
 * alphabet's only whitespace) at or after position 1, or on the closing
 * NUL at the string's end when every character from 1 is a space; the scan
 * must not read past the buffer, which AddressSanitizer checks. The cursor
 * stops on the closing NUL and never steps past the string's end.
 *
 * @param char *string
 *   The random string, a mutable array on the caller's stack.
 *
 * @return int
 *   0 when the walk holds, otherwise 1.
 */
static int check_random_token_walk(char *string) {
  // The length of the random string: the alphabet holds no NUL, so the
  // string's length is its character count.
  size_t length = strlen(string);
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
  // Create the tokenizer over the random string.
  struct string_tokenizer *tokenizer = st_create(string);
  if (tokenizer == NULL) {
    return unit_test_report("st_create()", 0, "there is no tokenizer for a random text");
  }
  // The current token must be the string's first character, and the scan must
  // stop on the expected position.
  char first_token = st_current_token(tokenizer);
  st_next_token(tokenizer);
  const size_t stop = tokenizer->position;
  // Destroy the tokenizer; the random string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  if (first_token == string[0] && stop == expected_stop) {
    return 0;
  }
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "the random text '%s' starts with '%c' ('%c'), and the first step ends at %zu (%zu)", string, string[0], first_token, expected_stop, stop);
  return unit_test_report("st_next_token()", 0, name);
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
 * @param struct prng *prng
 *   The generator of the random numbers.
 *
 * @return int
 *   0 when the extraction holds, otherwise 1.
 */
static int check_random_sub_string(char *string, struct prng *prng) {
  // The length of the random string.
  size_t length = strlen(string);
  // The random delimiters of the extraction.
  char start_delim = next_random_character(prng);
  char end_delim = next_random_character(prng);
  // Where the first end delimiter is, or the string's end when there is none.
  size_t end = 1;
  while (end < length && string[end] != end_delim) {
    end++;
  }
  // The expected substring: the characters from index 1 up to the first end
  // delimiter, where the position stays. A string that does not start with the
  // start delimiter, or has no end delimiter, gives NULL and leaves the position.
  char expected[RANDOM_STRING_MAX_LENGTH + 1];
  const char *expected_text = NULL;
  size_t expected_position = 0;
  if (string[0] == start_delim && end < length) {
    memcpy(expected, string + 1, end - 1);
    expected[end - 1] = '\0';
    expected_text = expected;
    expected_position = end;
  }
  // Create the tokenizer over the random string.
  struct string_tokenizer *tokenizer = st_create(string);
  if (tokenizer == NULL) {
    return unit_test_report("st_create()", 0, "there is no tokenizer for a random text");
  }
  char *sub_string = st_sub_string(tokenizer, start_delim, end_delim);
  if (has_taken_text(tokenizer, sub_string, expected_text, expected_position) == 0) {
    char call[CALL_SIZE];
    snprintf(call, sizeof(call), "st_sub_string('%s', '%c', '%c'), a random text", string, start_delim, end_delim);
    return report_taken_text(call, tokenizer, sub_string, expected_text, expected_position);
  }
  // Free the extracted text and destroy the tokenizer; the random string is on
  // the stack, so it is not freed.
  allocator_free(sub_string);
  st_destroy(tokenizer);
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
 * @param struct prng *prng
 *   The generator of the random numbers.
 *
 * @return int
 *   0 when the slice holds, otherwise 1.
 */
static int check_random_slice(char *string, struct prng *prng) {
  // The length of the random string.
  size_t length = strlen(string);
  // A random slice length, up to one past the string's end.
  size_t slice_length = (size_t)prng_next_below(prng, length + 2);
  // The expected slice: the string's first characters, and the position at the
  // slice's end. A slice longer than the string gives NULL and leaves the
  // position.
  char expected[RANDOM_STRING_MAX_LENGTH + 1];
  const char *expected_text = NULL;
  size_t expected_position = 0;
  if (slice_length <= length) {
    memcpy(expected, string, slice_length);
    expected[slice_length] = '\0';
    expected_text = expected;
    expected_position = slice_length;
  }
  // Create the tokenizer over the random string.
  struct string_tokenizer *tokenizer = st_create(string);
  if (tokenizer == NULL) {
    return unit_test_report("st_create()", 0, "there is no tokenizer for a random text");
  }
  // The API takes the length as an int, and the random length is far below its
  // largest value.
  char *slice = st_slice_string(tokenizer, (int)slice_length);
  if (has_taken_text(tokenizer, slice, expected_text, expected_position) == 0) {
    char call[CALL_SIZE];
    snprintf(call, sizeof(call), "st_slice_string('%s', %zu), a random text", string, slice_length);
    return report_taken_text(call, tokenizer, slice, expected_text, expected_position);
  }
  // Free the extracted text and destroy the tokenizer; the random string is on
  // the stack, so it is not freed.
  allocator_free(slice);
  st_destroy(tokenizer);
  return 0;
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
 *   0 when the extraction holds, otherwise 1.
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
  // The position stays on the run's last character. Without a numeric character
  // the extraction gives NULL and leaves the position (#20).
  const char *expected_text = (run_length > 0) ? expected_run : NULL;
  size_t expected_position = (run_length > 0) ? run_length - 1 : 0;
  // Create the tokenizer over the random string.
  struct string_tokenizer *tokenizer = st_create(string);
  if (tokenizer == NULL) {
    return unit_test_report("st_create()", 0, "there is no tokenizer for a random text");
  }
  char *numbers = st_extract_numbers(tokenizer);
  if (has_taken_text(tokenizer, numbers, expected_text, expected_position) == 0) {
    char call[CALL_SIZE];
    snprintf(call, sizeof(call), "st_extract_numbers('%s'), a random text", string);
    return report_taken_text(call, tokenizer, numbers, expected_text, expected_position);
  }
  // Free the extracted text and destroy the tokenizer; the random string is on
  // the stack, so it is not freed.
  allocator_free(numbers);
  st_destroy(tokenizer);
  return 0;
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
 *   0 when the extraction holds, otherwise 1.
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
    return unit_test_report("st_create()", 0, "there is no tokenizer for a random text");
  }
  double *value = st_extract_double(tokenizer);
  // Destroy the tokenizer; the random string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  // The extraction must return the run's value. It must return NULL when there
  // is no numeric character, when the run is not one number, or when it
  // overflows a double.
  int is_right = (value == NULL);
  if (run_length > 0 && run_is_number == 1) {
    is_right = (value != NULL && *value == expected_value);
  }
  // Free the extracted value; the caller owns it.
  allocator_free(value);
  if (is_right == 1) {
    return 0;
  }
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "the random text '%s' starts with '%s' (a number: %d, its value: %g)", string, expected_run, run_is_number, expected_value);
  return unit_test_report("st_extract_double()", 0, name);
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
 * @param struct prng *prng
 *   The generator of the random numbers.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_random_match(char *string, struct prng *prng) {
  // The length of the random string.
  size_t length = strlen(string);
  // A random needle, up to the maximum needle length; the empty needle is
  // a boundary case, so length 0 is in the range.
  size_t needle_length = (size_t)prng_next_below(prng, RANDOM_NEEDLE_MAX_LENGTH + 1);
  char needle[RANDOM_NEEDLE_MAX_LENGTH + 1];
  // Every character is drawn, and the closing NUL cuts the needle at its length.
  for (size_t i = 0; i < RANDOM_NEEDLE_MAX_LENGTH; i++) {
    needle[i] = next_random_character(prng);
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
    return unit_test_report("st_create()", 0, "there is no tokenizer for a random text");
  }
  char name[NAME_SIZE];
  int failures = 0;
  // Check st_starts_with(): it must return the match and leave the position
  // as expected.
  int match = st_starts_with(tokenizer, needle);
  if (match != expected_match || tokenizer->position != expected_position) {
    snprintf(name, sizeof(name), "the random text '%s' with '%s' gives %d and the position %zu (%d and %zu)", string, needle, expected_match, expected_position, match, tokenizer->position);
    failures += unit_test_report("st_starts_with()", 0, name);
  }
  // Check st_extract_boolean() from the start: it must return the int value on
  // a match and NULL on a mismatch, and leave the position as
  // st_starts_with() does.
  tokenizer->position = 0;
  const int expected_value = (expected_match == 1) ? 3 : 0;
  int *value = st_extract_boolean(tokenizer, needle, 3);
  const int given_value = (value != NULL) ? *value : 0;
  if (given_value != expected_value || tokenizer->position != expected_position) {
    snprintf(name, sizeof(name), "the random text '%s' with '%s' gives %d and the position %zu (%d and %zu)", string, needle, expected_value, expected_position, given_value, tokenizer->position);
    failures += unit_test_report("st_extract_boolean()", 0, name);
  }
  // Free the extracted value; the caller owns it.
  allocator_free(value);
  // Destroy the tokenizer; the random string is on the stack, so it is not freed.
  st_destroy(tokenizer);
  return failures;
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
 *   0 when the append holds, otherwise 1.
 */
static int check_random_append(char *string) {
  // The length of the random string.
  size_t length = strlen(string);
  // Create the tokenizer over an empty buffer of size 4.
  struct string_tokenizer *tokenizer = st_create_empty(4);
  if (tokenizer == NULL) {
    return unit_test_report("st_create_empty()", 0, "there is no tokenizer for a random text");
  }
  // Append the random string.
  int append_status = st_append_string(tokenizer, string);
  if (append_holds_expected_result(tokenizer, append_status, string, length) == 0) {
    return report_append("st_append_string() with a random text", tokenizer, append_status, string, length);
  }
  // Free the buffer and destroy the instance: the caller owns the buffer,
  // and st_destroy() frees the instance only.
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
  return 0;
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
 * @param struct prng *prng
 *   The generator of the random numbers.
 *
 * @return size_t
 *   The length of the random string.
 */
static size_t fill_random_string(char *string, struct prng *prng) {
  // A random length, up to the maximum string length.
  size_t length = (size_t)prng_next_below(prng, RANDOM_STRING_MAX_LENGTH + 1);
  // Fill the buffer with random printable characters.
  for (size_t i = 0; i < length; i++) {
    string[i] = next_random_character(prng);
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
 * @param struct prng *prng
 *   The generator of the random numbers.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_random_case(char *string, const size_t length, struct prng *prng) {
  // The empty string: st_create() must fail cleanly, because there is
  // nothing to tokenize; the walk below needs at least one character.
  if (length == 0) {
    struct string_tokenizer *tokenizer = st_create(string);
    if (tokenizer == NULL) {
      return 0;
    }
    st_destroy(tokenizer);
    return unit_test_report("st_create()", 0, "an empty random text gives NULL");
  }
  // Walk the string through every random check; a failed check does not
  // hide the ones after it.
  int failures = check_random_token_walk(string);
  failures += check_random_sub_string(string, prng);
  failures += check_random_slice(string, prng);
  failures += check_random_extract_numbers(string);
  failures += check_random_extract_double(string);
  failures += check_random_match(string, prng);
  failures += check_random_append(string);
  return failures;
}

/** {@inheritdoc} */
int run_tokenizer_random_input_unit_tests(void) {
  // Show friendly message.
  printf("------------------- random input -------------------\n");
  // The number of failed cases; each failed check prints a line of its own,
  // and one line stands at the end.
  int failed_cases = 0;
  struct prng prng;
  prng_seed(&prng, RANDOM_SEED);
  // Walk the random strings through the tokenizer functions.
  for (int case_index = 0; case_index < RANDOM_STRING_COUNT; case_index++) {
    // Generate the random string and walk it through the checks.
    char string[RANDOM_STRING_MAX_LENGTH + 1];
    size_t length = fill_random_string(string, &prng);
    if (check_random_case(string, length, &prng) != 0) {
      failed_cases++;
    }
  }
  // The seed stands in the line, so a failed run replays the same random
  // strings.
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "%d random texts with the seed %llu go through its functions (%d failed)", RANDOM_STRING_COUNT, RANDOM_SEED, failed_cases);
  const int failure = unit_test_report("the tokenizer", failed_cases == 0, name);
  printf("\n");
  return (failure == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/** {@inheritdoc} */
int run_string_tokenizer_tests(void) {
  // Every test runs, also after one that failed. The last one walks the functions
  // of the others with random strings.
  int (*const runners[])(void) = {
    run_st_create_empty_unit_tests,
    run_st_extract_numbers_unit_tests,
    run_st_next_token_unit_tests,
    run_st_starts_with_unit_tests,
    run_st_append_double_unit_tests,
    run_st_create_unit_tests,
    run_st_destroy_unit_tests,
    run_st_current_token_unit_tests,
    run_st_sub_string_unit_tests,
    run_st_slice_string_unit_tests,
    run_st_extract_double_unit_tests,
    run_st_extract_boolean_unit_tests,
    run_st_expand_string_unit_tests,
    run_st_append_string_unit_tests,
    run_st_append_quoted_string_unit_tests,
    run_tokenizer_random_input_unit_tests
  };
  int exit_status = EXIT_SUCCESS;
  for (size_t i = 0; i < sizeof(runners) / sizeof(runners[0]); i++) {
    if (runners[i]() != EXIT_SUCCESS) {
      exit_status = EXIT_FAILURE;
    }
  }
  return exit_status;
}
