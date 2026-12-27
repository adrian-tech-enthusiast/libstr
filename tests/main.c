/**
 * @file main.c
 * @brief The test program: it runs the tests of each file, and counts the memory blocks.
 */

#include <stdlib.h>
#include <test.h>
#include "allocation_unit_tests.h"
#include "buffer_unit_tests.h"
#include "character_unit_tests.h"
#include "number_language_unit_tests.h"
#include "numeric_string_unit_tests.h"
#include "parse_number_unit_tests.h"
#include "reader_unit_tests.h"
#include "string_copy_unit_tests.h"
#include "test_memory.h"

/**
 * Run every group of tests. None may leave a block of memory.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int main(void) {
  if (test_memory_start() != 0) {
    (void)unit_test_report("the counter", 0, "it stands before malloc()");
    return EXIT_FAILURE;
  }
  static const struct unit_test_group groups[] = {
    {"the reader", run_reader_unit_tests},
    {"the buffer", run_buffer_unit_tests},
    {"numbers as texts", run_numeric_string_unit_tests},
    {"texts as numbers", run_parse_number_unit_tests},
    {"numbers in every language", run_number_language_unit_tests},
    {"copies", run_string_copy_unit_tests},
    {"characters", run_character_unit_tests},
    {"missing memory", run_allocation_unit_tests},
  };
  size_t group_count = sizeof(groups) / sizeof(groups[0]);
  const struct allocator_counter *counter = test_memory_counter();
  return unit_test_run_groups(groups, group_count, test_memory_blocks, counter);
}
