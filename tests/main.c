/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file main.c
 * @brief The test program: it runs the tests of each file, and counts the memory blocks.
 */

#include <stdlib.h>
#include <allocator_counter.h>
#include <test.h>
#include "allocation_unit_tests.h"
#include "buffer_unit_tests.h"
#include "character_unit_tests.h"
#include "edits_unit_tests.h"
#include "line_unit_tests.h"
#include "number_language_unit_tests.h"
#include "number_read_unit_tests.h"
#include "number_write_unit_tests.h"
#include "question_unit_tests.h"
#include "reader_unit_tests.h"
#include "status_unit_tests.h"
#include "string_copy_unit_tests.h"

/**
 * Run every group of tests. None may leave a block of memory.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int main(void) {
  struct allocator_counter *counter = allocator_counter_of_program();
  if (allocator_counter_install(counter) != 0) {
    (void)unit_test_report("the counter", 0, "it stands before malloc()");
    return EXIT_FAILURE;
  }
  static const struct unit_test_group groups[] = {
    {"the reader", run_reader_unit_tests},
    {"the buffer", run_buffer_unit_tests},
    {"numbers as texts", run_number_write_unit_tests},
    {"texts as numbers", run_number_read_unit_tests},
    {"numbers in every language", run_number_language_unit_tests},
    {"copies", run_string_copy_unit_tests},
    {"characters", run_character_unit_tests},
    {"questions", run_question_unit_tests},
    {"lines", run_line_unit_tests},
    {"edits", run_edits_unit_tests},
    {"the sentences", run_status_unit_tests},
    {"missing memory", run_allocation_unit_tests},
  };
  size_t group_count = sizeof(groups) / sizeof(groups[0]);
  return unit_test_run_groups(groups, group_count, allocator_counter_blocks_of_context, counter);
}
