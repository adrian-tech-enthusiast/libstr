/**
 * @file line.c
 * @brief Take a text apart line by line, in the place where it stands. Only programs call it.
 */

#include <stddef.h>
#include <string.h>
#include "../include/strutils.h"

/** {@inheritdoc} */
char* st_take_line(char **rest) {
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
