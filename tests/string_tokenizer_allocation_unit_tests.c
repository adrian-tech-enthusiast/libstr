#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/strutils.h"
#include "string_tokenizer_allocation_unit_tests.h"
#include "malloc_wrapper.h"

/**
 * These checks need the allocation wrapper, which only the build that defines
 * LIBSTR_TEST_MALLOC_WRAPPER and links the test app with -Wl,--wrap=malloc
 * -Wl,--wrap=realloc provides (see tests/malloc_wrapper.c); every other build
 * compiles them away.
 */
#ifdef LIBSTR_TEST_MALLOC_WRAPPER

/**
 * Check that st_sub_string() returns NULL when one of its allocations fails.
 *
 * The check counts the allocations of one successful call, then fails each of
 * those calls in turn and requires NULL back: st_sub_string() writes through
 * its malloc result, so an unchecked allocation would crash the test app
 * instead of failing cleanly (#14). Each failed call runs on a fresh
 * tokenizer, because the successful call moved the position and every failed
 * call must start at the same point.
 *
 * @return int
 *   Returns EXIT_SUCCESS if every failing allocation returns NULL and the
 *   successful call extracts the sub string, otherwise EXIT_FAILURE.
 */
static int check_st_sub_string_allocation_failures(void) {
  // The string to extract from: a key between double quotes, as the JSON
  // decoder holds it.
  char string_value[] = "\"key\"";
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    printf("[Failed] st_sub_string allocation check: the tokenizer could not be created.\n");
    return EXIT_FAILURE;
  }
  // Count the allocations of one successful call, no failing call armed.
  malloc_wrapper_reset();
  char *sub_string = st_sub_string(tokenizer, '"', '"');
  int allocation_count = malloc_wrapper_call_count();
  // The successful call must extract the key between the quotes.
  if (sub_string == NULL || strcmp(sub_string, "key") != 0) {
    printf("[Failed] st_sub_string allocation check: the successful call did not extract 'key'.\n");
    if (sub_string != NULL) {
      free(sub_string);
    }
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // The caller owns the extracted sub string: free it.
  free(sub_string);
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);

  // Fail each allocation in turn; the extraction must return NULL every time.
  for (int call_to_fail = 1; call_to_fail <= allocation_count; ++call_to_fail) {
    // A fresh tokenizer per failed call: every call starts at position 0.
    struct string_tokenizer *failed_tokenizer = st_create(string_value);
    if (failed_tokenizer == NULL) {
      printf("[Failed] st_sub_string allocation check: the tokenizer could not be created.\n");
      return EXIT_FAILURE;
    }
    // Arm the failure on the call under test.
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    char *failed_sub_string = st_sub_string(failed_tokenizer, '"', '"');
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    // The extraction must return NULL: the failed allocation is checked.
    if (failed_sub_string != NULL) {
      printf("[Failed] st_sub_string allocation check: returned a sub string with its %d-th allocation failing.\n", call_to_fail);
      free(failed_sub_string);
      st_destroy(failed_tokenizer);
      return EXIT_FAILURE;
    }
    // Destroy the tokenizer; the test string is on the stack, so it is not freed.
    st_destroy(failed_tokenizer);
  }
  // Print success message.
  printf("[Passed] st_sub_string returned NULL for each of its %d allocations failing in turn.\n", allocation_count);
  return EXIT_SUCCESS;
}

/**
 * Check that st_slice_string() returns NULL when one of its allocations fails.
 *
 * The check counts the allocations of one successful call, then fails each of
 * those calls in turn and requires NULL back: st_slice_string() writes
 * through its malloc result, so an unchecked allocation would crash the test
 * app instead of failing cleanly (#14). Each failed call runs on a fresh
 * tokenizer, because the successful call moved the position and every failed
 * call must start at the same point.
 *
 * @return int
 *   Returns EXIT_SUCCESS if every failing allocation returns NULL and the
 *   successful call extracts the slice, otherwise EXIT_FAILURE.
 */
