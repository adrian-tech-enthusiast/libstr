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
 * @file str_reader.h
 * @brief Read a text line by line, or piece by piece, from its start to its end.
 */

#ifndef STR_READER_H
#define STR_READER_H

#include <stddef.h>
#include "str_status_codes.h"

/**
 * Take the next line from a text, without a copy: the text is cut at the line's end.
 *
 * A line ends with "\n", which becomes the closing zero byte of the line. A "\r" before it is
 * part of the line.
 *
 * When there is no line, what is left tells why: it is empty when every line was taken.
 * Otherwise it is a last line without a line end. Take that one as it is, or refuse it,
 * because a file that was cut off looks like that.
 *
 * @param char **rest
 *   What is left of the text. It moves behind the line, or stays where it is when there is no
 *   line.
 *
 * @return char*
 *   The line, in the place where it stood. NULL when no "\n" is left, or when rest or the
 *   text is NULL.
 */
char* st_take_line(char **rest);

/**
 * A text that is read piece by piece, from its start to its end.
 *
 * The reader needs no memory of its own, so it stands on the caller's stack, and
 * nothing has to be freed. st_reader_start() fills it. One that is only set to zero has an
 * empty text. Its field is for the library alone: st_reader_rest() gives what is left.
 *
 * Each function that takes a piece leaves the reader in one of two places: behind the
 * piece that it took, or, after a refusal, where it was.
 */
struct st_reader {

  /**
   * What nobody has taken yet, with the closing zero byte of the text. NULL stands for an
   * empty text.
   *
   * @var const char *rest.
   */
  const char *rest;
};

/**
 * Put a reader at the start of a text.
 *
 * The text stays the caller's. It has to stay as it is while the reader is used.
 *
 * @param struct st_reader *reader
 *   The reader.
 * @param const char *text
 *   The text. It can be empty: the reader is at its end then.
 *
 * @return enum st_status
 *   ST_OK, or ST_BAD_ARGUMENT for a NULL. Without a text, the reader has an empty one.
 */
enum st_status st_reader_start(struct st_reader *reader, const char *text);

/**
 * Give the next character, without taking it.
 *
 * @param const struct st_reader *reader
 *   The reader.
 *
 * @return char
 *   The character. '\0' at the end of the text, and only there, or when the reader is
 *   NULL.
 */
char st_reader_character(const struct st_reader *reader);

/**
 * Give what is left of the text, for example to show where a mistake stands.
 *
 * @param const struct st_reader *reader
 *   The reader.
 *
 * @return const char*
 *   The place in the caller's text itself. An empty text at its end, or when the
 *   reader is NULL.
 */
const char* st_reader_rest(const struct st_reader *reader);

/**
 * Step over the next character. At the end of the text, nothing happens.
 *
 * @param struct st_reader *reader
 *   The reader; nothing happens when it is NULL.
 */
void st_reader_step(struct st_reader *reader);

/**
 * Step over all blanks that come next: spaces, tabs, line ends and the other control
 * characters, which are the characters from 1 to 32.
 *
 * @param struct st_reader *reader
 *   The reader; nothing happens when it is NULL.
 */
void st_reader_skip_blanks(struct st_reader *reader);

/**
 * Take a text when it comes next.
 *
 * It compares characters, and knows nothing about words: "true" is taken from "trueish" too, and
 * "ish" is left. Look at st_reader_character() when something must follow, or must not.
 *
 * @param struct st_reader *reader
 *   The reader.
 * @param const char *text
 *   The text. An empty one is always there.
 *
 * @return enum st_status
 *   ST_OK when the text was taken, ST_WRONG_FORM when another one comes, and ST_BAD_ARGUMENT for a
 *   NULL.
 */
enum st_status st_reader_take_text(struct st_reader *reader, const char *text);

/**
 * Take a number of characters.
 *
 * @param struct st_reader *reader
 *   The reader.
 * @param size_t count
 *   The number of characters. Each byte counts as one.
 *
 * @return char*
 *   The characters with a closing zero byte, which the caller frees with allocator_free().
 *   NULL when fewer are left, the reader is NULL, or the memory is missing.
 */
char* st_reader_take_characters(struct st_reader *reader, size_t count);

/**
 * Take the part between two marks, such as the quotes around a text. The marks are
 * taken too, but aren't given.
 *
 * @param struct st_reader *reader
 *   The reader, on the first mark.
 * @param char first_mark
 *   The character before the part. '\0' is refused, because nothing follows it.
 * @param char last_mark
 *   The character behind the part. The part ends at the first one that comes. With
 *   '\0', the part is all that is left.
 *
 * @return char*
 *   The part with a closing zero byte, which the caller frees with allocator_free(). NULL
 *   when a mark isn't there, the reader is NULL, or the memory is missing.
 */
char* st_reader_take_between(struct st_reader *reader, char first_mark, char last_mark);

/**
 * Take a number, in the form that st_parse_double() reads.
 *
 * It ends before the first character that no number has, so before everything but digits, "+", "-",
 * ".", "e" and "E". All of it must be one number: "10-20" and "5em" are refused.
 *
 * When no number comes next, it is ST_WRONG_FORM, also at the end of the text. To tell the end of a
 * list from a mistake, look at st_reader_character(): it is '\0' only there.
 *
 * @param struct st_reader *reader
 *   The reader.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return enum st_status
 *   ST_OK when the number was taken. Otherwise the reason why not, as for st_parse_double(), and
 *   nothing is taken. In every language, the characters that a number can have are copied, which
 *   needs memory. When none of them comes next, nothing is copied.
 */
enum st_status st_reader_take_double(struct st_reader *reader, double *value_out);

#endif // STR_READER_H
