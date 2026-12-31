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
 * @file planned_print.c
 * @brief Let printf() fail for a number with decimals when a test wants it. It needs
 *   glibc, the C library of GNU: a program can register its own function for a letter there.
 */

#include <stddef.h>
#include <stdio.h>
#ifdef __GLIBC__
#include <printf.h>
#endif
#include "planned_print.h"

#ifdef __GLIBC__

/**
 * Fail in place of writing a number, and leave a wrong text: C doesn't say what stands
 * there then.
 *
 * @param FILE *stream
 *   Where printf() writes.
 * @param const struct printf_info *info
 *   Not used.
 * @param const void *const *values
 *   Not used.
 *
 * @return int
 *   -1, and printf() gives a negative number for it.
 */
static int refuse_number(FILE *stream, const struct printf_info *info, const void *const *values) {
  (void)info;
  (void)values;
  (void)fputs("999", stream);
  return -1;
}

/**
 * Tell printf() which value "%f" takes: a double or a long double.
 *
 * @param const struct printf_info *info
 *   What stands in the format.
 * @param size_t count
 *   The room in the two lists.
 * @param int *types
 *   Receives the type.
 * @param int *sizes
 *   Receives the size. printf() knows it for its own types.
 *
 * @return int
 *   The number of values: 1.
 */
static int name_value(const struct printf_info *info, size_t count, int *types, int *sizes) {
  (void)sizes;
  if (count > 0) {
    unsigned int long_mark = info->is_long_double;
    types[0] = (long_mark != 0) ? PA_DOUBLE | PA_FLAG_LONG_DOUBLE : PA_DOUBLE;
  }
  return 1;
}

/** {@inheritdoc} */
int fail_prints(void) {
  return (register_printf_specifier('f', refuse_number, name_value) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
void allow_prints(void) {
  (void)register_printf_specifier('f', NULL, NULL); // It refuses only what is no character.
}

#else

/** {@inheritdoc} */
int fail_prints(void) {
  return 1;
}

/** {@inheritdoc} */
void allow_prints(void) {
}

#endif
