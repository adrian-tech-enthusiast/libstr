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
 * @file line.c
 * @brief Take a text apart line by line, in the place where it stands. Only programs call it.
 */

#include <stddef.h>
#include <string.h>
#include "../include/str_reader.h"

/** {@inheritdoc} */
char* str_take_line(char **rest) {
  if (rest == NULL || *rest == NULL) {
    return NULL;
  }
  char *line = *rest;
  char *line_end = strchr(line, '\n');
  if (line_end == NULL) {
    return NULL;
  }
  *line_end = '\0';
  *rest = &line_end[1];
  return line;
}
