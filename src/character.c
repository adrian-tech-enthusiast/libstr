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
 * @file character.c
 * @brief Write a character as UTF-8, cut a text between two characters, count them, and find
 *   a control character and a byte-order mark. Programs call it; the other files of the
 *   library don't.
 *
 * A text is cut byte by byte: the highest bits of each one tell whether a character begins
 * there, or goes on.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <num.h>
#include "../include/str_character.h"
#include "../include/str_copy.h"
#include "../include/str_question.h"

/**
 * The characters from which UTF-8 needs two bytes, three and four: the first
 * column of the table in section 3 of RFC 3629.
 */
#define FIRST_TWO_BYTE_CHARACTER 0x80
#define FIRST_THREE_BYTE_CHARACTER 0x800
#define FIRST_FOUR_BYTE_CHARACTER 0x10000

/**
 * The numbers that are no characters: the halves of a surrogate pair, from the
 * first one to the last one, and everything above the last character. Section 3 of
 * RFC 3629 prohibits the halves, and its characters end at U+10FFFF.
 */
#define FIRST_SURROGATE 0xD800
#define LAST_SURROGATE 0xDFFF
#define LAST_CHARACTER 0x10FFFF

/**
 * The mark of UTF-8 on each byte that follows the first one: the second column of
 * the same table. Such a byte holds FOLLOWING_BITS bits of the character, and
 * FOLLOWING_MASK takes them. MARK_MASK takes its mark.
 */
#define FOLLOWING_MARK 0x80
#define FOLLOWING_BITS 6
#define FOLLOWING_MASK 0x3F
#define MARK_MASK 0xC0

/**
 * The marks of UTF-8 on the first byte, from the same column, by the number of bytes
 * that follow it. A character of one byte has none.
 */
static const uint32_t first_byte_marks[] = {0x00, 0xC0, 0xE0, 0xF0};

/**
 * The most bytes that follow the first one of a character.
 */
#define MOST_FOLLOWING_BYTES 3

/**
 * The control characters of one byte: the ones below the space, and DEL.
 */
#define SPACE 0x20
#define DELETE_CHARACTER 0x7F

/**
 * The control characters of two bytes, U+0080 to U+009F: their first byte, which is the
 * same for all of them, and the largest second one. The smallest is FOLLOWING_MARK.
 */
#define CONTROL_FIRST_BYTE 0xC2
#define LAST_CONTROL_SECOND_BYTE 0x9F

/**
 * The byte-order mark, U+FEFF, in UTF-8 (section 6 of RFC 3629), and the number of its bytes.
 */
#define BYTE_ORDER_MARK "\xEF\xBB\xBF"
#define BYTE_ORDER_MARK_LENGTH (sizeof(BYTE_ORDER_MARK) - 1)

/**
 * Tell whether a number is a character of Unicode that UTF-8 can write.
 *
 * @param uint32_t number
 *   The number.
 *
 * @return bool
 *   True when it is; false for half of a surrogate pair, and above the last character.
 */
static bool is_character(uint32_t number) {
  if (number >= FIRST_SURROGATE && number <= LAST_SURROGATE) {
    return false;
  }
  return number <= LAST_CHARACTER;
}

/**
 * Count the bytes that follow the first one of a character in UTF-8.
 *
 * @param uint32_t character
 *   The number of the character in Unicode.
 *
 * @return size_t
 *   The number of bytes, from 0 to 3.
 */
static size_t count_following_bytes(uint32_t character) {
  if (character < FIRST_TWO_BYTE_CHARACTER) {
    return 0;
  }
  if (character < FIRST_THREE_BYTE_CHARACTER) {
    return 1;
  }
  if (character < FIRST_FOUR_BYTE_CHARACTER) {
    return 2;
  }
  return 3;
}

/**
 * Tell whether a byte has the mark of the ones that follow the first byte of a character.
 *
 * @param char byte
 *   The byte.
 *
 * @return bool
 *   True when it has; false for a first byte, a character of one byte, and the closing zero byte.
 */
static bool is_following_byte(char byte) {
  return ((unsigned char)byte & MARK_MASK) == FOLLOWING_MARK;
}

/**
 * Read from the first byte of a character how many bytes have to follow it.
 *
 * @param char first_byte
 *   The first byte.
 *
 * @return size_t
 *   The number of bytes, from 0 to 3.
 */
static size_t read_following_count(char first_byte) {
  size_t count = 0;

  // The marks grow with the number of bytes.
  while (count < MOST_FOLLOWING_BYTES && (unsigned char)first_byte >= first_byte_marks[count + 1]) {
    count++;
  }
  return count;
}

/**
 * Find the length of a text that may have no closing zero byte.
 *
 * @param const char *text
 *   The text.
 * @param size_t most_bytes
 *   How many bytes to look at.
 *
 * @return size_t
 *   The number of bytes in front of the closing zero byte; most_bytes when it isn't among them.
 */
