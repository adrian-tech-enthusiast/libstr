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
 * @file strutils.h
 * @brief Read a text piece by piece or line by line, build one that grows, convert between
 *   numbers and texts, answer the short questions about a text, count the edits between two,
 *   copy and cut texts, and write and look at the characters of UTF-8.
 *
 * Every block that these functions give comes from liballocator. The caller gives
 * it back with allocator_free(), and never with free().
 *
 * @see https://www.rfc-editor.org/rfc/rfc3629
 *   RFC 3629, "UTF-8, a transformation format of ISO 10646", 2003.
 * @see https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf
 *   The C11 standard in its last public draft, N1570, 2011.
 */

#ifndef STRUTILS_H
#define STRUTILS_H

#include <stddef.h>
#include <stdint.h>

/**
 * Room for the text of any double that st_write_double() or st_write_short_double()
 * writes: the sign, 17 digits, the point, an exponent such as e-308, and the closing
 * zero byte.
 */
#define ST_DOUBLE_TEXT_SIZE 25

/**
 * What came of reading a number. Only a number that was read is 0.
 */
enum st_number_status {

  /**
   * The number was read.
   */
  ST_NUMBER_READ = 0,

  /**
   * The text isn't one number, such as "", "1e" and "5em", or a pointer is NULL.
   */
  ST_NUMBER_WRONG = 1,

  /**
   * The text is a number, but its type can't hold one this large, such as "1e999" for a
   * double.
   */
  ST_NUMBER_TOO_LARGE = 2,

  /**
   * There is no memory. The text can be a number that is read well the next time.
   */
  ST_NUMBER_NO_MEMORY = 3,
};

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
 * A text that grows at its end, piece by piece. It owns its memory.
 *
 * It remembers a refused piece: every later one is refused too, until
 * st_buffer_take_text() gives NULL. Otherwise the text would have a hole. So a program
 * can append as often as it likes, and look once, at the end:
 *
 *   struct st_buffer *buffer = st_buffer_create(64);
 *   st_buffer_append(buffer, "The price is ");
 *   st_buffer_append_double(buffer, 12.5);
 *   char *text = st_buffer_take_text(buffer);
 *   st_buffer_destroy(buffer);
 *
 * Then text is NULL when anything went wrong, also when there was no memory for the
 * buffer itself.
 */
struct st_buffer;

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
 * @return int
 *   0 on success. 1 when a pointer is NULL. Without a text, the reader has an empty
 *   one.
 */
int st_reader_start(struct st_reader *reader, const char *text);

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
 * It compares characters, and knows nothing about words: "true" is taken from
 * "trueish" too, and "ish" is left. Look at st_reader_character() when something must
 * follow, or must not.
 *
 * @param struct st_reader *reader
 *   The reader.
 * @param const char *text
 *   The text. An empty one is always there.
 *
 * @return int
 *   0 when the text was taken. 1 when another one comes, or a pointer is NULL.
 */
int st_reader_take_text(struct st_reader *reader, const char *text);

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
 * It ends before the first character that no number has, so before everything but
 * digits, "+", "-", ".", "e" and "E". All of it must be one number: "10-20" and "5em"
 * are refused.
 *
 * When no number comes next, it is ST_NUMBER_WRONG, also at the end of the text. To tell
 * the end of a list from a mistake, look at st_reader_character(): it is '\0' only there.
 *
 * @param struct st_reader *reader
 *   The reader.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return enum st_number_status
 *   ST_NUMBER_READ, which is 0, when the number was taken. Otherwise the reason why not,
 *   and nothing is taken. In every language, the characters that a number can have are
 *   copied, which needs memory. When none of them comes next, nothing is copied.
 */
enum st_number_status st_reader_take_double(struct st_reader *reader, double *value_out);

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
 * Create an empty buffer.
 *
 * @param size_t capacity
 *   The number of characters that it has room for at first. It grows when it needs
 *   more, so this only saves time.
 *
 * @return struct st_buffer*
 *   The buffer, which st_buffer_destroy() frees. NULL when the memory is missing, or
 *   the capacity is too large for a block. Every function below takes that NULL, and
 *   refuses.
 */
