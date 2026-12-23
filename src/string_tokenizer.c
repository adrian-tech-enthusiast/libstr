#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include <errno.h>
#include <math.h>
#include "../include/strutils.h"

/**
 * Room for the longest st_append_double() conversion: the sign, the
 * DBL_DECIMAL_DIG significant digits, the decimal point, the exponent, and
 * the NUL terminator; 25 bytes at most, so 32 covers every double.
 */
#define DOUBLE_STRING_MAX_SIZE 32

/** {@inheritdoc} */
struct string_tokenizer *st_create(char *string) {
  if (string == NULL) {
    return NULL;
  }
  size_t length = strlen(string);
  if (length == 0) {
    return NULL;
  }
  size_t size = sizeof(struct string_tokenizer);
  struct string_tokenizer *tokenizer = malloc(size);
  if (tokenizer != NULL) {
    // Init String Tokenizer object properties.
    tokenizer->string = string;
    tokenizer->length = length;
    tokenizer->position = 0;
    tokenizer->incremental_factor = 0;
  }
  return tokenizer;
}

/** {@inheritdoc} */
struct string_tokenizer *st_create_empty(const size_t string_size) {
  // The closing NUL needs one byte more, which the largest size has no room for.
  if (string_size == SIZE_MAX) {
    return NULL;
  }
  // Create the empty string.
  char *string = malloc(string_size + sizeof(""));
  if (string == NULL) {
    return NULL;
  }
  // Init an empty JSON string.
  memset(string, ' ', string_size);
  // Write the closing NUL. st_create() reads the buffer with strlen(), which
  // must stop inside the allocation.
  string[string_size] = '\0';
  // Do the normal create.
  struct string_tokenizer *tokenizer = st_create(string);
  if (tokenizer == NULL) {
    free(string);
    return NULL;
  }
  // Set the incremental factor.
  tokenizer->incremental_factor = string_size;
  // Return the tokenizer instance.
  return tokenizer;
}

/** {@inheritdoc} */
void st_destroy(struct string_tokenizer *tokenizer) {
  free(tokenizer);
  tokenizer = NULL;
}

/** {@inheritdoc} */
void st_next_token(struct string_tokenizer *tokenizer) {
  if (tokenizer == NULL) {
    return;
  }
  // Put the cursor on the closing NUL when it is at or past the end of the
  // string: the position never goes past the end.
  if (tokenizer->position >= tokenizer->length) {
    tokenizer->position = tokenizer->length;
    return;
  }
  // Step the cursor forward over the whitespace, the characters at most 32,
  // until it lands on a character above 32 or the scan reaches the end of
  // the string. Check the bounds before the read: the read of
  // string[position] must not run past the buffer. Compare as unsigned char: a
  // character above 127 is negative in a signed char.
  do {
    // Move the cursor to the next position.
    tokenizer->position++;
  } while (tokenizer->position < tokenizer->length && (unsigned char)tokenizer->string[tokenizer->position] <= 32);
}

/** {@inheritdoc} */
char st_current_token(struct string_tokenizer *tokenizer) {
  if (tokenizer == NULL) {
    return '\0';
  }
  // The position is a public field: a caller can set it past the end of the
  // string, and the read below must not run past the buffer. Past the end,
  // return the closing NUL, the character callers test for the end.
  if (tokenizer->position > tokenizer->length) {
    return '\0';
  }
  return tokenizer->string[tokenizer->position];
}

/** {@inheritdoc} */
char *st_sub_string(struct string_tokenizer *tokenizer, const char start_delim, const char end_delim) {
  if (tokenizer == NULL) {
    return NULL;
  }
  // Get the current token in the tokenizer: the closing NUL at the end of the
  // string, and past it too.
  char token = st_current_token(tokenizer);
  // Check the start of the string. The closing NUL starts nothing, not even
  // when it is the start delimiter: there is no character after it.
  if (token == '\0' || token != start_delim) {
    // Not an string, early exit.
    return NULL;
  }
  // Move to the next token in the tokenizer.
  tokenizer->position++;
  token = st_current_token(tokenizer);
  // Calculate the length of the string.
  size_t start = tokenizer->position;
  while (token != '\0' && token != end_delim) {
    tokenizer->position++;
    token = st_current_token(tokenizer);
  }
  size_t end = tokenizer->position;
  size_t length = end - start;
  // Allocate enough space for the sub string.
  char *sub_string = malloc(length + sizeof(""));
  if (sub_string == NULL) {
    return NULL;
  }
  // Extract the sub string.
  size_t index = 0;
  for (size_t i = start; i < end; i++) {
    sub_string[index] = tokenizer->string[i];
    index++;
  }
  // Zero/null terminate sub string.
  sub_string[index] = '\0';
  // Returns the extracted substring.
  return sub_string;
}

