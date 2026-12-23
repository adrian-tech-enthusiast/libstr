#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <allocator_counter.h>
#include "allocation_unit_tests.h"
#include "character_unit_tests.h"
#include "is_numeric_unit_tests.h"
#include "number_language_unit_tests.h"
#include "numeric_string_unit_tests.h"
#include "parse_number_unit_tests.h"
#include "string_copy_unit_tests.h"
#include "string_tokenizer_limits_unit_tests.h"
#include "string_tokenizer_unit_tests.h"

/**
 * Runs all tests, and checks after each group that no block is left.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int main(void) {
  // The counter stands before malloc(), and has to stay as long as the program
  // uses memory.
  static struct allocator_counter counter;
  if (allocator_counter_start(&counter, NULL) != 0) {
    printf("[Failed] The counter could not be started.\n");
    return EXIT_FAILURE;
  }
  const struct allocator counting_allocator = allocator_counter_functions(&counter);
  if (allocator_set(&counting_allocator) != 0) {
    printf("[Failed] The counter could not be set as the allocator.\n");
    return EXIT_FAILURE;
  }

  int (*groups[])(void) = {
    run_numeric_string_tests,
    run_parse_number_unit_tests,
    run_string_tokenizer_tests,
    run_string_tokenizer_limits_unit_tests,
    run_is_numeric_unit_tests,
    run_number_language_unit_tests,
    run_string_copy_unit_tests,
    run_character_unit_tests
  };
  for (size_t i = 0; i < sizeof(groups) / sizeof(groups[0]); i++) {
    const int status = groups[i]();
    const size_t block_count = allocator_counter_blocks(&counter);
    if (block_count != 0) {
      printf("[Failed] After test group %zu, %zu blocks are left.\n", i + 1, block_count);
    }
    if (status != EXIT_SUCCESS || block_count != 0) {
      return EXIT_FAILURE;
    }
  }
  return run_allocation_unit_tests(&counter);
}
