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
 * @file allocation_unit_tests.h
 * @brief The tests of missing memory: each allocation of each job fails, alone and with all
 *   after it.
 */

#ifndef ALLOCATION_UNIT_TESTS_H
#define ALLOCATION_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run each function that allocates for a copy or a number, and lets each of its
 * allocations fail.
 *
 * A function must report every failure, and leave no block. It must also ask for memory
 * exactly as often as expected.
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_allocation_unit_tests(void);

#endif // ALLOCATION_UNIT_TESTS_H