/** {@inheritdoc} */
char *st_slice_string(struct string_tokenizer *tokenizer, const int length) {
  // A negative length asks for no slice; reject it before the size arithmetic.
  if (tokenizer == NULL || length < 0) {
    return NULL;
  }
  // The requested length as an unsigned size, for the size arithmetic below.
  size_t slice_length = (size_t)length;
  // The position must be on the string: past the end, the subtraction in the
  // check below would underflow.
  if (tokenizer->position > tokenizer->length) {
    return NULL;
  }
  // Ensure the requested length is under the limit.
  if (slice_length > (tokenizer->length - tokenizer->position)) {
    return NULL;
  }
  // Allocate enough space for the requested string.
  char *sub_string = malloc(slice_length + sizeof(""));
  if (sub_string == NULL) {
    return NULL;
  }
  // Extract the sub string.
  size_t index = 0;
  size_t end = tokenizer->position + slice_length;
  while (tokenizer->position < end) {
    sub_string[index] = tokenizer->string[tokenizer->position];
    tokenizer->position++;
    index++;
  }
  // Zero/null terminate sub string.
  sub_string[index] = '\0';
  // Returns the extracted substring.
  return sub_string;
}

/** {@inheritdoc} */
char *st_extract_numbers(struct string_tokenizer *tokenizer) {
  if (tokenizer == NULL) {
    return NULL;
  }
  // Get the current token in the tokenizer: the closing NUL at the end of the
  // string, and past it too.
  char token = st_current_token(tokenizer);
  // Calculate the length of the numeric string.
  size_t start = tokenizer->position;
  while (token != '\0' && st_is_numeric(token) == 1) {
    tokenizer->position++;
    token = st_current_token(tokenizer);
  }
  size_t end = tokenizer->position;
  size_t length = end - start;
  // Check if the string indeed contains numbers.
  if (length == 0) {
    // No number at the position: return NULL and leave the position where it
    // was, so the next read starts at the same character (#20).
    return NULL;
  }
  // Set the pointer to the previous valid numeric character.
  tokenizer->position--;
  // Allocate enough space for the string value.
  char *numbers = malloc(length + sizeof(""));
  if (numbers == NULL) {
    return NULL;
  }
  // Extract the string.
  size_t index = 0;
  for (size_t i = start; i < end; i++) {
    numbers[index] = tokenizer->string[i];
    index++;
  }
  // Zero/null terminate sub string.
  numbers[index] = '\0';
  // Returns the extracted numbers.
  return numbers;
}

/**
 * Check whether a converted numeric run is invalid.
 *
 * The run is invalid when the conversion's end pointer stops before the
 * run's closing NUL, so the run is not one number, such as "1.2.3" or "-";
 * or when the conversion overflows a double, which sets ERANGE with
 * HUGE_VAL or -HUGE_VAL. A value that underflows toward 0 stays valid, as
 * the conversion returns it.
 *
 * @param const char *end
 *   The end pointer strtod() set, on the first character after the number.
 * @param const char *numbers
 *   The numeric run the conversion read.
 * @param const size_t numbers_length
 *   The length of the numeric run.
 * @param const double converted
 *   The value the conversion returned.
 * @param const int errno_value
 *   The errno the conversion set.
 *
 * @return int
 *   Returns 1 if the run is not one number or overflows a double, otherwise
 *   0.
 */