static int check_st_slice_string_allocation_failures(void) {
  // The string to slice: the first two characters are the slice under test.
  char string_value[] = "abcdef";
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    printf("[Failed] st_slice_string allocation check: the tokenizer could not be created.\n");
    return EXIT_FAILURE;
  }
  // Count the allocations of one successful call, no failing call armed.
  malloc_wrapper_reset();
  char *slice = st_slice_string(tokenizer, 2);
  int allocation_count = malloc_wrapper_call_count();
  // The successful call must extract the first two characters.
  if (slice == NULL || strcmp(slice, "ab") != 0) {
    printf("[Failed] st_slice_string allocation check: the successful call did not extract 'ab'.\n");
    if (slice != NULL) {
      free(slice);
    }
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // The caller owns the extracted slice: free it.
  free(slice);
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);

  // Fail each allocation in turn; the slice must return NULL every time.
  for (int call_to_fail = 1; call_to_fail <= allocation_count; ++call_to_fail) {
    // A fresh tokenizer per failed call: every call starts at position 0.
    struct string_tokenizer *failed_tokenizer = st_create(string_value);
    if (failed_tokenizer == NULL) {
      printf("[Failed] st_slice_string allocation check: the tokenizer could not be created.\n");
      return EXIT_FAILURE;
    }
    // Arm the failure on the call under test.
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    char *failed_slice = st_slice_string(failed_tokenizer, 2);
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    // The slice must return NULL: the failed allocation is checked.
    if (failed_slice != NULL) {
      printf("[Failed] st_slice_string allocation check: returned a slice with its %d-th allocation failing.\n", call_to_fail);
      free(failed_slice);
      st_destroy(failed_tokenizer);
      return EXIT_FAILURE;
    }
    // Destroy the tokenizer; the test string is on the stack, so it is not freed.
    st_destroy(failed_tokenizer);
  }
  // Print success message.
  printf("[Passed] st_slice_string returned NULL for each of its %d allocations failing in turn.\n", allocation_count);
  return EXIT_SUCCESS;
}

/**
 * Check that st_extract_numbers() returns NULL when one of its allocations fails.
 *
 * The check counts the allocations of one successful call, then fails each of
 * those calls in turn and requires NULL back: st_extract_numbers() writes
 * through its malloc result, so an unchecked allocation would crash the test
 * app instead of failing cleanly (#14). Each failed call runs on a fresh
 * tokenizer, because the successful call moved the position and every failed
 * call must start at the same point.
 *
 * @return int
 *   Returns EXIT_SUCCESS if every failing allocation returns NULL and the
 *   successful call extracts the numbers, otherwise EXIT_FAILURE.
 */
static int check_st_extract_numbers_allocation_failures(void) {
  // The string to extract from: a number stopped by the comma.
  char string_value[] = "123,";
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    printf("[Failed] st_extract_numbers allocation check: the tokenizer could not be created.\n");
    return EXIT_FAILURE;
  }
  // Count the allocations of one successful call, no failing call armed.
  malloc_wrapper_reset();
  char *numbers = st_extract_numbers(tokenizer);
  int allocation_count = malloc_wrapper_call_count();
  // The successful call must extract the number.
  if (numbers == NULL || strcmp(numbers, "123") != 0) {
    printf("[Failed] st_extract_numbers allocation check: the successful call did not extract '123'.\n");
    if (numbers != NULL) {
      free(numbers);
    }
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // The caller owns the extracted numbers: free them.
  free(numbers);
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);

  // Fail each allocation in turn; the extraction must return NULL every time.
  for (int call_to_fail = 1; call_to_fail <= allocation_count; ++call_to_fail) {
    // A fresh tokenizer per failed call: every call starts at position 0.
    struct string_tokenizer *failed_tokenizer = st_create(string_value);
    if (failed_tokenizer == NULL) {
      printf("[Failed] st_extract_numbers allocation check: the tokenizer could not be created.\n");
      return EXIT_FAILURE;
    }
    // Arm the failure on the call under test.
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    char *failed_numbers = st_extract_numbers(failed_tokenizer);
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    // The extraction must return NULL: the failed allocation is checked.
    if (failed_numbers != NULL) {
      printf("[Failed] st_extract_numbers allocation check: returned numbers with its %d-th allocation failing.\n", call_to_fail);
      free(failed_numbers);
      st_destroy(failed_tokenizer);
      return EXIT_FAILURE;
    }
    // Destroy the tokenizer; the test string is on the stack, so it is not freed.
    st_destroy(failed_tokenizer);
  }
  // Print success message.
  printf("[Passed] st_extract_numbers returned NULL for each of its %d allocations failing in turn.\n", allocation_count);
  return EXIT_SUCCESS;
}

