/**
 * @file string_copy.c
 * @brief Copy a text, or its first characters, to a new block. Programs call it, and
 *   reader.c and number_write.c for the texts that they give.
 */

#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/strutils.h"

/** {@inheritdoc} */
char* st_copy_string(const char *string) {
  if (string == NULL) {
    return NULL;
  }
  size_t length = strlen(string);
  return st_copy_characters(string, length);
}

/** {@inheritdoc} */
char* st_copy_characters(const char *text, size_t length) {
  if (text == NULL) {
    return NULL;
  }
  // One byte more for the closing NUL. For the largest length that wraps around to 0,
  // which the allocator refuses.
  char *copy = allocator_allocate(length + 1, sizeof(char));
  if (copy == NULL) {
    return NULL;
  }
  memcpy(copy, text, length);
  copy[length] = '\0';
  return copy;
}
