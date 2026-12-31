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
 * @file status_codes.c
 * @brief Have a sentence for each answer of the library. Only programs call it.
 */

#include "../include/str_status_codes.h"

/** {@inheritdoc} */
const char* st_status_text(enum st_status status) {
  switch (status) {
    case ST_OK:
      return "It worked.";
    case ST_BAD_ARGUMENT:
      return "The call is wrong: a pointer is NULL.";
    case ST_NO_MEMORY:
      return "There is not enough memory.";
    case ST_TOO_LARGE:
      return "The number is too large for its type.";
    case ST_WRONG_FORM:
      return "The text doesn't have the right form.";
    default:
      return "This number is no status of libstr.";
  }
}
