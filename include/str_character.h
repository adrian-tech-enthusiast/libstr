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
 * @file str_character.h
 * @brief Write, count and look at the characters of UTF-8, and cut a text between two of them.
 *
 * @see https://www.rfc-editor.org/rfc/rfc3629
 *   RFC 3629, "UTF-8, a transformation format of ISO 10646", 2003.
 */

#ifndef STR_CHARACTER_H
#define STR_CHARACTER_H

#include <stddef.h>
#include <stdint.h>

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
size_t str_write_utf8(uint32_t character, char *bytes);

/**
 * Find out how much of a text fits without a character that is cut: for a message with
 * little room, for example, or behind snprintf(), which cuts between any two bytes.
 *
 * The start ends with a whole character of UTF-8. When the last one lost a part of its
 * bytes, what is left of it isn't counted. Like str_text_end(), it looks at the marks of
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
size_t str_text_start(const char *text, size_t most_bytes);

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
const char* str_text_end(const char *text, size_t most_bytes);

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
int str_end_cut_text(char *text, size_t size, int length);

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
size_t str_count_characters(const char *text);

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
size_t str_control_length(const char *text);

/**
 * Replace each control character of a text with one space, in the text itself. The control
 * characters are those of str_control_length(): a line break and a tab are among them.
 *
 * One with two bytes becomes one space too, so the text can get shorter.
 *
 * @param char *text
 *   The text. NULL does nothing.
 */
void str_replace_controls(char *text);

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
size_t str_byte_order_mark_length(const char *text, size_t most_bytes);

#endif // STR_CHARACTER_H
