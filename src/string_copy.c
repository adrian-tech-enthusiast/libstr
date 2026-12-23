#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../include/strutils.h"

/** {@inheritdoc} */
char *st_copy_string(const char *string) {
  // Check the incoming pointer before measuring it.
  if (string == NULL) {
    return NULL;
  }
  // Measure the string, so the block holds its characters and the NUL.
  size_t string_length = strlen(string);
  // Allocate the block: the length plus one for the closing NUL.
  char *string_copy = malloc((string_length + 1) * sizeof(char));
  if (string_copy == NULL) {
    return NULL;
  }
  // Copy the characters and the closing NUL.
  memcpy(string_copy, string, string_length + 1);
  // Return the copy.
  return string_copy;
}

/** {@inheritdoc} */
char *st_copy_characters(const char *text, size_t length) {
  // The block has one byte more than the characters, for the closing NUL.
  if (text == NULL || length == SIZE_MAX) {
    return NULL;
  }
  char *copy = malloc(length + 1);
  if (copy == NULL) {
    return NULL;
  }
  memcpy(copy, text, length);
  copy[length] = '\0';
  return copy;
}