struct st_buffer* st_buffer_create(size_t capacity);

/**
 * Free a buffer, with the text that nobody took.
 *
 * @param struct st_buffer *buffer
 *   The buffer; nothing happens when it is NULL.
 */
void st_buffer_destroy(struct st_buffer *buffer);

/**
 * Append a text.
 *
 * @param struct st_buffer *buffer
 *   The buffer. It gets all of the text or nothing.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, the memory is missing, or an earlier piece
 *   was refused.
 */
int st_buffer_append(struct st_buffer *buffer, const char *text);

/**
 * Append a text between two double quotes. A quote inside the text stays as it is.
 *
 * @param struct st_buffer *buffer
 *   The buffer. It gets the text with both quotes or nothing.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, the memory is missing, or an earlier piece
 *   was refused.
 */
int st_buffer_append_quoted(struct st_buffer *buffer, const char *text);

/**
 * Append a number, as st_write_double() writes it.
 *
 * @param struct st_buffer *buffer
 *   The buffer. It gets all of the number or nothing.
 * @param double value
 *   The number.
 *
 * @return int
 *   0 on success. 1 when the buffer is NULL, the memory is missing, or an earlier
 *   piece was refused.
 */
int st_buffer_append_double(struct st_buffer *buffer, double value);

/**
 * Take the text out of a buffer. The buffer is empty then in every case, also after a
 * piece that was refused, and can build another one.
 *
 * @param struct st_buffer *buffer
 *   The buffer.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(). It is an empty text when
 *   nothing was appended. NULL when a piece was refused, the buffer is NULL, or the
 *   memory is missing.
 */
char* st_buffer_take_text(struct st_buffer *buffer);

/**
 * Write a whole number as a text.
 *
 * @param int value
 *   The number.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(). NULL when the memory is
 *   missing.
 */
char* st_itos(int value);

/**
 * Write a long double as a text for a person to read.
 *
 * It has 13 decimals, and no exponent. So a number loses its later digits, and a small
 * one becomes 0, with its sign: -1e-20 is "-0.0000000000000". For a text that a program
 * reads back, take st_write_double().
 *
 * The decimal sign is a point, whatever language the program has set. Infinity and
 * "not a number" become "inf" and "nan", the second one always without a sign.
 *
 * @param long double value
 *   The number.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(). NULL when the memory is
 *   missing.
 */
char* st_ldtos(long double value);

/**
 * Write a double as a text that gives the same double when it is read.
 *
 * The text has up to 17 significant digits, as many as any double needs to be read back
 * (DBL_DECIMAL_DIG in C11, section 5.2.4.2.2). Zeros at the end of the decimals are left
 * out, and an exponent stands there when the number needs one: "-0.10000000000000001",
 * "0.5" or "1e+22". The decimal sign is a point, whatever language the program has set.
 * st_parse_double() reads the text back bit for bit. Infinity and "not a number" become
 * "inf" and "nan", which st_parse_double() refuses. "nan" never has a sign.
 *
 * @param double value
 *   The number.
 * @param char *text
 *   Receives the text with its closing zero byte, on success only.
 * @param size_t size
 *   The number of bytes at text. ST_DOUBLE_TEXT_SIZE is enough for every double.
 *
 * @return int
 *   0 on success. 1 when text is NULL, or size is too small.
 */
int st_write_double(double value, char *text, size_t size);

/**
 * Write a double short, for a person to read: "0.1", and not
 * "0.10000000000000001".
 *
 * It takes the fewest digits with which printf() writes a text that gives the same
 * double when it is read. For a few powers of two, such as 2^-44, there is another
 * text that is one digit shorter.
 *
 * A whole number from -2^53 to 2^53 stands in full, such as "20000". Every other
 * number has 1 to 17 significant digits, and an exponent when it needs one, such as
 * "1e+22". In everything else it is like st_write_double(): the decimal sign is a
 * point in every language, st_parse_double() reads the text back bit for bit, and
 * infinity and "not a number" become "inf" and "nan", the second one always
 * without a sign.
 *
 * @param double value
 *   The number.
 * @param char *text
 *   Receives the text with its closing zero byte, on success only.
 * @param size_t size
 *   The number of bytes at text. ST_DOUBLE_TEXT_SIZE is enough for every double.
 *
 * @return int
 *   0 on success. 1 when text is NULL, or size is too small.
 */
