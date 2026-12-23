#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/strutils.h"
#include "string_tokenizer_limits_unit_tests.h"

/**
 * The size of the buffers that the checks let grow.
 */
#define SMALL_BUFFER_SIZE 4

/**
 * The last character that counts as white space: the space itself.
 */
#define LAST_WHITE_SPACE 32

/**
 * Frees a tokenizer and the buffer that it reads.
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer; its string comes from allocator_allocate().
 */
static void destroy_with_string(struct string_tokenizer *tokenizer) {
  if (tokenizer == NULL) {
    return;
  }
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
}

/**
 * Checks a text appended to a buffer that is full: the block must have room for
 * the text and for the closing NUL.
 *
 * The sanitizers and Valgrind see a byte that is written after the block; the
 * content alone would look right.
 *
 * @return int
 *   The number of failures.
 */
static int check_append_to_a_full_buffer(void) {
  char *text = st_copy_string("abc");
  struct string_tokenizer *tokenizer = st_create(text);
  if (tokenizer == NULL) {
    allocator_free(text);
    return unit_test_report("st_append_string()", 0, "a tokenizer for the full buffer");
  }
  tokenizer->position = tokenizer->length;
  int status = st_append_string(tokenizer, "def");
  int content_is_right = (strcmp(tokenizer->string, "abcdef") == 0);
  int failures = unit_test_report("st_append_string()", status == 0 && content_is_right == 1, "a full buffer grows for the appended text");

  // Nothing to append: the closing NUL is written again, inside the block.
  tokenizer->position = tokenizer->length;
  status = st_append_string(tokenizer, "");
  content_is_right = (strcmp(tokenizer->string, "abcdef") == 0);
  failures += unit_test_report("st_append_string()", status == 0 && content_is_right == 1, "an empty text changes nothing at the end of a full buffer");
  destroy_with_string(tokenizer);
  return failures;
}

/**
 * Checks the end of a buffer that has grown: there is a closing NUL at length,
 * as in a buffer that never grew.
 *
 * @return int
 *   The number of failures.
 */
static int check_end_of_a_grown_buffer(void) {
  struct string_tokenizer *tokenizer = st_create_empty(SMALL_BUFFER_SIZE);
  if (tokenizer == NULL) {
    return unit_test_report("st_append_string()", 0, "a tokenizer for the buffer that grows");
  }
  int status = st_append_string(tokenizer, "ten bytes.");
  tokenizer->position = tokenizer->length;
  char last = st_current_token(tokenizer);
  int failures = unit_test_report("st_append_string()", status == 0 && last == '\0', "a buffer that has grown ends with a NUL");
  destroy_with_string(tokenizer);
  return failures;
}

/**
 * Checks which characters st_next_token() skips: those up to the space, and none
 * above it, also not the ones above 127, which are negative in a signed char.
 *
 * @return int
 *   The number of failures.
 */
static int check_white_space_for_every_byte(void) {
  int failures = 0;
  for (int byte = 1; byte <= UCHAR_MAX; byte++) {
    // The byte stands between two letters: the step from the first one ends on
    // the byte, or on the second letter when the byte is white space.
    char text[] = {'a', (char)(unsigned char)byte, 'b', '\0'};
    struct string_tokenizer *tokenizer = st_create(text);
    if (tokenizer == NULL) {
      return failures + unit_test_report("st_next_token()", 0, "a tokenizer for three characters");
    }
    st_next_token(tokenizer);
    size_t expected_position = (byte <= LAST_WHITE_SPACE) ? 2 : 1;
    if (tokenizer->position != expected_position) {
      printf("[Failed] After the byte %d the position is %zu, expected %zu.\n", byte, tokenizer->position, expected_position);
      failures++;
    }
    st_destroy(tokenizer);
  }
  return failures + unit_test_report("st_next_token()", failures == 0, "only the characters up to the space are skipped");
}

/**
 * Checks a step from the end of a text, and from a place behind it: both end on
 * the closing NUL.
 *
 * @return int
 *   The number of failures.
 */
