/**
 * @file question.c
 * @brief Answer the short questions about a text: is it empty, is it the same as another
 *   one, what does it begin with, and where does it stand in a list. Programs call it, and
 *   character.c.
 */

#include <stddef.h>
#include <string.h>
#include "../include/strutils.h"

/** {@inheritdoc} */
int st_is_empty(const char *text) {
  return text == NULL || text[0] == '\0';
}

/** {@inheritdoc} */
int st_are_given(const char *const *texts, size_t count) {
  if (texts == NULL) {
    return count == 0;
  }
  for (size_t i = 0; i < count; i++) {
    if (texts[i] == NULL) {
      return 0;
    }
  }
  return 1;
}

/** {@inheritdoc} */
int st_is_same_text(const char *text, size_t length, const char *expected) {
  if (text == NULL || expected == NULL) {
    return 0;
  }
  // The lengths come first. A comparison alone ends at a NUL among the characters, and says
  // nothing about what the other text has behind it.
  return strlen(expected) == length && strncmp(text, expected, length) == 0;
}

/** {@inheritdoc} */
const char* st_text_after(const char *text, const char *beginning) {
  if (text == NULL || beginning == NULL) {
    return NULL;
  }
  size_t length = strlen(beginning);
  return (strncmp(text, beginning, length) == 0) ? &text[length] : NULL;
}

/** {@inheritdoc} */
size_t st_find_text(const char *text, const char *const *texts, size_t count) {
  if (text == NULL || texts == NULL) {
    return count;
  }
  for (size_t i = 0; i < count; i++) {
    if (texts[i] != NULL && strcmp(texts[i], text) == 0) {
      return i;
    }
  }
  return count;
}