int st_write_short_double(double value, char *text, size_t size);

/**
 * Read a whole number from the first characters of a text, or refuse it.
 *
 * All of these characters must be digits. Leading zeros are accepted. A space, a
 * sign and any other character are refused.
 *
 * @param const char *text
 *   The text. It doesn't need a closing zero byte.
 * @param size_t length
 *   The number of characters to read.
 * @param size_t *value_out
 *   Receives the number, on success only.
 *
 * @return enum st_number_status
 *   ST_NUMBER_READ, which is 0, on success; otherwise the reason why not. With a length of
 *   0, it is ST_NUMBER_WRONG. It needs no memory, so it never gives ST_NUMBER_NO_MEMORY.
 */
enum st_number_status st_parse_size(const char *text, size_t length, size_t *value_out);

/**
 * Read a whole number in the one form that a program writes: like st_parse_size(), but a zero
 * may only stand alone. So two different texts are never the same number, such as the names
 * "part-7" and "part-07".
 *
 * @param const char *text
 *   The text. It doesn't need a closing zero byte.
 * @param size_t length
 *   The number of characters to read.
 * @param size_t *value_out
 *   Receives the number, on success only.
 *
 * @return enum st_number_status
 *   What st_parse_size() gives; ST_NUMBER_WRONG for a zero in front of another digit.
 */
enum st_number_status st_parse_plain_size(const char *text, size_t length, size_t *value_out);

/**
 * Read a whole number above 0 in the one form that a program writes: like
 * st_parse_plain_size(), but 0 is refused too. An id that counts from 1 is such a number.
 *
 * @param const char *text
 *   The text. It doesn't need a closing zero byte.
 * @param size_t length
 *   The number of characters to read.
 * @param size_t *value_out
 *   Receives the number, on success only.
 *
 * @return enum st_number_status
 *   What st_parse_plain_size() gives; ST_NUMBER_WRONG for 0.
 */
enum st_number_status st_parse_positive_size(const char *text, size_t length, size_t *value_out);

/**
 * Read a decimal number from a whole text, or refuse the text.
 *
 * The text must be one number and nothing else, in the first of the forms that
 * strtod() reads (C11, section 7.22.1.3): a sign or none, digits with one point or
 * none, and an exponent or none, such as "-12.5e3". "1." and ".5" are numbers too.
 * A space, text around the number, hexadecimal digits, "inf" and "nan" are
 * refused. The decimal sign is a point, whatever language the program has set. A
 * number that is too small for a double gives what strtod() gives: the nearest
 * one, or 0.
 *
 * errno stays as it was.
 *
 * @param const char *text
 *   The text, with its closing zero byte.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return enum st_number_status
 *   ST_NUMBER_READ, which is 0, on success; otherwise the reason why not. Memory is only
 *   needed for a text with a point, in a language with another decimal sign.
 */
enum st_number_status st_parse_double(const char *text, double *value_out);

/**
 * Read a decimal number from a whole text as a long double, or refuse the text.
 *
 * In everything but the type it is like st_parse_double(): the same texts are
 * numbers, a number that is too small gives the nearest long double, and errno stays
 * as it was.
 *
 * @param const char *text
 *   The text, with its closing zero byte.
 * @param long double *value_out
 *   Receives the number, on success only.
 *
 * @return enum st_number_status
 *   ST_NUMBER_READ, which is 0, on success; otherwise the reason why not, as
 *   st_parse_double() gives it.
 */
enum st_number_status st_parse_long_double(const char *text, long double *value_out);

/**
 * Tell whether a character is one of the digits 0 to 9.
 *
 * isdigit() of the C library gives the same answer, but it takes an unsigned char: a letter
 * with an accent can be a wrong argument for it. This one is static inline because a program
 * that reads numbers asks it for every character.
 *
 * @param char character
 *   The character.
 *
 * @return int
 *   1 when it is; otherwise 0, also for the closing zero byte.
 */
