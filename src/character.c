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
 * The marks of UTF-8 on the first of two, three and four bytes, and on each byte
 * that follows: the second column of the same table. A byte that follows holds
 * FOLLOWING_BITS bits of the character, and FOLLOWING_MASK takes them. MARK_MASK
 * takes its mark.
 */
#define TWO_BYTE_MARK 0xC0
#define THREE_BYTE_MARK 0xE0
#define FOUR_BYTE_MARK 0xF0
#define FOLLOWING_MARK 0x80
#define FOLLOWING_BITS 6
#define FOLLOWING_MASK 0x3F
#define MARK_MASK 0xC0

/** {@inheritdoc} */
size_t st_write_utf8(uint32_t character, char *bytes) {
  const int is_surrogate = (character >= FIRST_SURROGATE && character <= LAST_SURROGATE);
  if (bytes == NULL || is_surrogate == 1 || character > LAST_CHARACTER) {
    return 0;
  }
  uint32_t mark = 0;
  size_t following_count = 0;
  if (character >= FIRST_FOUR_BYTE_CHARACTER) {
    mark = FOUR_BYTE_MARK;
    following_count = 3;
  } else if (character >= FIRST_THREE_BYTE_CHARACTER) {
    mark = THREE_BYTE_MARK;
    following_count = 2;
  } else if (character >= FIRST_TWO_BYTE_CHARACTER) {
    mark = TWO_BYTE_MARK;
    following_count = 1;
  } else {
    // The character is its own byte, without a mark.
  }
  // From the last byte to the second one: each takes the lowest bits that are left
  // (step 3 in section 3 of RFC 3629).
  uint32_t bits = character;
  for (size_t i = following_count; i > 0; --i) {
    bytes[i] = (char)(FOLLOWING_MARK | (bits & FOLLOWING_MASK));
    bits >>= FOLLOWING_BITS;
  }
  // The first byte holds the highest bits, after its mark.
  bytes[0] = (char)(mark | bits);
  return following_count + 1;
}

/** {@inheritdoc} */
const char *st_text_end(const char *text, size_t length) {
  if (text == NULL) {
    return NULL;
  }
  const size_t text_length = strlen(text);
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
