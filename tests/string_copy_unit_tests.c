/**
 * @file string_copy_unit_tests.c
 * @brief The tests of the copies of a text.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/strutils.h"
#include "string_copy_unit_tests.h"

/**
 * Room for the name of a check: its text and two numbers of up to 20 digits.
 */
#define NAME_SIZE 128

/**
 * Check that the copy holds the original's characters.
 *
 * The copy must hold every character of the original and its closing NUL, so
 * the two strings compare equal through strcmp().
 *
 * @return int
 *   The number of failed checks.
 */
static int check_copy_equals_original(void) {
  // Copy the string to the heap: the copy must hold the original's characters.
  char *string_copy = st_copy_string("copy me");
  int is_right = (string_copy != NULL && strcmp(string_copy, "copy me") == 0);
  // The caller owns the copy: free it.
  allocator_free(string_copy);
  return unit_test_report("st_copy_string()", is_right, "the copy holds the original's characters");
}

/**
 * Check that the copy is a separate buffer.
 *
 * The copy must live in its own heap block: its address differs from the
 * original's, and overwriting the copy leaves the original unchanged.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_copy_is_a_separate_buffer(void) {
  // The string to copy: a stack array, so the check can read it back.
  char string_value[] = "separate";
  char *string_copy = st_copy_string(string_value);
  // The copy must be a separate block: its address differs from the original's.
  // A copy that is the original itself is never freed here: it belongs to the
  // caller, not to the heap.
  if (string_copy == NULL || string_copy == string_value) {
    return unit_test_report("st_copy_string()", 0, "the copy is a separate buffer");
  }
  // Overwrite the copy: the original must keep its own text.
  string_copy[0] = 'X';
  int is_unchanged = (string_value[0] == 's');
  // The caller owns the copy: free it.
  allocator_free(string_copy);
  return unit_test_report("st_copy_string()", is_unchanged, "the copy is a separate buffer");
}

/**
 * Check that the empty string copies.
 *
 * The empty string holds a single character, the closing NUL: the copy must
 * be a valid empty string of its own, not NULL.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_copy_of_the_empty_string(void) {
  // The copy must be an empty string: one byte, the closing NUL.
  char *string_copy = st_copy_string("");
  int is_empty = (string_copy != NULL && string_copy[0] == '\0');
  // The caller owns the copy: free it.
  allocator_free(string_copy);
  return unit_test_report("st_copy_string()", is_empty, "the copy of an empty string is an empty string");
}

/**
 * Check that a NULL string returns NULL.
 *
 * The function checks the pointer before it measures the string: a NULL input
 * must return NULL, never a read through the pointer.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_copy_of_null(void) {
  char *string_copy = st_copy_string(NULL);
  int is_missing = (string_copy == NULL);
  allocator_free(string_copy);
  return unit_test_report("st_copy_string()", is_missing, "NULL gives NULL");
}

/**
 * Check the copy of the first characters of a text without a closing NUL.
 *
 * The characters fill a block of their own, so the memory checks that run the
 * tests see a read after them.
 *
 * @param const char *characters
 *   The characters of the text.
 * @param size_t size
 *   The number of characters in the text.
 * @param size_t length
 *   The number of characters to copy.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_copied_characters(const char *characters, size_t size, size_t length) {
  char *text = allocator_allocate(size, sizeof(char));
  if (text == NULL) {
    return unit_test_report("allocator_allocate()", 0, "there is no memory for the text to copy");
  }
  memcpy(text, characters, size);
  char *copy = st_copy_characters(text, length);
  // The copy must stay whole when the text is gone.
  allocator_free(text);
  int is_right = (copy != NULL && memcmp(copy, characters, length) == 0 && copy[length] == '\0');
  allocator_free(copy);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "it copies %zu of %zu characters, and closes them with a NUL", length, size);
  return unit_test_report("st_copy_characters()", is_right, name);
}

/**
 * Check what st_copy_characters() copies and what it refuses.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_copies_of_characters(void) {
  // A NUL in the middle is a character like any other.
  const char characters[] = {'a', 'b', '\0', 'c', 'd'};
  int failures = 0;
  for (size_t length = 0; length <= sizeof(characters); ++length) {
    failures += check_copied_characters(characters, sizeof(characters), length);
  }
  // No text, also for a length of 0, and a length without room for the NUL.
  const char *texts[] = {NULL, NULL, characters};
  const size_t lengths[] = {0, 1, SIZE_MAX};
  const char *names[] = {"no text is refused, also for a length of 0", "no text is refused", "a length without room for the NUL is refused"};
  size_t refused_count = sizeof(lengths) / sizeof(lengths[0]);
  for (size_t i = 0; i < refused_count; ++i) {
    char *copy = st_copy_characters(texts[i], lengths[i]);
    failures += unit_test_report("st_copy_characters()", copy == NULL, names[i]);
    allocator_free(copy);
  }
  return failures;
}

/** {@inheritdoc} */
int run_string_copy_unit_tests(void) {
  // Show friendly message.
  printf("------------------- st_copy_string(x) -------------------\n");
  // Run every check; one failed check does not hide the ones after it.
  int failures = 0;
  failures += check_copy_equals_original();
  failures += check_copy_is_a_separate_buffer();
  failures += check_copy_of_the_empty_string();
  failures += check_copy_of_null();
  failures += check_copies_of_characters();
  printf("\n");
  // Return exit status.
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