static inline int st_is_digit(char character) {
  return character >= '0' && character <= '9';
}

/**
 * Count the digits 0 to 9 that a text begins with.
 *
 * It is static inline for the same reason as st_is_digit().
 *
 * @param const char *text
 *   The text, or NULL.
 *
 * @return size_t
 *   How many digits stand before the first other character; 0 when the text begins with another
 *   one, and for NULL.
 */
static inline size_t st_digits_length(const char *text) {
  if (text == NULL) {
    return 0;
  }
  size_t length = 0;
  while (st_is_digit(text[length])) {
    length++;
  }
  return length;
}

/**
 * Read the value of a hexadecimal digit.
 *
 * @param char digit
 *   The digit, in capitals or not.
 *
 * @return int
 *   The value from 0 to 15, or -1 when the character is no such digit.
 */
int st_hexadecimal_value(char digit);

/**
 * Tell whether there is nothing to read: no text at all, or an empty one.
 *
 * @param const char *text
 *   The text, or NULL.
 *
 * @return int
 *   1 for NULL and for ""; otherwise 0. A blank is something to read.
 */
int st_is_empty(const char *text);

/**
 * Tell whether an array has a text at each of its places. An empty text is one.
 *
 * @param const char *const *texts
 *   The array.
 * @param size_t count
 *   How many places it has.
 *
 * @return int
 *   1 when none of them is NULL, also when it has no places; otherwise 0, also when texts is
 *   NULL and should have some.
 */
int st_are_given(const char *const *texts, size_t count);

/**
 * Tell whether some characters are the same as a whole other text: the name in
 * "--name=value", for example, or a cell of a line.
 *
 * @param const char *text
 *   The characters. They need no closing zero byte, and more may follow.
 * @param size_t length
 *   How many there are.
 * @param const char *expected
 *   The other text, with its closing zero byte.
 *
 * @return int
 *   1 when both have the same bytes and the same length; otherwise 0, also when one of them
 *   is NULL.
 */
int st_is_same_text(const char *text, size_t length, const char *expected);

/**
 * Tell what follows the beginning of a text: "12" for "after-12" and "after-".
 *
 * @param const char *text
 *   The text, or NULL.
 * @param const char *beginning
 *   What it should begin with. Every text begins with the empty one.
 *
 * @return const char*
 *   The place in the text right behind the beginning, which is the closing zero byte when
 *   nothing follows. NULL when the text begins with something else, or one of the two is
 *   NULL. So the result can be the text of the next call, and only the last one has to be
 *   looked at.
 */
const char* st_text_after(const char *text, const char *beginning);

/**
 * Find a text in an array of texts.
 *
 * @param const char *text
 *   The text to look for.
 * @param const char *const *texts
 *   The array. A place may be NULL: no text is found there.
 * @param size_t count
 *   How many places it has.
 *
 * @return size_t
 *   The first place that has the same text, counted from 0. count when there is none, and
 *   when text or texts is NULL.
 */
size_t st_find_text(const char *text, const char *const *texts, size_t count);

/**
 * Count the different texts of an array: 2 for "red", "blue" and "red".
 *
 * Each text is compared with the ones before it, up to the first that is the same. So a long
 * array of texts that are all different takes a while.
 *
 * @param const char *const *texts
 *   The array. A place may be NULL: it has no text, and isn't counted.
 * @param size_t count
 *   How many places it has.
 *
 * @return size_t
 *   How many different texts there are; 0 when texts is NULL.
 */
size_t st_count_different_texts(const char *const *texts, size_t count);