static int check_step_from_the_end(void) {
  char text[] = "ab";
  struct string_tokenizer *tokenizer = st_create(text);
  if (tokenizer == NULL) {
    return unit_test_report("st_next_token()", 0, "a tokenizer for two characters");
  }
  tokenizer->position = 2;
  st_next_token(tokenizer);
  int failures = unit_test_report("st_next_token()", tokenizer->position == 2, "a step from the end stays there");
  tokenizer->position = 5;
  st_next_token(tokenizer);
  failures += unit_test_report("st_next_token()", tokenizer->position == 2, "a step from behind the end goes back to it");
  st_destroy(tokenizer);
  return failures;
}

/**
 * Checks that a buffer refuses to grow by a size, and stays as it is.
 *
 * @param size_t position
 *   Where the tokenizer stands.
 * @param size_t size
 *   The size to ask for.
 * @param const char *check_name
 *   What the check looks at.
 *
 * @return int
 *   The number of failures.
 */
static int check_refused_expansion(size_t position, size_t size, const char *check_name) {
  struct string_tokenizer *tokenizer = st_create_empty(SMALL_BUFFER_SIZE);
  if (tokenizer == NULL) {
    return unit_test_report("st_expand_string()", 0, "a tokenizer for the buffer that must not grow");
  }
  tokenizer->position = position;
  int status = st_expand_string(tokenizer, size);
  int size_is_same = (tokenizer->length == SMALL_BUFFER_SIZE && tokenizer->incremental_factor == SMALL_BUFFER_SIZE);
  int failures = unit_test_report("st_expand_string()", status == 1 && size_is_same == 1 && tokenizer->position == position, check_name);
  destroy_with_string(tokenizer);
  return failures;
}

/**
 * Checks the sizes that no block can have: the sums must not wrap around to a
 * small number.
 *
 * @return int
 *   The number of failures.
 */
static int check_sizes_near_the_largest(void) {
  int failures = check_refused_expansion(3, SIZE_MAX - 1, "position + size would wrap around");
  failures += check_refused_expansion(0, SIZE_MAX - 1, "length + size would wrap around");
  failures += check_refused_expansion(0, SIZE_MAX, "the largest size is refused");
  // The new length would be SIZE_MAX, and the closing NUL has no place then.
  failures += check_refused_expansion(0, SIZE_MAX - SMALL_BUFFER_SIZE, "a new length of SIZE_MAX is refused");
  return failures;
}

/**
 * Checks st_starts_with() from a position behind the end, and with a word that
 * goes on after the end: a caller can make the text shorter with its length.
 *
 * @return int
 *   The number of failures.
 */
static int check_start_behind_the_end(void) {
  char text[] = "ab";
  struct string_tokenizer *tokenizer = st_create(text);
  if (tokenizer == NULL) {
    return unit_test_report("st_starts_with()", 0, "a tokenizer for two characters");
  }
  tokenizer->position = 5;
  const int found = st_starts_with(tokenizer, "a");
  int failures = unit_test_report("st_starts_with()", found == 0 && tokenizer->position == 5, "nothing starts behind the end, and the position stays");
  tokenizer->position = 0;
  tokenizer->length = 1;
  const int found_longer = st_starts_with(tokenizer, "ab");
  failures += unit_test_report("st_starts_with()", found_longer == 0 && tokenizer->position == 0, "a word that goes on after the end isn't found");
  st_destroy(tokenizer);
  return failures;
}

/**
 * Checks a position past the end: there is no room to count from there.
 *
 * @return int
 *   The number of failures.
 */
static int check_expansion_past_the_end(void) {
  return check_refused_expansion(SMALL_BUFFER_SIZE + 1, 1, "a position past the end is refused");
}

/**
 * Checks that no buffer of SIZE_MAX characters is created: with its closing NUL
 * it would need one byte more than a size can say.
 *
 * @return int
 *   The number of failures.
 */
static int check_largest_empty_string(void) {
  struct string_tokenizer *tokenizer = st_create_empty(SIZE_MAX);
  int failures = unit_test_report("st_create_empty()", tokenizer == NULL, "an empty string of SIZE_MAX characters is refused");
  destroy_with_string(tokenizer);
  return failures;
}

/**
 * Checks the functions that read, without a tokenizer.
 *
 * @return int
 *   The number of failures.
 */
