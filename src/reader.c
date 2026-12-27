/**
 * @file reader.c
 * @brief Read a text piece by piece.
 */

#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/strutils.h"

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
 * Find what is left of the text. Every function below asks this one, so all of them take a
 * missing text as an empty one.
 *
 * They don't ask st_reader_rest(): a program can put its own function in the place of a
 * public one, so the compiler has to call that each time, and a step took twice as long.
 *
 * @param const struct st_reader *reader
 *   The reader, or NULL.
 *
 * @return const char*
 *   The rest. An empty text without a reader, and for one that was never started.
 */
static const char *find_rest(const struct st_reader *reader) {
  return (reader != NULL && reader->rest != NULL) ? reader->rest : "";
}

/** {@inheritdoc} */
int st_reader_start(struct st_reader *reader, const char *text) {
  if (reader == NULL) {
    return 1;
  }
  if (text == NULL) {
    reader->rest = "";
    return 1;
  }
  reader->rest = text;
  return 0;
}

/** {@inheritdoc} */
const char *st_reader_rest(const struct st_reader *reader) {
  return find_rest(reader);
}

/** {@inheritdoc} */
char st_reader_character(const struct st_reader *reader) {
  const char *rest = find_rest(reader);
  return *rest;
}

/** {@inheritdoc} */
void st_reader_step(struct st_reader *reader) {
  const char *rest = find_rest(reader);
  if (*rest != '\0') {
    reader->rest = &rest[1];
  }
}

/**
 * Tell whether a character is a blank.
 *
 * @param char character
 *   The character.
 *
 * @return int
 *   1 for a space or a control character. 0 for any other one, and for the NUL.
 */
static int is_blank(char character) {
  // A character above 127 is negative in a signed char.
  return character != '\0' && (unsigned char)character <= LAST_BLANK;
}

/** {@inheritdoc} */
void st_reader_skip_blanks(struct st_reader *reader) {
  if (reader == NULL) {
    return;
  }
  const char *rest = find_rest(reader);
  while (is_blank(*rest)) {
    rest++;
  }
  reader->rest = rest;
}

/** {@inheritdoc} */
int st_reader_take_text(struct st_reader *reader, const char *text) {
  if (reader == NULL || text == NULL) {
    return 1;
  }
  const char *rest = find_rest(reader);
  size_t length = strlen(text);
  if (strncmp(rest, text, length) != 0) {
    return 1;
  }
  reader->rest = &rest[length];
  return 0;
}

/** {@inheritdoc} */
char *st_reader_take_characters(struct st_reader *reader, size_t count) {
  const char *rest = find_rest(reader);
  // A NUL among them is the end of the text: there are fewer.
  if (reader == NULL || memchr(rest, '\0', count) != NULL) {
    return NULL;
  }
  char *characters = st_copy_characters(rest, count);
  if (characters != NULL) {
    reader->rest = &rest[count];
  }
  return characters;
}

/** {@inheritdoc} */
char *st_reader_take_between(struct st_reader *reader, char first_mark, char last_mark) {
  // The closing NUL is no mark for a start: nothing follows it.
  char first = st_reader_character(reader);
  if (first == '\0' || first != first_mark) {
    return NULL;
  }
  const char *start = &reader->rest[1];
  const char *end = strchr(start, last_mark);
  if (end == NULL) {
    return NULL;
  }
  char *part = st_copy_characters(start, (size_t)(end - start));
  if (part != NULL) {
    // The last mark is taken too, but nothing goes past the closing NUL.
    reader->rest = end;
    st_reader_step(reader);
  }
  return part;
}

/** {@inheritdoc} */
enum st_number_status st_reader_take_double(struct st_reader *reader, double *value_out) {
  if (reader == NULL) {
    return ST_NUMBER_WRONG;
  }
  const char *rest = find_rest(reader);
  size_t length = strspn(rest, NUMBER_CHARACTERS);
  char *number = st_copy_characters(rest, length);
  if (number == NULL) {
    return ST_NUMBER_NO_MEMORY;
  }
  enum st_number_status status = st_parse_double(number, value_out);
  allocator_free(number);
  if (status == ST_NUMBER_READ) {
    reader->rest = &rest[length];
  }
  return status;
}
