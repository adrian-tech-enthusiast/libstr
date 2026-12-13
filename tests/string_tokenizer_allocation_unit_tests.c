#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/strutils.h"
#include "string_tokenizer_allocation_unit_tests.h"
#include "malloc_wrapper.h"

// These checks need the allocation wrapper, which only the build that defines
// LIBSTR_TEST_MALLOC_WRAPPER and links the test app with -Wl,--wrap=malloc
// provides (see tests/malloc_wrapper.c); every other build compiles them away.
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
  struct StringTokenizer *tokenizer = st_create(string_value);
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
    struct StringTokenizer *failed_tokenizer = st_create(string_value);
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
  struct StringTokenizer *tokenizer = st_create(string_value);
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
    struct StringTokenizer *failed_tokenizer = st_create(string_value);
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
  struct StringTokenizer *tokenizer = st_create(string_value);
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
    struct StringTokenizer *failed_tokenizer = st_create(string_value);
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
  struct StringTokenizer *tokenizer = st_create(string_value);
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
    struct StringTokenizer *failed_tokenizer = st_create(string_value);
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
  struct StringTokenizer *tokenizer = st_create(string_value);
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
    struct StringTokenizer *failed_tokenizer = st_create(string_value);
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
 * {@inheritdoc}
 */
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
  printf("\n");
  // Return exit status.
  return exit_status;
}

#endif /* LIBSTR_TEST_MALLOC_WRAPPER */