/**
 * Count the edits that turn one text into another. Each edit adds, drops or changes one
 * character. So a program can find the word that a user probably meant: the one with the
 * fewest edits.
 *
 * It is the distance of Levenshtein, 1966, by the method of Wagner and Fischer. A character is
 * a byte here, so a letter with an accent counts as the two that it has in UTF-8.
 *
 * @see https://doi.org/10.1145/321796.321811
 *   Wagner, R. A. and Fischer, M. J. (1974). The String-to-String Correction Problem.
 *   Journal of the ACM, 21(1), 168-173.
 *
 * @param const char *text
 *   The characters of the first text. They need no closing zero byte, and more may follow.
 * @param size_t length
 *   How many there are.
 * @param const char *expected
 *   The other text, with its closing zero byte.
 * @param size_t *counts
 *   Room for the numbers in between. What stands there afterwards means nothing.
 * @param size_t count_room
 *   How many numbers fit. It takes one more than the other text has characters.
 *
 * @return size_t
 *   The smallest number of edits, which is 0 for the same text. SIZE_MAX when there is too
 *   little room, or a pointer is NULL.
 */
size_t st_count_edits(const char *text, size_t length, const char *expected, size_t *counts, size_t count_room);

/**
 * Copy a text to a new block.
 *
 * The function is plain C11, so callers need no POSIX string function.
 *
 * @param const char *string
 *   The text.
 *
 * @return char*
 *   The copy with its closing zero byte, which the caller frees with allocator_free(). NULL
 *   when string is NULL, or the memory is missing.
 */
char* st_copy_string(const char *string);

/**
 * Copy a text that may be missing: a field of a struct that can stay empty, for example.
 *
 * st_copy_string() gives NULL for no text and for no memory. Here the two are different.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param char **copy_out
 *   Receives the copy, which the caller frees with allocator_free(). It receives NULL when
 *   there is no text, and when the memory is missing.
 *
 * @return int
 *   0 on success, also without a text. 1 when the memory is missing, or copy_out is NULL.
 */
int st_copy_optional_string(const char *text, char **copy_out);

/**
 * Free the texts of an array, and the array itself.
 *
 * @param char **texts
 *   The array. It and each of its texts came from the allocator, as the copies of
 *   st_copy_string() do. A place without a text holds NULL. An array that is NULL has nothing
 *   to free.
 * @param size_t count
 *   How many places it has.
 */
void st_free_texts(char **texts, size_t count);

/**
 * Copy the first characters of a text to a new block, and add a closing zero byte.
 *
 * A zero byte among these characters is copied like any other character.
 *
 * @param const char *text
 *   The text. It doesn't need a closing zero byte.
 * @param size_t length
 *   The number of characters to copy. The text must have as many.
 *
 * @return char*
 *   The copy, which the caller frees with allocator_free(). NULL when text is NULL,
 *   the length is too large for a block, or the memory is missing.
 */
char* st_copy_characters(const char *text, size_t length);

/**
 * Write a character as UTF-8, as section 3 of RFC 3629 describes it.
 *
 * It writes no closing zero byte, so a caller can put characters one after the other.
 *
 * @param uint32_t character
 *   The number of the character in Unicode.
 * @param char *bytes
 *   Receives the bytes of the character, on success only. It needs room for as
 *   many as the character has; 4 are enough for each.
 *
 * @return size_t
 *   The number of bytes written, 1 to 4. 0 when bytes is NULL or the number is no
 *   character: half of a surrogate pair, 0xD800 to 0xDFFF, or above 0x10FFFF.
 */
size_t st_write_utf8(uint32_t character, char *bytes);

/**
 * Give the end of a text, with no more bytes than asked for: of a long path in a
 * message, for example, the part with the name of the file.
 *
 * A text that fits is given whole. A longer one is cut, and its end never starts in the
 * middle of a character of UTF-8, but at the next one. For that it looks at the mark of
 * the bytes that follow the first one (section 3 of RFC 3629), and at nothing else: it
 * doesn't check that the text is UTF-8.
 *
 * @param const char *text
 *   The text.
 * @param size_t most_bytes
 *   The most bytes that the end may have, without the closing zero byte.
 *
 * @return const char*
 *   A place in the text itself: its start when the whole text fits. NULL when text
 *   is NULL.
 */
const char* st_text_end(const char *text, size_t most_bytes);

