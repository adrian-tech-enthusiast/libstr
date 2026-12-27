/**
 * @file character.c
 * @brief Write a character as UTF-8, cut a text between two characters, and read a
 *   hexadecimal digit.
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "../include/strutils.h"

/**
 * What st_hexadecimal_value() assumes about the letters. C promises it only for
 * the digits.
 */
_Static_assert('f' - 'a' == 5 && 'F' - 'A' == 5, "libstr needs the letters a to f to follow each other: it counts from the first one");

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
 * Tell whether a number is a character of Unicode that UTF-8 can write.
 *
 * @param uint32_t number
 *   The number.
 *
 * @return int
 *   1 when it is. 0 for half of a surrogate pair, and above the last character.
 */
static int is_character(uint32_t number) {
  if (number >= FIRST_SURROGATE && number <= LAST_SURROGATE) {
    return 0;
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

/** {@inheritdoc} */
size_t st_write_utf8(uint32_t character, char *bytes) {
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
const char *st_text_end(const char *text, size_t length) {
  if (text == NULL) {
    return NULL;
  }
  size_t text_length = strlen(text);
  if (text_length <= length) {
    return text;
  }
  const char *end = &text[text_length - length];
  // The two highest bits of a byte that follows are its mark. The closing NUL has
  // another one, so the search ends there at the latest.
  while (((unsigned char)*end & MARK_MASK) == FOLLOWING_MARK) {
    end++;
  }
  return end;
}

/** {@inheritdoc} */
int st_hexadecimal_value(char digit) {
  if (digit >= '0' && digit <= '9') {
    return digit - '0';
  }
  if (digit >= 'a' && digit <= 'f') {
    return digit - 'a' + 10;
  }
  if (digit >= 'A' && digit <= 'F') {
    return digit - 'A' + 10;
  }
  return -1;
}
