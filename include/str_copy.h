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
 * @file str_copy.h
 * @brief Copy a text to new memory, or into an array that is there, and end a text that somebody
 *   else wrote into an array.
 *
 * The functions whose names end in _into write into an array of the caller. The others give new
 * memory, which the caller frees with allocator_free().
 */

#ifndef STR_COPY_H
#define STR_COPY_H

#include <stddef.h>
#include "str_status_codes.h"

/**
 * Copy a text to a new block.
 *
 * @param const char *text
 *   The text.
 *
 * @return char*
 *   The copy, which the caller frees with allocator_free(). NULL when the text is NULL, or the
 *   memory is missing.
 */
char* str_copy_text(const char *text);

/**
 * Copy the first characters of a text to a new block, and add a closing zero byte.
 *
 * @param const char *text
 *   The text. It needs no closing zero byte, and one among the characters is copied like any other.
 * @param size_t length
 *   The number of characters to copy. The text must have as many.
 *
 * @return char*
 *   The copy, which the caller frees with allocator_free(). NULL when the text is NULL, the length
 *   is too large for a block, or the memory is missing.
 */
char* str_copy_characters(const char *text, size_t length);

/**
 * Copy a text that may be missing: a field of a struct that can stay empty, for example.
 *
 * str_copy_text() gives NULL for no text and for no memory. Here the two are different.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param char **copy_out
 *   Receives the copy, which the caller frees with allocator_free(). It receives NULL when there is
 *   no text, and when the memory is missing.
 *
 * @return enum str_status
 *   STR_OK, also without a text; STR_NO_MEMORY; STR_BAD_ARGUMENT when copy_out is NULL.
 */
enum str_status str_copy_optional_text(const char *text, char **copy_out);

/**
 * Copy a text into an array, or as much of its start as fits.
 *
 * A text that fits is copied whole, whatever its bytes are: the name of an old file, for example,
 * can be no UTF-8. Only a text that is too long is cut, and then no character of UTF-8 is cut in
 * the middle: the whole character is left away.
 *
 * Who has to know whether something is missing asks before the call: strlen(text) >= size.
 *
 * @param const char *text
 *   The text. It may stand in the array itself. NULL gives an empty copy.
 * @param char *copy_out
 *   Receives the text or its start, with a closing zero byte. NULL does nothing.
 * @param size_t size
 *   The number of bytes of the array, with the one for the closing zero byte. With 0, nothing is
 *   written. Take sizeof() of the array for it, not of a pointer to it: sizeof() of a pointer gives
 *   the size of the pointer, not of the array behind it.
 */
void str_copy_text_into(const char *text, char *copy_out, size_t size);

/**
 * Copy the first characters of a text into an array, or as many of them as fit. In everything else
 * it is like str_copy_text_into().
 *
 * @param const char *text
 *   The text. It needs no closing zero byte when it has as many characters as length says.
 * @param size_t length
 *   The most characters to copy. A text with a closing zero byte ends there at the latest.
 * @param char *copy_out
 *   Receives the characters, with a closing zero byte.
 * @param size_t size
 *   The number of bytes of the array, with the one for the closing zero byte. Take sizeof() of the
 *   array for it, not of a pointer to it: sizeof() of a pointer gives the size of the pointer, not
 *   of the array behind it.
 */
void str_copy_characters_into(const char *text, size_t length, char *copy_out, size_t size);

/**
 * Append a text to the one that an array holds, or as much of its start as fits: a line of several
 * pieces, for example, in a program that may not ask for memory there.
 *
 * A text that fits is appended whole, whatever its bytes are. Only a text that is too long is cut,
 * and then no character of UTF-8 is cut in the middle: the whole character is left away.
 *
 * A shorter text can still fit behind one that was cut. So who wants no gap in the line stops at
 * the first answer that isn't STR_OK. Who wants all of a text or nothing of it takes strlen(line)
 * before the call, and ends the line there again after STR_TOO_LARGE.
 *
 * @param const char *text
 *   The text. It may stand in the array itself.
 * @param char *line
 *   The array. It holds a text with a closing zero byte, an empty one at first. It keeps that text,
 *   and the new one follows.
 * @param size_t size
 *   The number of bytes of the array, with the one for the closing zero byte. Take sizeof() of the
 *   array for it, not of a pointer to it: sizeof() of a pointer gives the size of the pointer, not
 *   of the array behind it.
 *
 * @return enum str_status
 *   STR_OK when the whole text is there. STR_TOO_LARGE when it was cut, maybe to nothing.
 *   STR_BAD_ARGUMENT when a pointer is NULL, or no zero byte is among the bytes of the array, as
 *   with a size of 0: nothing is written then.
 */
enum str_status str_append_text_into(const char *text, char *line, size_t size);

/**
 * End a text that snprintf() may have cut with a whole character.
 *
 * snprintf() cuts between any two bytes, so what is left of the last character can be no UTF-8 any
 * more. It is taken away here. After an error of snprintf(), the text is empty: C doesn't say what
 * stands there.
 *
 * Who has to know whether something is missing asks what snprintf() returned: length < 0 or
 * length >= size.
 *
 * @param char *text
 *   What snprintf() wrote. A whole text stays as it is. NULL does nothing.
 * @param size_t size
 *   The size that snprintf() got. With 0, nothing is written. Take sizeof() of the array that
 *   snprintf() wrote into for it, not of a pointer to it: sizeof() of a pointer gives the size of
 *   the pointer, not of the array behind it.
 * @param int length
 *   What snprintf() returned: the length of the whole text, or a number below 0 after an error.
 */
void str_end_cut_text(char *text, size_t size, int length);

/**
 * End a text that somebody else wrote into an array: a function of a caller, for example, that got
 * some room for a reason.
 *
 * Such a text can have no closing zero byte, and it can be cut between any two bytes. Afterwards it
 * always has its zero byte. A text that fills its room ends behind a whole character of UTF-8: when
 * the last one lost a part of its bytes, what is left of it is taken away. Nobody can know whether
 * such a text was cut, so a last byte that begins a character goes in every case. A text that ends
 * earlier stays as it is, whatever its bytes are.
 *
 * str_end_cut_text() is for a program that called snprintf() itself: what snprintf() returned says
 * whether the text was cut.
 *
 * @param char *text
 *   The array. At least its first byte has to be set; nothing is read behind a zero byte. NULL does
 *   nothing.
 * @param size_t size
 *   The number of bytes of the array. With 0, nothing is read or written. Take sizeof() of the
 *   array for it, not of a pointer to it: sizeof() of a pointer gives the size of the pointer, not
 *   of the array behind it.
 *
 * @return size_t
 *   The length of the text now, without its zero byte. It is 0 for an empty one, and for NULL or a
 *   size of 0.
 */
size_t str_end_text(char *text, size_t size);

/**
 * Free the texts of an array, and the array itself.
 *
 * @param char **texts
 *   The array. It and each of its texts came from the allocator, as the copies of str_copy_text()
 *   do. A place without a text holds NULL. An array that is NULL has nothing to free.
 * @param size_t count
 *   How many places it has.
 */
void str_free_texts(char **texts, size_t count);

#endif // STR_COPY_H
