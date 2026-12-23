#include <stdlib.h>
#include <stdio.h>
#include "../include/strutils.h"
#include "numeric_string_unit_tests.h"
#include "parse_number_unit_tests.h"
#include "string_tokenizer_limits_unit_tests.h"
#include "string_tokenizer_unit_tests.h"
#include "is_numeric_unit_tests.h"
#include "number_language_unit_tests.h"
#include "string_copy_unit_tests.h"
#include "character_unit_tests.h"
#include "string_tokenizer_allocation_unit_tests.h"

/**
 * Main Unit Testing controller function.
 *
 * @param int argc
 *   The number of arguments passed by the user in the command line.
 * @param char const *argv[]
 *   Array of char, the arguments names.
 *
 * @return int
 *   The constant that represent the exit status.
 */
int main(int argc, char const *argv[]) {
  // The test app takes no arguments.
  (void)argc;
  (void)argv;
  if (run_numeric_string_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  if (run_parse_number_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  if (run_string_tokenizer_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  if (run_string_tokenizer_limits_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  if (run_is_numeric_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  if (run_number_language_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  if (run_string_copy_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  if (run_character_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  // The allocation failure checks need the wrapper around malloc and realloc,
  // which only the build that defines LIBSTR_TEST_MALLOC_WRAPPER provides (see
  // tests/malloc_wrapper.c).
#ifdef LIBSTR_TEST_MALLOC_WRAPPER
  if (run_string_tokenizer_allocation_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  if (run_string_copy_allocation_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
#endif
  // Unit tests succeeded.
  return EXIT_SUCCESS;
}
