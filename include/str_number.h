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
 * @file str_number.h
 * @brief Write a number as a text, and read one from a text.
 *
 * The decimal sign is a point, whatever language the program has set. Reading refuses everything
 * that isn't one number, and errno stays as it was.
 *
 * The functions that write need an array of a fixed size, which has room for every number. gcc and
 * clang warn about an array that is smaller, and about NULL. So they can't fail, and give nothing.
 *
 * @see https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf
 *   The C11 standard in its last public draft, N1570, 2011.
 */

#ifndef STR_NUMBER_H
#define STR_NUMBER_H

#include <stdbool.h>
#include <stddef.h>
#include "str_status_codes.h"

/**
 * Room for the text of any int: the sign, 10 digits and the closing zero byte.
 */
#define STR_INT_TEXT_SIZE 12

/**
 * Room for the text of any size_t of up to 64 bits: 20 digits and the closing zero byte.
 */
#define STR_SIZE_TEXT_SIZE 21

/**
 * Room for the text of any double that str_write_double() or str_write_short_double() writes: the
 * sign, 17 digits, the point, an exponent such as e-308, and the closing zero byte.
 */
#define STR_DOUBLE_TEXT_SIZE 25

/**
 * Write a whole number as a text.
 *
 * @param int value
 *   The number.
 * @param char text_out[static STR_INT_TEXT_SIZE]
 *   Receives the text with its closing zero byte. The compiler can't see how much room is behind
 *   a plain char *.
 */
void str_write_int(int value, char text_out[static STR_INT_TEXT_SIZE]);

/**
 * Write a count or a size as a text. str_parse_size() and str_parse_plain_size() read it back.
 *
 * @param size_t value
 *   The number.
 * @param char text_out[static STR_SIZE_TEXT_SIZE]
 *   Receives the text with its closing zero byte. The compiler can't see how much room is behind
 *   a plain char *.
 */
void str_write_size(size_t value, char text_out[static STR_SIZE_TEXT_SIZE]);

/**
 * Write a double as a text that gives the same double when it is read.
 *
 * The text has up to 17 significant digits, as many as any double needs to be read back
 * (DBL_DECIMAL_DIG in C11, section 5.2.4.2.2). Zeros at the end of the decimals are left out, and
 * an exponent stands there when the number needs one: "-0.10000000000000001", "0.5" or "1e+22".
 * str_parse_double() reads the text back bit for bit. Infinity and "not a number" become "inf" and
 * "nan", which str_parse_double() refuses. "nan" never has a sign.
 *
 * @param double value
 *   The number.
 * @param char text_out[static STR_DOUBLE_TEXT_SIZE]
 *   Receives the text with its closing zero byte. The compiler can't see how much room is behind
 *   a plain char *.
 */
void str_write_double(double value, char text_out[static STR_DOUBLE_TEXT_SIZE]);

/**
 * Write a double short, for a person to read: "0.1", and not "0.10000000000000001".
 *
 * It writes the shortest text that printf() writes with %g and that gives the same double when it
 * is read: the fixed form or the exponent form, whichever is shorter. A form with more digits can
 * be shorter, when it stands without an exponent: "90071992547409920" is shorter than
 * "9.007199254740992e+16". When two forms have the same length, the one with fewer digits is
 * written. For a few powers of two, such as 2^-44, there is another text that is one digit
 * shorter, but printf() gives only the nearest text of each length.
 *
 * A whole number from -2^53 to 2^53 stands in full, such as "20000", even when an exponent form
 * would be shorter. Every other number has 1 to 17 significant digits, and an exponent when the
 * shorter form has one, such as "1e+22". In everything else it is like str_write_double():
 * str_parse_double() reads the text back bit for bit, and infinity and "not a number" become
 * "inf" and "nan", the second one always without a sign.
 *
 * @param double value
 *   The number.
 * @param char text_out[static STR_DOUBLE_TEXT_SIZE]
 *   Receives the text with its closing zero byte. The compiler can't see how much room is behind
 *   a plain char *.
 */
void str_write_short_double(double value, char text_out[static STR_DOUBLE_TEXT_SIZE]);

