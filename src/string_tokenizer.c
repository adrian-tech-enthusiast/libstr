/**
 * @file string_tokenizer.c
 * @brief Read a text piece by piece, and build one that grows.
 */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/strutils.h"

/**
 * The last character that st_next_token() skips: the space. The tab, the line ends
 * and the other control characters come before it.
 */
#define LAST_BLANK 32

/** {@inheritdoc} */
struct string_tokenizer *st_create(char *string) {
  if (string == NULL || string[0] == '\0') {
    return NULL;
  }
  struct string_tokenizer *tokenizer = allocator_allocate(1, sizeof(*tokenizer));
  if (tokenizer == NULL) {
    return NULL;
  }
  tokenizer->string = string;
  tokenizer->length = strlen(string);
  tokenizer->position = 0;
  tokenizer->incremental_factor = 0;
  return tokenizer;
}

/** {@inheritdoc} */
struct string_tokenizer *st_create_empty(size_t string_size) {
  // One byte more for the closing NUL. For the largest size that wraps around to 0,
  // which the allocator refuses.
  char *string = allocator_allocate(string_size + 1, sizeof(char));
  if (string == NULL) {
    return NULL;
  }
  // st_create() measures the string, so there must be no NUL before its end.
  memset(string, ' ', string_size);
  string[string_size] = '\0';
  struct string_tokenizer *tokenizer = st_create(string);
  if (tokenizer == NULL) {
    allocator_free(string);
    return NULL;
  }
  tokenizer->incremental_factor = string_size;
  return tokenizer;
}

/** {@inheritdoc} */
void st_destroy(struct string_tokenizer *tokenizer) {
  allocator_free(tokenizer);
}

/**
 * Tell whether a character is one that st_next_token() skips.
 *
 * @param char character
 *   The character.
 *
 * @return int
 *   1 for a space or a control character, otherwise 0.
 */
static int is_blank(char character) {
  // A character above 127 is negative in a signed char.
  return (unsigned char)character <= LAST_BLANK;
}

/** {@inheritdoc} */
void st_next_token(struct string_tokenizer *tokenizer) {
  if (tokenizer == NULL) {
    return;
  }
  // A caller can set the position past the end. It comes back to the closing NUL.
  if (tokenizer->position >= tokenizer->length) {
    tokenizer->position = tokenizer->length;
    return;
  }
  do {
    tokenizer->position++;
  } while (tokenizer->position < tokenizer->length && is_blank(tokenizer->string[tokenizer->position]));
}

/** {@inheritdoc} */
char st_current_token(struct string_tokenizer *tokenizer) {
  // A caller can set the position past the end, where nothing may be read.
  if (tokenizer == NULL || tokenizer->position > tokenizer->length) {
    return '\0';
  }
  return tokenizer->string[tokenizer->position];
}

/**
 * Move the position to the next place of a character, or to the closing NUL when it
 * never comes.
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance.
 * @param char wanted
 *   The character. The search starts at the position itself.
 */
static void move_to_character(struct string_tokenizer *tokenizer, char wanted) {
  char character = st_current_token(tokenizer);
  while (character != '\0' && character != wanted) {
    tokenizer->position++;
    character = st_current_token(tokenizer);
  }
}

/** {@inheritdoc} */
char *st_sub_string(struct string_tokenizer *tokenizer, char start_delim, char end_delim) {
  // The closing NUL starts nothing, also when it is the start delimiter: no character
  // follows it. A missing tokenizer gives a NUL too.
  char first = st_current_token(tokenizer);
  if (first == '\0' || first != start_delim) {
    return NULL;
  }
  size_t original_position = tokenizer->position;
  size_t start = original_position + 1;
  tokenizer->position = start;
  move_to_character(tokenizer, end_delim);
  // The closing NUL can be the end delimiter itself. Otherwise nothing is closed there.
  char last = st_current_token(tokenizer);
  if (last != end_delim) {
    tokenizer->position = original_position;
    return NULL;
  }
  return st_copy_characters(&tokenizer->string[start], tokenizer->position - start);
}

/**
 * Tell whether the string has a number of characters from the position on.
 *
 * @param const struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance.
 * @param size_t count
 *   The number of characters.
 *
 * @return int
 *   1 when there are as many. 0 when there are fewer, or the position is past the end
 *   of the string.
 */
static int has_characters(const struct string_tokenizer *tokenizer, size_t count) {
  // Past the end, the subtraction would wrap around.
  if (tokenizer->position > tokenizer->length) {
    return 0;
  }
  return count <= tokenizer->length - tokenizer->position;
}

/** {@inheritdoc} */
char *st_slice_string(struct string_tokenizer *tokenizer, int length) {
  if (tokenizer == NULL || length < 0) {
    return NULL;
  }
  size_t count = (size_t)length;
  if (!has_characters(tokenizer, count)) {
    return NULL;
  }
  char *slice = st_copy_characters(&tokenizer->string[tokenizer->position], count);
  if (slice != NULL) {
    tokenizer->position += count;
  }
  return slice;
}

/**
 * Move the position behind the numeric characters that start there.
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance.
 */
