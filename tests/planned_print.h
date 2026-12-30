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
 * @file planned_print.h
 * @brief Let printf() fail for a number with decimals when a test wants it.
 */

#ifndef PLANNED_PRINT_H
#define PLANNED_PRINT_H

/**
 * Let printf() and its relatives fail from now on for each "%f", also for a long double.
 *
 * It takes glibc, where a program can register its own function for a letter of the format.
 *
 * @return int
 *   0 on success; 1 with another C library, where nothing changes.
 */
int fail_prints(void);

/**
 * Let printf() write each "%f" again.
 */
void allow_prints(void);

#endif // PLANNED_PRINT_H
