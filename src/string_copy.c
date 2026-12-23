#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/strutils.h"

/** {@inheritdoc} */
char *st_copy_string(const char *string) {
  // Check the incoming pointer before measuring it.
  if (string == NULL) {
    return NULL;
  }
  const size_t length = strlen(string);
  return st_copy_characters(string, length);
}

/** {@inheritdoc} */
char *st_copy_characters(const char *text, size_t length) {
  if (text == NULL) {
    return NULL;
  }
  // The block has one byte more than the characters, for the closing NUL. For the
  // largest length that wraps around to 0, which the allocator refuses.
  char *copy = allocator_allocate(length + 1, sizeof(char));
  if (copy == NULL) {
    return NULL;
  }
  memcpy(copy, text, length);
  copy[length] = '\0';
  return copy;
}
