#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/strutils.h"
#include "string_copy_unit_tests.h"
#include "malloc_wrapper.h"

/**
 * Check that the copy holds the original's characters.
 *
 * The copy must hold every character of the original and its closing NUL, so
 * the two strings compare equal through strcmp().
 *
 * @return int
 *   Returns EXIT_SUCCESS if the copy equals the original, otherwise
 *   EXIT_FAILURE.
 */
static int check_copy_equals_original(void) {
  // The string to copy.
  char string_value[] = "copy me";
  // Copy the string to the heap.
  char *string_copy = st_copy_string(string_value);
  if (string_copy == NULL) {
    printf("[Failed] st_copy_string(\"%s\") failed: the copy could not be made.\n", string_value);
    return EXIT_FAILURE;
  }
  // The copy must hold the original's characters.
  if (strcmp(string_copy, string_value) != 0) {
    printf("[Failed] st_copy_string(\"%s\") failed: expected \"%s\", got \"%s\".\n", string_value, string_value, string_copy);
    free(string_copy);
    return EXIT_FAILURE;
  }
  // The caller owns the copy: free it.
  free(string_copy);
  // Print success message.
  printf("[Passed] st_copy_string(\"%s\") holds the original's characters.\n", string_value);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check that the copy is a separate buffer.
 *
 * The copy must live in its own heap block: its address differs from the
 * original's, and overwriting the copy leaves the original unchanged.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the copy is a separate buffer, otherwise
 *   EXIT_FAILURE.
 */
static int check_copy_is_a_separate_buffer(void) {
  // The string to copy: a stack array, so the check can read it back.
  char string_value[] = "separate";
  // Copy the string to the heap.
  char *string_copy = st_copy_string(string_value);
  if (string_copy == NULL) {
    printf("[Failed] st_copy_string(\"%s\") failed: the copy could not be made.\n", string_value);
    return EXIT_FAILURE;
  }
  // The copy must be a separate block: its address differs from the original's.
  // A copy that is the original itself is never freed here: it belongs to the
  // caller, not to the heap.
  if (string_copy == string_value) {
    printf("[Failed] st_copy_string(\"%s\") failed: the copy is not a separate buffer.\n", string_value);
    return EXIT_FAILURE;
  }
  // Overwrite the copy: the original must keep its own text.
  char original_first_character = string_value[0];
  string_copy[0] = 'X';
  if (string_value[0] != original_first_character) {
    printf("[Failed] st_copy_string(\"%s\") failed: overwriting the copy changed the original.\n", string_value);
    free(string_copy);
    return EXIT_FAILURE;
  }
  // The caller owns the copy: free it.
  free(string_copy);
  // Print success message.
  printf("[Passed] st_copy_string(\"%s\") is a separate buffer.\n", string_value);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check that the empty string copies.
 *
 * The empty string holds a single character, the closing NUL: the copy must
 * be a valid empty string of its own, not NULL.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the empty string copies, otherwise EXIT_FAILURE.
 */
static int check_copy_of_the_empty_string(void) {
  // The empty string.
  const char *string_value = "";
  // Copy the empty string to the heap.
  char *string_copy = st_copy_string(string_value);
  if (string_copy == NULL) {
    printf("[Failed] st_copy_string(\"\") failed: the copy could not be made.\n");
    return EXIT_FAILURE;
  }
  // The copy must be an empty string: one byte, the closing NUL.
  if (string_copy[0] != '\0' || strlen(string_copy) != 0) {
    printf("[Failed] st_copy_string(\"\") failed: expected an empty string.\n");
    free(string_copy);
    return EXIT_FAILURE;
  }
  // The caller owns the copy: free it.
  free(string_copy);
  // Print success message.
  printf("[Passed] st_copy_string(\"\") is an empty string.\n");
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check that a NULL string returns NULL.
 *
 * The function checks the pointer before it measures the string: a NULL input
 * must return NULL, never a read through the pointer.
 *
 * @return int
 *   Returns EXIT_SUCCESS if NULL returns NULL, otherwise EXIT_FAILURE.
 */
static int check_copy_of_null(void) {
  // A NULL string must return NULL.
  char *string_copy = st_copy_string(NULL);
  if (string_copy != NULL) {
    printf("[Failed] st_copy_string(NULL) failed: expected NULL.\n");
    free(string_copy);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] st_copy_string(NULL) is NULL.\n");
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * {@inheritdoc}
 */
int run_string_copy_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_copy_string(x) -------------------\n");
  // Run every check; one failed check does not hide the ones after it.
  int exit_status = EXIT_SUCCESS;
  if (check_copy_equals_original() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_copy_is_a_separate_buffer() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_copy_of_the_empty_string() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_copy_of_null() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

// These checks need the allocation wrapper, which only the build that defines
// LIBSTR_TEST_MALLOC_WRAPPER and links the test app with -Wl,--wrap=malloc
// -Wl,--wrap=realloc provides (see tests/malloc_wrapper.c); every other build
// compiles them away.
#ifdef LIBSTR_TEST_MALLOC_WRAPPER

/**
 * Check that st_copy_string() returns NULL when its allocation fails.
 *
 * The check counts the allocations of one successful call, then fails each of
 * those calls in turn and requires NULL back: st_copy_string() writes through
 * its malloc result, so an unchecked allocation would crash the test app
 * instead of failing cleanly.
 *
 * @return int
 *   Returns EXIT_SUCCESS if every failing allocation returns NULL and the
 *   successful call copies the string, otherwise EXIT_FAILURE.
 */
static int check_st_copy_string_allocation_failures(void) {
  // The string to copy.
  char string_value[] = "copy me";
  // Count the allocations of one successful call, no failing call armed.
  malloc_wrapper_reset();
  char *string_copy = st_copy_string(string_value);
  int allocation_count = malloc_wrapper_call_count();
  // The successful call must copy the string.
  if (string_copy == NULL || strcmp(string_copy, string_value) != 0) {
    printf("[Failed] st_copy_string allocation check: the successful call did not copy the string.\n");
    if (string_copy != NULL) {
      free(string_copy);
    }
    return EXIT_FAILURE;
  }
  // The caller owns the copy: free it.
  free(string_copy);
  // Fail each allocation in turn; the copy must return NULL every time.
  for (int call_to_fail = 1; call_to_fail <= allocation_count; ++call_to_fail) {
    // Arm the failure on the call under test.
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    char *failed_copy = st_copy_string(string_value);
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    // The copy must return NULL: the failed allocation is checked.
    if (failed_copy != NULL) {
      printf("[Failed] st_copy_string allocation check: returned a copy with its %d-th allocation failing.\n", call_to_fail);
      free(failed_copy);
      return EXIT_FAILURE;
    }
  }
  // Print success message.
  printf("[Passed] st_copy_string returned NULL for each of its %d allocations failing in turn.\n", allocation_count);
  return EXIT_SUCCESS;
}

/**
 * {@inheritdoc}
 */
int run_string_copy_allocation_unit_tests(void) {
  // Show friendly message.
  printf("------------------- allocation failures -------------------\n");
  // Run every check; one failed check does not hide the ones after it.
  int exit_status = EXIT_SUCCESS;
  if (check_st_copy_string_allocation_failures() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

#endif /* LIBSTR_TEST_MALLOC_WRAPPER */
