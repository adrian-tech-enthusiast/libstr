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
 * @file reader.c
 * @brief Take a text apart piece by piece: a character, a word, the part between two marks, or
 *   a number. string_copy.c makes the new texts, and number_read.c reads the numbers.
 *
 * A reader is a place in the caller's text. Each function gets this place from st_reader_rest(),
 * which gives an empty text when the reader has none. It moves the reader only when it has taken
 * something.
 */

#include <stdbool.h>
#include <string.h>
#include <allocator.h>
#include "../include/str_copy.h"
#include "../include/str_number.h"
#include "../include/str_reader.h"
#include "../include/str_status_codes.h"

/**
 * The last character that is a blank: the space. The tab, the line ends and the other
 * control characters come before it.
 */
#define LAST_BLANK 32

/**
 * The characters of a decimal number, in the form that st_parse_double() reads.
 */
#define NUMBER_CHARACTERS "0123456789+-.eE"

/**
 * Tell whether a character is a blank.
 *
 * @param char character
 *   The character.
 *
 * @return bool
 *   True for a space or a control character; false for any other one, and for the zero byte.
 */
static bool is_blank(char character) {
  // A character above 127 is negative in a signed char.
  return character != '\0' && (unsigned char)character <= LAST_BLANK;
}

/**
 * Find the end of a part that stands between two marks.
 *
 * @param const char *text
 *   The text, which should begin with the first mark.
 * @param char first_mark
 *   The mark before the part.
 * @param char last_mark
 *   The mark behind it, which can be the closing zero byte.
 *
 * @return const char*
 *   The place of the last mark. NULL when one of the two isn't there.
 */
static const char* find_last_mark(const char *text, char first_mark, char last_mark) {
  // The closing zero byte is no mark for a start: nothing follows it.
  if (*text == '\0' || *text != first_mark) {
    return NULL;
  }
  return strchr(&text[1], last_mark);
}

/**
 * Read the first characters of a text as a number.
 *
 * @param const char *text
 *   The text.
 * @param size_t length
 *   How many characters to read; 0 when no number comes next.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return enum st_status
 *   What came of it.
 */
static enum st_status read_first_characters(const char *text, size_t length, double *value_out) {
  // Before the copy: without memory, a text without a number would look like one to try again.
  if (length == 0) {
    return ST_WRONG_FORM;
  }
  char *number = st_copy_characters(text, length);
  if (number == NULL) {
    return ST_NO_MEMORY;
  }
  enum st_status status = st_parse_double(number, value_out);
  allocator_free(number);
  return status;
}

/** {@inheritdoc} */
enum st_status st_reader_start(struct st_reader *reader, const char *text) {
  if (reader == NULL) {
    return ST_BAD_ARGUMENT;
  }
  reader->rest = (text == NULL) ? "" : text;
  return (text == NULL) ? ST_BAD_ARGUMENT : ST_OK;
}

/** {@inheritdoc} */
char st_reader_character(const struct st_reader *reader) {
  const char *rest = st_reader_rest(reader);
  return *rest;
}

/** {@inheritdoc} */
const char* st_reader_rest(const struct st_reader *reader) {
  return (reader != NULL && reader->rest != NULL) ? reader->rest : "";
}

/** {@inheritdoc} */
void st_reader_step(struct st_reader *reader) {
  if (reader == NULL) {
    return;
  }
  const char *rest = st_reader_rest(reader);
  if (*rest != '\0') {
    reader->rest = &rest[1];
  }
}

/** {@inheritdoc} */
void st_reader_skip_blanks(struct st_reader *reader) {
  if (reader == NULL) {
    return;
  }
  const char *rest = st_reader_rest(reader);
  while (is_blank(*rest)) {
    rest++;
  }
  reader->rest = rest;
}

/** {@inheritdoc} */
enum st_status st_reader_take_text(struct st_reader *reader, const char *text) {
  if (reader == NULL || text == NULL) {
    return ST_BAD_ARGUMENT;
  }
  const char *rest = st_reader_rest(reader);
  size_t length = strlen(text);
  if (strncmp(rest, text, length) != 0) {
    return ST_WRONG_FORM;
  }
  reader->rest = &rest[length];
  return ST_OK;
}

/** {@inheritdoc} */
char* st_reader_take_characters(struct st_reader *reader, size_t count) {
  if (reader == NULL) {
    return NULL;
  }
  const char *rest = st_reader_rest(reader);

  // A zero byte among them is the end of the text: there are fewer.
  if (memchr(rest, '\0', count) != NULL) {
    return NULL;
  }
  char *characters = st_copy_characters(rest, count);
  if (characters != NULL) {
    reader->rest = &rest[count];
  }
  return characters;
}

/** {@inheritdoc} */
char* st_reader_take_between(struct st_reader *reader, char first_mark, char last_mark) {
  if (reader == NULL) {
    return NULL;
  }
  const char *rest = st_reader_rest(reader);
  const char *end = find_last_mark(rest, first_mark, last_mark);
  if (end == NULL) {
    return NULL;
  }
  const char *start = &rest[1];
  char *part = st_copy_characters(start, (size_t)(end - start));
  if (part != NULL) {
    // The last mark is taken too, but nothing goes past the closing zero byte.
    reader->rest = end;
    st_reader_step(reader);
  }
  return part;
}

/** {@inheritdoc} */
enum st_status st_reader_take_double(struct st_reader *reader, double *value_out) {
  if (reader == NULL || value_out == NULL) {
    return ST_BAD_ARGUMENT;
  }
  const char *rest = st_reader_rest(reader);
  size_t length = strspn(rest, NUMBER_CHARACTERS);
  enum st_status status = read_first_characters(rest, length, value_out);
  if (status == ST_OK) {
    reader->rest = &rest[length];
  }
  return status;
}