/**
 * Check that st_extract_double() returns NULL when one of its allocations fails.
 *
 * The check counts the allocations of one successful call, then fails each of
 * those calls in turn and requires NULL back: the extraction allocates the
 * numbers string and then the double, and st_extract_double() writes through
 * the malloc result, so an unchecked allocation would crash the test app
 * instead of failing cleanly (#14). Failing the second call also runs the
 * path that frees the numbers string, which must not leak it. Each failed
 * call runs on a fresh tokenizer, because the successful call moved the
 * position and every failed call must start at the same point.
 *
 * @return int
 *   Returns EXIT_SUCCESS if every failing allocation returns NULL and the
 *   successful call extracts the value, otherwise EXIT_FAILURE.
 */
static int check_st_extract_double_allocation_failures(void) {
  // The string to extract from: a number stopped by the comma.
  char string_value[] = "12.5,";
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    printf("[Failed] st_extract_double allocation check: the tokenizer could not be created.\n");
    return EXIT_FAILURE;
  }
  // Count the allocations of one successful call, no failing call armed.
  malloc_wrapper_reset();
  double *value = st_extract_double(tokenizer);
  int allocation_count = malloc_wrapper_call_count();
  // The successful call must extract the number 12.5.
  if (value == NULL || *value != 12.5) {
    printf("[Failed] st_extract_double allocation check: the successful call did not extract 12.5.\n");
    if (value != NULL) {
      free(value);
    }
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // The caller owns the extracted value: free it.
  free(value);
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);

  // Fail each allocation in turn; the extraction must return NULL every time.
  for (int call_to_fail = 1; call_to_fail <= allocation_count; ++call_to_fail) {
    // A fresh tokenizer per failed call: every call starts at position 0.
    struct string_tokenizer *failed_tokenizer = st_create(string_value);
    if (failed_tokenizer == NULL) {
      printf("[Failed] st_extract_double allocation check: the tokenizer could not be created.\n");
      return EXIT_FAILURE;
    }
    // Arm the failure on the call under test.
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    double *failed_value = st_extract_double(failed_tokenizer);
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    // The extraction must return NULL: the failed allocation is checked.
    if (failed_value != NULL) {
      printf("[Failed] st_extract_double allocation check: returned a value with its %d-th allocation failing.\n", call_to_fail);
      free(failed_value);
      st_destroy(failed_tokenizer);
      return EXIT_FAILURE;
    }
    // Destroy the tokenizer; the test string is on the stack, so it is not freed.
    st_destroy(failed_tokenizer);
  }
  // Print success message.
  printf("[Passed] st_extract_double returned NULL for each of its %d allocations failing in turn.\n", allocation_count);
  return EXIT_SUCCESS;
}

/**
 * Check that st_extract_boolean() returns NULL when one of its allocations fails.
 *
 * The check counts the allocations of one successful call, then fails each of
 * those calls in turn and requires NULL back: the match slices the string
 * through st_slice_string() and then allocates the int, and
 * st_extract_boolean() writes through the malloc result, so an unchecked
 * allocation would crash the test app instead of failing cleanly (#14).
 * Each failed call runs on a fresh tokenizer, because the successful call
 * moved the position and every failed call must start at the same point.
 *
 * @return int
 *   Returns EXIT_SUCCESS if every failing allocation returns NULL and the
 *   successful call extracts the value, otherwise EXIT_FAILURE.
 */