static int check_reading_without_a_tokenizer(void) {
  // The call has no result: it must only come back.
  st_next_token(NULL);
  char token = st_current_token(NULL);
  int failures = unit_test_report("st_current_token()", token == '\0', "without a tokenizer");
  char *text = st_sub_string(NULL, '"', '"');
  failures += unit_test_report("st_sub_string()", text == NULL, "without a tokenizer");
  text = st_slice_string(NULL, 1);
  failures += unit_test_report("st_slice_string()", text == NULL, "without a tokenizer");
  text = st_extract_numbers(NULL);
  failures += unit_test_report("st_extract_numbers()", text == NULL, "without a tokenizer");
  double *number = st_extract_double(NULL);
  failures += unit_test_report("st_extract_double()", number == NULL, "without a tokenizer");
  int *boolean = st_extract_boolean(NULL, "true", 1);
  failures += unit_test_report("st_extract_boolean()", boolean == NULL, "without a tokenizer");
  int found = st_starts_with(NULL, "true");
  failures += unit_test_report("st_starts_with()", found == 0, "without a tokenizer");
  return failures;
}

/**
 * Checks the functions that write, without a tokenizer.
 *
 * @return int
 *   The number of failures.
 */
static int check_writing_without_a_tokenizer(void) {
  const double number = 1.5;
  int status = st_expand_string(NULL, 1);
  int failures = unit_test_report("st_expand_string()", status == 1, "without a tokenizer");
  status = st_append_string(NULL, "a");
  failures += unit_test_report("st_append_string()", status == 1, "without a tokenizer");
  status = st_append_quoted_string(NULL, "a");
  failures += unit_test_report("st_append_quoted_string()", status == 1, "without a tokenizer");
  status = st_append_double(NULL, &number);
  failures += unit_test_report("st_append_double()", status == 1, "without a tokenizer");
  return failures;
}

/**
 * Checks each function that takes a second pointer, with NULL for it: it fails,
 * and the tokenizer stays as it is.
 *
 * @return int
 *   The number of failures.
 */
static int check_null_for_the_other_pointer(void) {
  struct string_tokenizer *tokenizer = st_create_empty(SMALL_BUFFER_SIZE);
  if (tokenizer == NULL) {
    return unit_test_report("the functions of a tokenizer", 0, "a tokenizer for the calls with NULL");
  }
  int found = st_starts_with(tokenizer, NULL);
  int failures = unit_test_report("st_starts_with()", found == 0, "without a text to look for");
  int *boolean = st_extract_boolean(tokenizer, NULL, 1);
  failures += unit_test_report("st_extract_boolean()", boolean == NULL, "without a text to look for");
  int status = st_append_string(tokenizer, NULL);
  failures += unit_test_report("st_append_string()", status == 1, "without a text");
  status = st_append_quoted_string(tokenizer, NULL);
  failures += unit_test_report("st_append_quoted_string()", status == 1, "without a text");
  status = st_append_double(tokenizer, NULL);
  failures += unit_test_report("st_append_double()", status == 1, "without a number");
  int text_is_same = (strcmp(tokenizer->string, "    ") == 0);
  failures += unit_test_report("the functions of a tokenizer", tokenizer->position == 0 && text_is_same == 1, "the refused calls left the tokenizer as it was");
  destroy_with_string(tokenizer);

  // The conversion says with errno that it failed, as for every other text.
  errno = 0;
  long double converted = st_stold(NULL);
  failures += unit_test_report("st_stold()", converted == 0.0L && errno == EINVAL, "without a text");
  return failures;
}

/** {@inheritdoc} */
int run_string_tokenizer_limits_unit_tests(void) {
  printf("------------ String Tokenizer Limits. ------------\n");
  int failures = check_append_to_a_full_buffer();
  failures += check_end_of_a_grown_buffer();
  failures += check_white_space_for_every_byte();
  failures += check_step_from_the_end();
  failures += check_sizes_near_the_largest();
  failures += check_expansion_past_the_end();
  failures += check_start_behind_the_end();
  failures += check_largest_empty_string();
  failures += check_reading_without_a_tokenizer();
  failures += check_writing_without_a_tokenizer();
  failures += check_null_for_the_other_pointer();
  if (failures > 0) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