/**
 * Read a decimal number from a whole text, or refuse the text.
 *
 * The text must be one number and nothing else, in the first of the forms that strtod() reads
 * (C11, section 7.22.1.3): a sign or none, digits with one point or none, and an exponent or none,
 * such as "-12.5e3". "1." and ".5" are numbers too. A space, text around the number, hexadecimal
 * digits, "inf" and "nan" are refused. A number that is too small for a double gives what strtod()
 * gives: the nearest one, or 0.
 *
 * @param const char *text
 *   The text, with its closing zero byte.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return enum str_status
 *   STR_OK, STR_WRONG_FORM or STR_TOO_LARGE. STR_BAD_ARGUMENT for a NULL. STR_NO_MEMORY can only
 *   come for a number with more characters than any program writes, because a shorter one needs no
 *   memory.
 */
enum str_status str_parse_double(const char *text, double *value_out);

/**
 * Read a decimal number from the first characters of a text, or refuse them: a number in the middle
 * of a line, for example.
 *
 * @param const char *text
 *   The text. It needs no closing zero byte.
 * @param size_t length
 *   The number of characters to read. All of them must be the number, so a zero byte among them is
 *   refused, and nothing behind the first character that fits no number is read.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return enum str_status
 *   As for str_parse_double(). With a length of 0, it is STR_WRONG_FORM.
 */
enum str_status str_parse_double_characters(const char *text, size_t length, double *value_out);

/**
 * Read a whole number from the first characters of a text, or refuse them.
 *
 * All of these characters must be digits. Leading zeros are accepted. A space, a sign and any other
 * character are refused, and nothing behind the first of them is read.
 *
 * @param const char *text
 *   The text. It needs no closing zero byte.
 * @param size_t length
 *   The number of characters to read.
 * @param size_t *value_out
 *   Receives the number, on success only.
 *
 * @return enum str_status
 *   STR_OK, STR_WRONG_FORM or STR_TOO_LARGE. STR_BAD_ARGUMENT for a NULL. With a length of 0, it is
 *   STR_WRONG_FORM. It needs no memory.
 */
enum str_status str_parse_size(const char *text, size_t length, size_t *value_out);

/**
 * Read a whole number in the one form that a program writes: like str_parse_size(), but a zero may
 * only stand alone. So two different texts are never the same number, such as the names "part-7"
 * and "part-07".
 *
 * @param const char *text
 *   The text. It needs no closing zero byte.
 * @param size_t length
 *   The number of characters to read.
 * @param size_t *value_out
 *   Receives the number, on success only.
 *
 * @return enum str_status
 *   What str_parse_size() gives; STR_WRONG_FORM for a zero in front of another digit.
 */
enum str_status str_parse_plain_size(const char *text, size_t length, size_t *value_out);

/**
 * Read a whole number above 0 in the one form that a program writes: like str_parse_plain_size(),
 * but 0 is refused too. An id that counts from 1 is such a number.
 *
 * @param const char *text
 *   The text. It needs no closing zero byte.
 * @param size_t length
 *   The number of characters to read.
 * @param size_t *value_out
 *   Receives the number, on success only.
 *
 * @return enum str_status
 *   What str_parse_plain_size() gives; STR_WRONG_FORM for 0.
 */
enum str_status str_parse_positive_size(const char *text, size_t length, size_t *value_out);

/**
 * Read a whole number in hexadecimal digits, in capitals or not: 17 for "0011", as in "\u0011".
 * Nothing behind the first character that is no digit is read.
 *
 * @param const char *text
 *   The text. It needs no closing zero byte. A "0x" in front is refused.
 * @param size_t length
 *   The number of characters to read.
 * @param size_t *value_out
 *   Receives the number, on success only.
 *
 * @return enum str_status
 *   What str_parse_size() gives.
 */
enum str_status str_parse_hexadecimal_size(const char *text, size_t length, size_t *value_out);

/**
 * Tell whether a character is one of the digits 0 to 9.
 *
 * isdigit() of the C library gives the same answer, but it takes an unsigned char: a letter with an
 * accent can be a wrong argument for it. This one is static inline because a program that reads
 * numbers asks it for every character.
 *
 * @param char character
 *   The character.
 *
 * @return bool
 *   True when it is; false also for the closing zero byte.
 */
static inline bool str_is_digit(char character) {
  return character >= '0' && character <= '9';
}

/**
 * Count the digits 0 to 9 that a text begins with.
 *
 * It is static inline for the same reason as str_is_digit().
 *
 * @param const char *text
 *   The text, or NULL.
 *
 * @return size_t
 *   How many digits stand before the first other character; 0 when the text begins with another
 *   one, and for NULL.
 */
static inline size_t str_digits_length(const char *text) {
  if (text == NULL) {
    return 0;
  }
  size_t length = 0;
  while (str_is_digit(text[length])) {
    length++;
  }
  return length;
}

#endif // STR_NUMBER_H