static int check_st_extract_boolean_allocation_failures(void) {
  // The string to extract from: a boolean stopped by the comma.
  char string_value[] = "true,";
  // Create the tokenizer over the test string.
  struct string_tokenizer *tokenizer = st_create(string_value);
  if (tokenizer == NULL) {
    printf("[Failed] st_extract_boolean allocation check: the tokenizer could not be created.\n");
    return EXIT_FAILURE;
  }
  // Count the allocations of one successful call, no failing call armed.
  malloc_wrapper_reset();
  int *value = st_extract_boolean(tokenizer, "true", 1);
  int allocation_count = malloc_wrapper_call_count();
  // The successful call must extract the boolean as 1.
  if (value == NULL || *value != 1) {
    printf("[Failed] st_extract_boolean allocation check: the successful call did not extract 1.\n");
    if (value != NULL) {
      free(value);
    }
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // The caller owns the extracted value: free it.
  free(value);
  // Destroy the tokenizer; the test string is on the stack, so it is not freed.
  st_destroy(tokenizer);

  // Fail each allocation in turn; the extraction must return NULL every time.
  for (int call_to_fail = 1; call_to_fail <= allocation_count; ++call_to_fail) {
    // A fresh tokenizer per failed call: every call starts at position 0.
    struct string_tokenizer *failed_tokenizer = st_create(string_value);
    if (failed_tokenizer == NULL) {
      printf("[Failed] st_extract_boolean allocation check: the tokenizer could not be created.\n");
      return EXIT_FAILURE;
    }
    // Arm the failure on the call under test.
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    int *failed_value = st_extract_boolean(failed_tokenizer, "true", 1);
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    // The extraction must return NULL: the failed allocation is checked.
    if (failed_value != NULL) {
      printf("[Failed] st_extract_boolean allocation check: returned a value with its %d-th allocation failing.\n", call_to_fail);
      free(failed_value);
      st_destroy(failed_tokenizer);
      return EXIT_FAILURE;
    }
    // Destroy the tokenizer; the test string is on the stack, so it is not freed.
    st_destroy(failed_tokenizer);
  }
  // Print success message.
  printf("[Passed] st_extract_boolean returned NULL for each of its %d allocations failing in turn.\n", allocation_count);
  return EXIT_SUCCESS;
}

/**
 * Check that st_expand_string() returns 1 when its realloc fails.
 *
 * The check counts the reallocs of one successful call, then fails each of
 * those calls in turn and requires 1 back: st_expand_string() grows the
 * buffer with realloc and returns 1 on failure (#15). It also checks that
 * the tokenizer keeps its old buffer on the failed call: a failed realloc
 * leaves the block untouched, and the old block must stay valid, which the
 * free() below shows under Valgrind and LeakSanitizer. Each failed call runs
 * on a fresh tokenizer, because the successful call grew the buffer.
 *
 * @return int
 *   Returns EXIT_SUCCESS if every failing realloc returns 1 and the successful
 *   call grows the buffer, otherwise EXIT_FAILURE.
 */
static int check_st_expand_string_allocation_failures(void) {
  // The buffer size to create the empty tokenizer with: the growth below
  // needs more than this size.
  const size_t string_size = 4;
  // The size to expand to: past the buffer, so the call reallocates.
  const size_t expand_size = 100;
  // Create the tokenizer over an empty buffer of the test size.
  struct string_tokenizer *tokenizer = st_create_empty(string_size);
  if (tokenizer == NULL) {
    printf("[Failed] st_expand_string allocation check: the tokenizer could not be created.\n");
    return EXIT_FAILURE;
  }
  // Count the reallocs of one successful call, no failing call armed.
  malloc_wrapper_reset();
  int expand_status = st_expand_string(tokenizer, expand_size);
  int realloc_count = malloc_wrapper_realloc_call_count();
  // The successful call must report success.
  if (expand_status != 0) {
    printf("[Failed] st_expand_string allocation check: the successful call returned %d.\n", expand_status);
    // Free the buffer and destroy the instance before returning.
    free(tokenizer->string);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // The caller owns the buffer: free it before destroying the instance,
  // because st_destroy() frees the instance only.
  free(tokenizer->string);
  st_destroy(tokenizer);

  // Fail each realloc in turn; the expansion must return 1 every time.
  for (int call_to_fail = 1; call_to_fail <= realloc_count; ++call_to_fail) {
    // A fresh tokenizer per failed call: the failed call starts at the
    // original size.
    struct string_tokenizer *failed_tokenizer = st_create_empty(string_size);
    if (failed_tokenizer == NULL) {
      printf("[Failed] st_expand_string allocation check: the tokenizer could not be created.\n");
      return EXIT_FAILURE;
    }
    // Arm the failure on the call under test.
    malloc_wrapper_reset();
    malloc_wrapper_fail_realloc_call_number(call_to_fail);
    int failed_status = st_expand_string(failed_tokenizer, expand_size);
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    // The expansion must return 1: the failed realloc is checked.
    if (failed_status != 1) {
      printf("[Failed] st_expand_string allocation check: returned %d with its %d-th realloc failing.\n", failed_status, call_to_fail);
      // Free the buffer and destroy the instance before returning.
      free(failed_tokenizer->string);
      st_destroy(failed_tokenizer);
      return EXIT_FAILURE;
    }
    // The tokenizer must keep its old buffer: the failed realloc left it
    // untouched.
    if (failed_tokenizer->length != string_size) {
      printf("[Failed] st_expand_string allocation check: the length changed to %zu with its %d-th realloc failing.\n", failed_tokenizer->length, call_to_fail);
      // Free the buffer and destroy the instance before returning.
      free(failed_tokenizer->string);
      st_destroy(failed_tokenizer);
      return EXIT_FAILURE;
    }
    // Free the buffer and destroy the instance: the old block must still be
    // valid, which Valgrind and LeakSanitizer check.
    free(failed_tokenizer->string);
    st_destroy(failed_tokenizer);
  }
  // Print success message.
  printf("[Passed] st_expand_string returned 1 for each of its %d reallocs failing in turn, and kept its buffer.\n", realloc_count);
  return EXIT_SUCCESS;
}

/**
 * Check that st_append_string() returns 1 when the growth it needs fails.
 *
 * The check counts the reallocs of one successful call, then fails each of
 * those calls in turn and requires 1 back: st_append_string() grows the
 * buffer through st_expand_string() and returns 1 when the growth fails
 * (#15). It also checks that the buffer keeps its content on the failed
 * call: the copy never runs, and the old block must stay valid, which the
 * free() below shows under Valgrind and LeakSanitizer. Each failed call runs
 * on a fresh tokenizer, because the successful call grew the buffer.
 *
 * @return int
 *   Returns EXIT_SUCCESS if every failing realloc returns 1 and the successful
 *   call appends the string, otherwise EXIT_FAILURE.
 */
static int check_st_append_string_allocation_failures(void) {
  // The buffer size to create the empty tokenizer with: the string below is
  // longer, so the append needs a growth.
  const size_t string_size = 4;
  // The string to append: longer than the buffer, so it needs the growth.
  const char *append_value = "0123456789";
  // Create the tokenizer over an empty buffer of the test size. st_create_empty()
  // fills the buffer with spaces and closes it with the NUL.
  struct string_tokenizer *tokenizer = st_create_empty(string_size);
  if (tokenizer == NULL) {
    printf("[Failed] st_append_string allocation check: the tokenizer could not be created.\n");
    return EXIT_FAILURE;
  }
  // Count the reallocs of one successful call, no failing call armed.
  malloc_wrapper_reset();
  int append_status = st_append_string(tokenizer, append_value);
  int realloc_count = malloc_wrapper_realloc_call_count();
  // The successful call must report success and hold the appended string.
  if (append_status != 0 || strcmp(tokenizer->string, append_value) != 0) {
    printf("[Failed] st_append_string allocation check: the successful call returned %d and holds '%s'.\n", append_status, tokenizer->string);
    // Free the buffer and destroy the instance before returning.
    free(tokenizer->string);
    st_destroy(tokenizer);
    return EXIT_FAILURE;
  }
  // The caller owns the buffer: free it before destroying the instance,
  // because st_destroy() frees the instance only.
  free(tokenizer->string);
  st_destroy(tokenizer);

  // Fail each realloc in turn; the append must return 1 every time.
  for (int call_to_fail = 1; call_to_fail <= realloc_count; ++call_to_fail) {
    // A fresh tokenizer per failed call: the failed call starts at the
    // original size and content.
    struct string_tokenizer *failed_tokenizer = st_create_empty(string_size);
    if (failed_tokenizer == NULL) {
      printf("[Failed] st_append_string allocation check: the tokenizer could not be created.\n");
      return EXIT_FAILURE;
    }
    // Arm the failure on the call under test.
    malloc_wrapper_reset();
    malloc_wrapper_fail_realloc_call_number(call_to_fail);
    int failed_status = st_append_string(failed_tokenizer, append_value);
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    // The append must return 1: the failed growth is checked.
    if (failed_status != 1) {
      printf("[Failed] st_append_string allocation check: returned %d with its %d-th realloc failing.\n", failed_status, call_to_fail);
      // Free the buffer and destroy the instance before returning.
      free(failed_tokenizer->string);
      st_destroy(failed_tokenizer);
      return EXIT_FAILURE;
    }
    // The buffer must keep its content and size: the copy never ran.
    if (failed_tokenizer->length != string_size || strcmp(failed_tokenizer->string, "    ") != 0) {
      printf("[Failed] st_append_string allocation check: the buffer changed with its %d-th realloc failing.\n", call_to_fail);
      // Free the buffer and destroy the instance before returning.
      free(failed_tokenizer->string);
      st_destroy(failed_tokenizer);
      return EXIT_FAILURE;
    }
    // Free the buffer and destroy the instance: the old block must still be
    // valid, which Valgrind and LeakSanitizer check.
    free(failed_tokenizer->string);
    st_destroy(failed_tokenizer);
  }
  // Print success message.
  printf("[Passed] st_append_string returned 1 for each of its %d reallocs failing in turn, and kept the buffer.\n", realloc_count);
  return EXIT_SUCCESS;
}

/**
 * Write an int as a text.
 *
 * @return int
 *   1 when there is a text, otherwise 0.
 */
static int write_int(void) {
  char *text = st_itos(12);
  const int is_written = (text != NULL);
  free(text);
  return is_written;
}

/**
 * Write a long double as a text.
 *
 * @return int
 *   1 when there is a text, otherwise 0.
 */
static int write_long_double(void) {
  char *text = st_ldtos(1.5L);
  const int is_written = (text != NULL);
  free(text);
  return is_written;
}

/**
 * Create a tokenizer for a text.
 *
 * @return int
 *   1 when there is a tokenizer, otherwise 0.
 */
static int create_tokenizer(void) {
  char text[] = "abc";
  struct string_tokenizer *tokenizer = st_create(text);
  const int is_created = (tokenizer != NULL);
  st_destroy(tokenizer);
  return is_created;
}

/**
 * Create an empty tokenizer that is too small, and append a text in quotes.
 *
 * The buffer grows for the first quote, for the text and for the last quote.
 *
 * @return int
 *   1 when the text was appended, otherwise 0.
 */
static int append_quoted_text(void) {
  struct string_tokenizer *tokenizer = st_create_empty(1);
  if (tokenizer == NULL) {
    return 0;
  }
  const int status = st_append_quoted_string(tokenizer, "ab");
  free(tokenizer->string);
  st_destroy(tokenizer);
  return (status == 0);
}

/**
 * One job that allocates.
 */
struct allocating_job {
  /**
   * What the job is, for the pass or fail line.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Do the job and free everything: 1 when it succeeded, otherwise 0.
   *
   * @var int (*run)(void).
   */
  int (*run)(void);

  /**
   * How often the job calls malloc().
   *
   * @var int malloc_count.
   */
  int malloc_count;

  /**
   * How often the job calls realloc().
   *
   * @var int realloc_count.
   */
  int realloc_count;
};

/**
 * Do one job with enough memory, and then with each of its allocations failing.
 *
 * AddressSanitizer and Valgrind see a block that is left after a failure.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return int
 *   EXIT_SUCCESS when only the first run succeeded, otherwise EXIT_FAILURE.
 */
static int check_job(const struct allocating_job *job) {
  malloc_wrapper_reset();
  int is_right = job->run();
  const int malloc_count = malloc_wrapper_call_count();
  const int realloc_count = malloc_wrapper_realloc_call_count();
  if (malloc_count != job->malloc_count || realloc_count != job->realloc_count) {
    is_right = 0;
  }
  for (int i = 1; i <= malloc_count; i++) {
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(i);
    const int succeeded = job->run();
    is_right = (succeeded == 0) ? is_right : 0;
  }
  for (int i = 1; i <= realloc_count; i++) {
    malloc_wrapper_reset();
    malloc_wrapper_fail_realloc_call_number(i);
    const int succeeded = job->run();
    is_right = (succeeded == 0) ? is_right : 0;
  }
  malloc_wrapper_reset();
  printf("[%s] %s: %d calls of malloc() and %d of realloc(), and each one that fails is reported.\n", (is_right == 1) ? "Passed" : "Failed", job->name, malloc_count, realloc_count);
  return (is_right == 1) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/**
 * Do each job that allocates, with enough memory and without.
 *
 * @return int
 *   EXIT_SUCCESS when every job passed, otherwise EXIT_FAILURE.
 */
static int check_jobs(void) {
  const struct allocating_job jobs[] = {
    {"st_itos()", write_int, 1, 0},
    {"st_ldtos()", write_long_double, 1, 0},
    {"st_create()", create_tokenizer, 1, 0},
    {"st_create_empty() and st_append_quoted_string()", append_quoted_text, 2, 3}
  };
  int exit_status = EXIT_SUCCESS;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    if (check_job(&jobs[i]) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  return exit_status;
}

/** {@inheritdoc} */
int run_string_tokenizer_allocation_unit_tests(void) {
  // Show friendly message.
  printf("------------------- allocation failures -------------------\n");
  // Run every check; one failed check does not hide the ones after it.
  int exit_status = EXIT_SUCCESS;
  if (check_st_sub_string_allocation_failures() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_st_slice_string_allocation_failures() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_st_extract_numbers_allocation_failures() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_st_extract_double_allocation_failures() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_st_extract_boolean_allocation_failures() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_st_expand_string_allocation_failures() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_st_append_string_allocation_failures() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_jobs() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

#endif // LIBSTR_TEST_MALLOC_WRAPPER