static size_t find_length(const char *text, size_t most_bytes) {
  const char *closing_nul = memchr(text, '\0', most_bytes);
  return (closing_nul != NULL) ? (size_t)(closing_nul - text) : most_bytes;
}

/** {@inheritdoc} */
size_t str_write_utf8(uint32_t character, char *bytes) {
  if (bytes == NULL || !is_character(character)) {
    return 0;
  }
  size_t following_count = count_following_bytes(character);

  // From the last byte to the second one: each takes the lowest bits that are left
  // (step 3 in section 3 of RFC 3629).
  uint32_t bits = character;
  for (size_t i = following_count; i > 0; --i) {
    bytes[i] = (char)(FOLLOWING_MARK | (bits & FOLLOWING_MASK));
    bits >>= FOLLOWING_BITS;
  }

  // The first byte holds the highest bits, after its mark.
  bytes[0] = (char)(first_byte_marks[following_count] | bits);
  return following_count + 1;
}

/** {@inheritdoc} */
const char* str_text_end(const char *text, size_t most_bytes) {
  if (text == NULL) {
    return NULL;
  }
  size_t text_length = strlen(text);
  if (text_length <= most_bytes) {
    return text;
  }
  const char *end = &text[text_length - most_bytes];

  // The search ends at the closing zero byte at the latest.
  while (is_following_byte(*end)) {
    end++;
  }
  return end;
}

/** {@inheritdoc} */
size_t str_text_start(const char *text, size_t most_bytes) {
  if (text == NULL) {
    return 0;
  }
  size_t end = find_length(text, most_bytes);

  // Back to the first byte of the last character: it stands right before this place.
  size_t place = end;
  while (place > 0 && is_following_byte(text[place - 1])) {
    place--;
  }
  if (place == 0) {
    // There is no first byte, so no character was cut at the end.
    return end;
  }
  size_t following_count = read_following_count(text[place - 1]);
  return (end - place < following_count) ? place - 1 : end;
}

/** {@inheritdoc} */
void str_copy_characters_into(const char *text, size_t length, char *copy_out, size_t size) {
  if (copy_out == NULL || size == 0) {
    return;
  }
  if (text == NULL) {
    copy_out[0] = '\0';
    return;
  }

  // A text with as many bytes as the array has no room for its closing zero byte.
  size_t most_bytes = num_smaller_size(length, size);
  size_t copied_length = find_length(text, most_bytes);
  if (copied_length == size) {
    copied_length = str_text_start(text, size - 1);
  }

  // The text can stand in the array itself.
  memmove(copy_out, text, copied_length);
  copy_out[copied_length] = '\0';
}

/** {@inheritdoc} */
void str_copy_text_into(const char *text, char *copy_out, size_t size) {
  str_copy_characters_into(text, SIZE_MAX, copy_out, size);
}

/** {@inheritdoc} */
int str_end_cut_text(char *text, size_t size, int length) {
  if (length >= 0 && (size_t)length < size) {
    return 0;
  }
  if (text == NULL || size == 0) {
    return 1;
  }

  // After an error of snprintf(), nothing says that there is a closing zero byte.
  size_t whole_length = (length < 0) ? 0 : str_text_start(text, size - 1);
  text[whole_length] = '\0';
  return 1;
}

/** {@inheritdoc} */
size_t str_count_characters(const char *text) {
  if (text == NULL) {
    return 0;
  }
  size_t count = 0;
  for (const char *place = text; *place != '\0'; place++) {
    count += is_following_byte(*place) ? 0 : 1;
  }
  return count;
}

/** {@inheritdoc} */
size_t str_control_length(const char *text) {
  if (str_is_empty(text)) {
    return 0;
  }
  unsigned char first = (unsigned char)text[0];
  if (first < SPACE || first == DELETE_CHARACTER) {
    return 1;
  }

  // The second byte is there: it is the closing zero byte at the latest.
  unsigned char second = (unsigned char)text[1];
  if (first == CONTROL_FIRST_BYTE && second >= FOLLOWING_MARK && second <= LAST_CONTROL_SECOND_BYTE) {
    return 2;
  }
  return 0;
}

/** {@inheritdoc} */
void str_replace_controls(char *text) {
  if (text == NULL) {
    return;
  }
  const char *rest = text;
  char *end = text;
  while (*rest != '\0') {
    size_t control_length = str_control_length(rest);
    *end = (control_length > 0) ? ' ' : *rest;
    end++;
    rest += (control_length > 0) ? control_length : 1;
  }
  *end = '\0';
}

/** {@inheritdoc} */
size_t str_byte_order_mark_length(const char *text, size_t most_bytes) {
  if (text == NULL || most_bytes < BYTE_ORDER_MARK_LENGTH) {
    return 0;
  }

  // The comparison ends at the closing zero byte of a shorter text.
  bool has_mark = (strncmp(text, BYTE_ORDER_MARK, BYTE_ORDER_MARK_LENGTH) == 0);
  return has_mark ? BYTE_ORDER_MARK_LENGTH : 0;
}