static void move_behind_numeric(struct string_tokenizer *tokenizer) {
  char character = st_current_token(tokenizer);
  while (st_is_numeric(character)) {
    tokenizer->position++;
    character = st_current_token(tokenizer);
  }
}

/** {@inheritdoc} */
char *st_extract_numbers(struct string_tokenizer *tokenizer) {
  if (tokenizer == NULL) {
    return NULL;
  }
  size_t start = tokenizer->position;
  move_behind_numeric(tokenizer);
  size_t length = tokenizer->position - start;
  if (length == 0) {
    return NULL;
  }
  // The position stays on the last character that was taken.
  tokenizer->position--;
  return st_copy_characters(&tokenizer->string[start], length);
}

/**
 * Read the text of a number, and free it.
 *
 * @param char *numbers
 *   The text, a block of the allocator.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return int
 *   0 on success. 1 when st_parse_double() refuses the text.
 */
static int read_and_free(char *numbers, double *value_out) {
  int status = st_parse_double(numbers, value_out);
  allocator_free(numbers);
  return status;
}

/** {@inheritdoc} */
double *st_extract_double(struct string_tokenizer *tokenizer) {
  char *numbers = st_extract_numbers(tokenizer);
  if (numbers == NULL) {
    return NULL;
  }
  double number = 0.0;
  if (read_and_free(numbers, &number) != 0) {
    return NULL;
  }
  double *value = allocator_allocate(1, sizeof(*value));
  if (value != NULL) {
    *value = number;
  }
  return value;
}

/** {@inheritdoc} */
int st_starts_with(struct string_tokenizer *tokenizer, const char *needle) {
  if (tokenizer == NULL || needle == NULL) {
    return 0;
  }
  size_t length = strlen(needle);
  if (!has_characters(tokenizer, length)) {
    return 0;
  }
  if (strncmp(&tokenizer->string[tokenizer->position], needle, length) != 0) {
    return 0;
  }
  // The position stays on the last character that was taken. An empty needle takes
  // none.
  if (length > 0) {
    tokenizer->position += length - 1;
  }
  return 1;
}

/** {@inheritdoc} */
int *st_extract_boolean(struct string_tokenizer *tokenizer, const char *bool_value, int int_value) {
  if (!st_starts_with(tokenizer, bool_value)) {
    return NULL;
  }
  int *value = allocator_allocate(1, sizeof(*value));
  if (value != NULL) {
    *value = int_value;
  }
  return value;
}

/**
 * Make the string longer.
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance. It changes on success only.
 * @param size_t added_length
 *   The number of characters to add. Nobody has written them yet.
 *
 * @return int
 *   0 on success. 1 when the length is too large for a block, or the memory is
 *   missing.
 */
static int grow_string(struct string_tokenizer *tokenizer, size_t added_length) {
  // The new length and its closing NUL must fit a size_t.
  if (added_length >= SIZE_MAX - tokenizer->length) {
    return 1;
  }
  size_t new_length = tokenizer->length + added_length;
  char *string = allocator_resize(tokenizer->string, new_length + 1, sizeof(char));
  if (string == NULL) {
    return 1;
  }
  // The functions read up to the length, and find a NUL there.
  string[new_length] = '\0';
  tokenizer->string = string;
  tokenizer->length = new_length;
  tokenizer->incremental_factor = added_length;
  return 0;
}

/** {@inheritdoc} */
int st_expand_string(struct string_tokenizer *tokenizer, size_t size) {
  // The room is counted from the position, so the position must be on the string.
  if (tokenizer == NULL || tokenizer->position > tokenizer->length) {
    return 1;
  }
  if (size < tokenizer->length - tokenizer->position) {
    return 0;
  }
  size_t added_length = tokenizer->incremental_factor;
  if (size > added_length) {
    added_length = size;
  }
  return grow_string(tokenizer, added_length);
}

/** {@inheritdoc} */
int st_append_string(struct string_tokenizer *tokenizer, const char *string) {
  if (string == NULL) {
    return 1;
  }
  // It refuses a tokenizer that is NULL.
  size_t length = strlen(string);
  if (st_expand_string(tokenizer, length) != 0) {
    return 1;
  }
  memcpy(&tokenizer->string[tokenizer->position], string, length);
  tokenizer->position += length;
  tokenizer->string[tokenizer->position] = '\0';
  return 0;
}

/** {@inheritdoc} */
int st_append_quoted_string(struct string_tokenizer *tokenizer, const char *string) {
  // Refuse a missing text before the first quote is written.
  if (string == NULL) {
    return 1;
  }
  if (st_append_string(tokenizer, "\"") != 0 || st_append_string(tokenizer, string) != 0) {
    return 1;
  }
  return st_append_string(tokenizer, "\"");
}

/** {@inheritdoc} */
int st_append_double(struct string_tokenizer *tokenizer, const double *value) {
  if (value == NULL) {
    return 1;
  }
  // The size is enough for every double, so the text always fits.
  char string[ST_DOUBLE_TEXT_SIZE];
  (void)st_write_double(*value, string, sizeof(string));
  return st_append_string(tokenizer, string);
}