static int double_conversion_is_invalid(const char *end, const char *numbers, const size_t numbers_length, const double converted, const int errno_value) {
  if (end != numbers + numbers_length || (errno_value == ERANGE && (converted == HUGE_VAL || converted == -HUGE_VAL))) {
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
double *st_extract_double(struct string_tokenizer *tokenizer) {
  // Extract numbers from string.
  char *numbers = st_extract_numbers(tokenizer);
  if (numbers == NULL) {
    return NULL;
  }
  // Convert the string numbers into a double value. strtod() reads as much
  // of the run as forms one number, and its end pointer says where the
  // number stops. Clear errno first: the call sets it only on a range
  // error, and a stale ERANGE would reject a valid value.
  char *end = NULL;
  errno = 0;
  double converted = strtod(numbers, &end);
  size_t numbers_length = strlen(numbers);
  // The run must be one number, and the number must fit a double: the
  // predicate names the check.
  if (double_conversion_is_invalid(end, numbers, numbers_length, converted, errno) != 0) {
    // Not one number, or an overflow: free the run and return NULL. The
    // position stays where the scan left it, as on the allocation failure
    // path (#14).
    free(numbers);
    return NULL;
  }
  size_t size = sizeof(double);
  double *value = malloc(size);
  if (value == NULL) {
    // The failed step frees everything allocated so far: the numbers string
    // must not leak on the failure path.
    free(numbers);
    return NULL;
  }
  *value = converted;
  // Free the memory used for the string numbers.
  free(numbers);
  // Return the double pointer.
  return value;
}

/** {@inheritdoc} */
int st_starts_with(struct string_tokenizer *tokenizer, const char *needle) {
  if (tokenizer == NULL || needle == NULL) {
    return 0;
  }
  // Save current tokenizer position.
  size_t original_position = tokenizer->position;
  // Get the maximum number of characters to be extracted.
  size_t length = strlen(needle);
  // Extract the slice; the API takes the length as an int, so narrow it.
  char *extracted_string = st_slice_string(tokenizer, (int)length);
  // Check if the extraction succeeded.
  if (extracted_string == NULL) {
    tokenizer->position = original_position;
    return 0;
  }
  // Check the extracted value vs the expected value.
  if (strncmp(extracted_string, needle, length) != 0) {
    tokenizer->position = original_position;
    free(extracted_string);
    return 0;
  }
  // Free the memory used for the extracted string.
  free(extracted_string);
  // Step back so the position stays on the value's last character, as
  // st_extract_numbers() and st_sub_string() leave it: the slice moved the
  // position one past the value, and the next st_next_token() would then skip
  // the character that follows the value. An empty needle matches without
  // moving the position, so step back only on a non-empty match.
  if (length > 0) {
    tokenizer->position--;
  }
  // Returns a success response.
  return 1;
}

/** {@inheritdoc} */
int *st_extract_boolean(struct string_tokenizer *tokenizer, const char *bool_value, const int int_value) {
  // Search for the bool string.
  if (st_starts_with(tokenizer, bool_value) == 0) {
    return NULL;
  }
  // Allocate space for the bool value as int.
  int *value = malloc(sizeof(int));
  if (value == NULL) {
    return NULL;
  }
  // Set the int value.
  *value = int_value;
  // Return the int pointer.
  return value;
}

/** {@inheritdoc} */
int st_expand_string(struct string_tokenizer *tokenizer, const size_t size) {
  // The room is counted from the position, so the position must be on the string.
  if (tokenizer == NULL || tokenizer->position > tokenizer->length) {
    return 1;
  }
  // Check if we have enough space in the tokenizer buffer to append the requested string.
  if (size < tokenizer->length - tokenizer->position) {
    // The buffer already has enough space for the requested string size.
    return 0;
  }
  // Determine the size to add to the buffer.
  size_t add_size = size > tokenizer->incremental_factor ? size : tokenizer->incremental_factor;
  // The new length and its closing NUL must fit a size_t.
  if (add_size >= SIZE_MAX - tokenizer->length) {
    return 1;
  }
  size_t new_length = tokenizer->length + add_size;
  // Add more space to the buffer.
  char *string = realloc(tokenizer->string, new_length + sizeof(""));
  if (string == NULL) {
    // Failed to add more space.
    return 1;
  }
  // Close the buffer: the functions read up to the length, and a NUL there.
  string[new_length] = '\0';
  // Update the buffer string and the length.
  tokenizer->string = string;
  tokenizer->length = new_length;
  tokenizer->incremental_factor = add_size;
  // String size expansion completed.
  return 0;
}

/** {@inheritdoc} */
int st_append_string(struct string_tokenizer *tokenizer, const char *string) {
  // st_expand_string() refuses a tokenizer that is NULL.
  if (string == NULL) {
    return 1;
  }
  // Get the length of the string to append.
  size_t length = strlen(string);
  // Check if we have enough space in the tokenizer buffer to append the given string.
  if (st_expand_string(tokenizer, length) != 0) {
    return 1;
  }
  // Copy values to the tokenizer buffer.
  size_t index = 0;
  size_t end = tokenizer->position + length;
  while (tokenizer->position < end) {
    tokenizer->string[tokenizer->position] = string[index];
    tokenizer->position++;
    index++;
  }
  // Zero/null terminate the tokenizer string.
  tokenizer->string[tokenizer->position] = '\0';
  // Append string completed.
  return 0;
}

/** {@inheritdoc} */
int st_append_quoted_string(struct string_tokenizer *tokenizer, const char *string) {
  // Refuse a missing text before the first quote is written.
  if (string == NULL) {
    return 1;
  }
  if (st_append_string(tokenizer, "\"") != 0) {
    return 1;
  }
  if (st_append_string(tokenizer, string) != 0) {
    return 1;
  }
  if (st_append_string(tokenizer, "\"") != 0) {
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
int st_append_double(struct string_tokenizer *tokenizer, const double *value) {
  if (value == NULL) {
    return 1;
  }
  // Buffer to hold the converted double value as a string.
  char string[DOUBLE_STRING_MAX_SIZE];
  // Convert the double to its decimal text. DBL_DECIMAL_DIG significant
  // digits always read back as the same value through strtod(): the text
  // keeps the full precision of a double.
  int written = snprintf(string, sizeof(string), "%.*g", DBL_DECIMAL_DIG, *value);
  // Check the conversion: a negative count is an encoding error, and a count
  // of the buffer size or more means the text was truncated.
  if (written < 0 || written >= (int)sizeof(string)) {
    return 1;
  }
  // Append the string to the tokenizer.
  return st_append_string(tokenizer, string);
}