/**
 * Find out how much of a text fits without a character that is cut: for a message with
 * little room, for example, or behind snprintf(), which cuts between any two bytes.
 *
 * The start ends with a whole character of UTF-8. When the last one lost a part of its
 * bytes, what is left of it isn't counted. Like st_text_end(), it looks at the marks of
 * the bytes alone, and doesn't check that the text is UTF-8.
 *
 * @param const char *text
 *   The text. It needs no closing zero byte when it has as many bytes as most_bytes says.
 * @param size_t most_bytes
 *   The most bytes that the start may have.
 *
 * @return size_t
 *   The number of bytes of the start. 0 when text is NULL, or not even the first
 *   character fits.
 */
size_t st_text_start(const char *text, size_t most_bytes);

/**
 * Copy a text into an array, or as much of its start as fits.
 *
 * A text that fits is copied whole, whatever its bytes are: the name of an old file, for
 * example, can be no UTF-8. Only a text that is too long is cut, and then no character of UTF-8
 * is cut in the middle: like st_text_start(), it leaves the whole character away.
 *
 * @param const char *text
 *   The text. It needs no closing zero byte when it has as many bytes as length says. It may
 *   stand in the array itself.
 * @param size_t length
 *   How many bytes the text has. A text with a closing zero byte ends there at the latest, so
 *   SIZE_MAX stands for the whole of it.
 * @param char *copy
 *   Receives the text or its start, with a closing zero byte.
 * @param size_t size
 *   The number of bytes at copy, with the one for the closing zero byte.
 *
 * @return int
 *   0 when the whole text was copied. 1 when something is missing at the end; with a size of 0,
 *   nothing was written. Also 1 when text or copy is NULL: a NULL text gives an empty copy.
 */
int st_copy_start(const char *text, size_t length, char *copy, size_t size);

/**
 * End a text that snprintf() may have cut with a whole character.
 *
 * snprintf() cuts between any two bytes, so what is left of the last character can be no
 * UTF-8 any more. It is taken away here.
 *
 * @param char *text
 *   What snprintf() wrote. A whole text stays as it is.
 * @param size_t size
 *   The size that snprintf() got.
 * @param int length
 *   What it returned: the length of the whole text, or a number below 0 after an error.
 *
 * @return int
 *   0 when the text is whole. 1 when it was cut, and after an error of snprintf(): the text is
 *   empty then, because C doesn't say what stands there. With a size of 0 or a NULL text,
 *   nothing is written.
 */
int st_end_cut_text(char *text, size_t size, int length);

/**
 * Count the characters of a text in UTF-8.
 *
 * It counts the bytes that begin a character (section 3 of RFC 3629), and doesn't check that
 * the text is UTF-8. It isn't always the width on a screen: a character can be two columns
 * wide there, and an accent that is a character of its own has no width.
 *
 * @param const char *text
 *   The text, with its closing zero byte.
 *
 * @return size_t
 *   The number of characters; 0 when text is NULL.
 */
size_t st_count_characters(const char *text);

/**
 * Look for a control character at the start of a text. In a terminal, such a character
 * can move the cursor or hide a line, so text from outside shouldn't bring one along.
 *
 * These are U+0001 to U+001F and U+007F with one byte, and U+0080 to U+009F with two
 * bytes in UTF-8. A tab and a line end are among them.
 *
 * @param const char *text
 *   The text, with its closing zero byte.
 *
 * @return size_t
 *   The number of its bytes, 1 or 2. 0 when the text begins with another character, is
 *   empty, or is NULL.
 */
size_t st_control_length(const char *text);

/**
 * Replace each control character of a text with one space, in the text itself. The control
 * characters are those of st_control_length(): a line break and a tab are among them.
 *
 * One with two bytes becomes one space too, so the text can get shorter.
 *
 * @param char *text
 *   The text. NULL does nothing.
 */
void st_replace_controls(char *text);

/**
 * Tell how many bytes the byte-order mark at the start of a text has. Some editors write this
 * mark, U+FEFF, in front of a file in UTF-8. It is no part of what the file says.
 *
 * @param const char *text
 *   The text.
 * @param size_t most_bytes
 *   The most bytes to look at. A text with a closing zero byte ends there at the latest.
 *
 * @return size_t
 *   3 when the text begins with the mark; otherwise 0, also when text is NULL.
 */
size_t st_byte_order_mark_length(const char *text, size_t most_bytes);

#endif // STRUTILS_H
