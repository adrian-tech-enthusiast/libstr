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

#include <stddef.h>
#include <allocator_counter_groups.h>
#include <test.h>
#include "allocation_unit_tests.h"
#include "buffer_unit_tests.h"
#include "copy_into_unit_tests.h"
#include "edits_unit_tests.h"
#include "format_text_unit_tests.h"
#include "line_unit_tests.h"
#include "number_language_unit_tests.h"
#include "number_read_unit_tests.h"
#include "number_write_unit_tests.h"
#include "question_unit_tests.h"
#include "status_unit_tests.h"
#include "string_copy_unit_tests.h"

/**
 * Run every group of tests. None may leave a block of memory.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int main(void) {
  static const struct unit_test_group groups[] = {
    {"the buffer", run_buffer_unit_tests, NULL},
    {"numbers as texts", run_number_write_unit_tests, NULL},
    {"texts as numbers", run_number_read_unit_tests, NULL},
    {"numbers in every language", run_number_language_unit_tests, NULL},
    {"copies", run_string_copy_unit_tests, NULL},
    {"copies into an array", run_copy_into_unit_tests, NULL},
    {"sentences with values", run_format_text_unit_tests, NULL},
    {"questions", run_question_unit_tests, NULL},
    {"lines", run_line_unit_tests, NULL},
    {"edits", run_edits_unit_tests, NULL},
    {"the sentences", run_status_unit_tests, NULL},
    {"missing memory", run_allocation_unit_tests, NULL},
  };
  size_t group_count = sizeof(groups) / sizeof(groups[0]);
  return allocator_counter_run_groups(groups, group_count);
}
