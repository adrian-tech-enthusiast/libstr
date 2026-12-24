/**
 * @file strutils.h
 * @brief Reads and builds texts: a tokenizer, a buffer that grows, and numbers as
 *   texts.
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

#include <stdint.h>
#include <stdlib.h>

/**
 * Room for the text of any double that st_write_double() or st_write_short_double()
 * writes: the sign, 17 digits, the point, an exponent such as e-308, and the closing
 * NUL.
 */
#define ST_DOUBLE_TEXT_SIZE 25

/**
 * Struct definition for tokenizing a given string.
 */
struct string_tokenizer {

  /**
   * Pointer to the raw string.
   *
   * The tokenizer does not own the string: st_destroy() frees the instance
   * only. The caller owns it and frees it; see st_create() and
   * st_create_empty().
   *
   * @var char *string.
   */
  char *string;

  /**
   * The length of the raw string.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * The current position on the string.
   *
   * @var size_t position.
   */
  size_t position;

  /**
   * The incremental factor for the string.
   *
   * @var size_t incremental_factor.
   */
  size_t incremental_factor;
};

/**
 * Creates a tokenizer for the given string.
 *
 * The tokenizer does not own the string: the caller keeps it and frees it.
 *
 * @param char *string
 *   The string to be tokenized. To read it, any string will do, also a local
 *   array. To let it grow, it has to be a block of liballocator, such as
 *   st_copy_string() gives; see st_expand_string().
 *
 * @return struct string_tokenizer*
 *   Pointer to the tokenizer, or NULL on failure.
 */
struct string_tokenizer *st_create(char *string);

/**
 * Creates a tokenizer over an empty string of the given size.
 *
 * The function allocates the buffer that holds the string. st_destroy()
 * frees the tokenizer instance only, not the buffer: the caller owns the
 * buffer, and frees it with allocator_free(). Save the tokenizer->string pointer
 * before calling st_destroy(), which frees the instance.
 *
 * @param const size_t string_size
 *   The size of the string.
 *
 * @return struct string_tokenizer*
 *   Pointer to the tokenizer, or NULL on failure: when the size is 0 or
 *   SIZE_MAX, or the memory is missing.
 */
struct string_tokenizer *st_create_empty(const size_t string_size);

/**
 * Frees the memory of a tokenizer.
 *
 * It frees the instance only, not the string: the caller owns the string and
 * frees it; see st_create() and st_create_empty().
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance.
 */
void st_destroy(struct string_tokenizer *tokenizer);

/**
 * String tokenizer, Moves the cursor forward to the next valid character.
 *
 * At the end of the string the cursor stops on the closing NUL: the
 * position never goes past length, and st_current_token() then returns
 * '\0', the character callers test for the end of the input.
 *
 * The characters from 1 to 32 are skipped: the space, the tab, the line ends and
 * the other control characters. All others are valid, also those above 127, such
 * as the bytes of a letter with an accent in UTF-8.
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance; nothing happens when it is NULL.
 */
void st_next_token(struct string_tokenizer *tokenizer);

/**
 * String tokenizer, returns the current token element.
 *
 * When the position is past the end of the string, it returns '\0' instead
 * of reading past the buffer: the position is a public field, and a caller
 * can set it anywhere.
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance.
 *
 * @return char
 *   The current token character, or '\0' when the position is past the end
 *   of the string or the tokenizer is NULL.
 */
char st_current_token(struct string_tokenizer *tokenizer);

/**
 * String tokenizer, extracts a substring between the given delimiters.
 *
 * The current character must be start_delim. The substring begins after it and
 * ends before the next end_delim, and the position stays on that end_delim. With
 * '\0' as end_delim, it is the rest of the string.
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance.
 * @param const char start_delim
 *   The start character on the basis of which the split will be done.
 * @param const char end_delim
 *   The end character on the basis of which the split will be done.
 *
 * @return char*
 *   Pointer to the extracted substring, or NULL on failure, also when the
 *   tokenizer is NULL. When the current character isn't start_delim, end_delim
 *   never comes, or the position is at the end of the string or past it, the
 *   function returns NULL and the position doesn't move. The caller frees the
 *   substring with allocator_free().
 */
char *st_sub_string(struct string_tokenizer *tokenizer, const char start_delim, const char end_delim);

/**
 * String tokenizer, extracts a slice of the string.
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance.
 * @param const int length
 *   The length of the substring.
 *
 * @return char*
 *   Pointer to the extracted substring, or NULL on failure, also when the
 *   tokenizer is NULL. The caller frees it with allocator_free().
 */
char *st_slice_string(struct string_tokenizer *tokenizer, const int length);

/**
 * String tokenizer, extracts numbers from the string.
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance.
 *
 * @return char*
 *   Pointer to the extracted numbers substring, or NULL on failure, also when
 *   the tokenizer is NULL. When the current character isn't numeric, or the
 *   position is at the end of the string or past it, the function returns NULL
 *   and the position doesn't move. The caller frees the substring with
 *   allocator_free().
 */
char *st_extract_numbers(struct string_tokenizer *tokenizer);

/**
 * String tokenizer, extracts a double value from the string.
 *
 * Extract numbers from string and converts them into to a floating-point
 * number (type double). The run of numeric characters must be one number:
 * a run that is not one number, such as "1.2.3" or "-", or that overflows
 * a double, such as "1e999", returns NULL. A value that underflows toward
 * 0 stays accepted, as the conversion returns it.
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance.
 *
 * @return double*
 *   Pointer to the extracted double value, or NULL on failure, also when the
 *   tokenizer is NULL. The caller frees it with allocator_free().
 */
double *st_extract_double(struct string_tokenizer *tokenizer);

/**
 * String tokenizer, extracts a boolean value from the string.
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance.
 * @param const char *bool_value
 *   The string representation of the boolean value.
 * @param const int int_value
 *   The integer representation of the boolean value.
 *
 * @return int*
 *   Pointer to the extracted boolean value as an int, or NULL on failure, also
 *   when a pointer is NULL. The caller frees it with allocator_free().
 */
int *st_extract_boolean(struct string_tokenizer *tokenizer, const char *bool_value, const int int_value);

/**
 * String tokenizer, Checks if the tokenizer starts with a given substring.
 *
 * When it matches, the position stays on the matched value's last character,
 * like st_extract_numbers() and st_sub_string() leave it, so the next
 * st_next_token() moves to the character that follows the value. When it does
 * not match, the position does not change.
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance.
 * @param const char *needle
 *   The substring to search for.
 *
 * @return int
 *   Returns 1 if the tokenizer starts with a given substring, otherwise 0, also
 *   when a pointer is NULL.
 */
int st_starts_with(struct string_tokenizer *tokenizer, const char *needle);

/**
 * Checks if the tokenizer buffer has enough space for the requested string size.
 *
 * Without enough space, the string gets a larger block. So it has to be a block of
 * liballocator: one of st_create_empty(), or one that the caller gave to
 * st_create(). A local array must never grow. Afterwards tokenizer->string has
 * the address of the string, and an address that the caller kept is no longer
 * valid.
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance.
 * @param const size_t size
 *   The requested string size to check.
 *
 * @return int
 *   Returns 0 if the tokenizer has enough space for the requested size and a
 *   closing NUL, otherwise 1: when the tokenizer is NULL, its position is past
 *   the end of the string, the size is too large for a block, or the memory is
 *   missing. The tokenizer doesn't change then.
 */
int st_expand_string(struct string_tokenizer *tokenizer, const size_t size);

/**
 * String tokenizer, appends the given string to the tokenizer buffer.
 *
 * The string can move to a larger block; see st_expand_string().
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance.
 * @param const char *string
 *   The string to append.
 *
 * @return int
 *   Returns 0 when the string was appended, otherwise 1, also when a pointer is
 *   NULL.
 */
int st_append_string(struct string_tokenizer *tokenizer, const char *string);

/**
 * String tokenizer, appends the given string to the tokenizer buffer, wrapped in double quotes.
 *
 * This function wraps the given string in double-quotes.
 *
 * The string can move to a larger block; see st_expand_string().
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance.
 * @param const char *string
 *   The string to append.
 *
 * @return int
 *   Returns 0 when the string was appended, otherwise 1, also when a pointer is
 *   NULL.
 */
int st_append_quoted_string(struct string_tokenizer *tokenizer, const char *string);

/**
 * String tokenizer, appends the given double value to the tokenizer buffer.
 *
 * The value is appended as its decimal text, without quotes, so callers that
 * encode numbers, such as a JSON encoder, can write it as a number. It is the
 * text that st_write_double() gives.
 *
 * The string can move to a larger block; see st_expand_string().
 *
 * @param struct string_tokenizer *tokenizer
 *   Pointer to the tokenizer instance.
 * @param const double *value
 *   The double value to append.
 *
 * @return int
 *   Returns 0 when the value was appended, otherwise 1, also when a pointer is
 *   NULL.
 */
int st_append_double(struct string_tokenizer *tokenizer, const double *value);

/**
 * Determines if a character is a numeric token.
 *
 * @param const char token
 *   The character to validate.
 *
 * @return int
 *   Returns 1 if value is a number or a numeric string, 0 otherwise.
 */
static inline int st_is_numeric(const char token) {
  if (token == '-' || token == '+') {
    return 1;
  }
  if (token >= '0' && token <= '9') {
    return 1;
  }
  if (token == '.') {
    return 1;
  }
  if (token == 'e' || token == 'E') {
    return 1;
  }
  return 0;
}

/**
 * Converts an integer into a numeric string.
 *
 * @param int value
 *   The integer value to convert.
 *
 * @return char*
 *   A pointer to the resulting numeric string, or NULL on failure.
 *   The caller frees it with allocator_free().
 */
char *st_itos(int value);

/**
 * Converts a long double into a numeric string.
 *
 * The text has 13 decimals, and a point as its decimal sign in every language.
 *
 * @param long double value
 *   The long double value to convert.
 *
 * @return char*
 *   A pointer to the resulting numeric string, or NULL on failure.
 *   The caller frees it with allocator_free().
 */
char *st_ldtos(long double value);

/**
 * Converts a numeric string into a long double.
 *
 * The whole text must be one number, but for spaces before it. It can have each
 * form that strtold() reads (C11, section 7.22.1.3), so hexadecimal numbers, "inf"
 * and "nan" are read too. The decimal sign is a point, whatever language the
 * program has set.
 *
 * @param const char *numeric_string
 *   A pointer to the null-terminated numeric string to convert.
 *
 * @return long double
 *   The resulting long double, with errno 0. If the conversion fails, returns 0
 *   and sets errno: EINVAL when the pointer is NULL or the text isn't one number,
 *   ERANGE when the number is too large or too small for a long double, and
 *   ENOMEM when there is no memory. Only a language with another decimal sign
 *   needs memory.
 */
long double st_stold(const char *numeric_string);

/**
 * Writes a double as a text that gives the same double when it is read.
 *
 * The text has 17 significant digits, as many as any double needs to be read back
 * (DBL_DECIMAL_DIG in C11, section 5.2.4.2.2), and an exponent when it needs one,
 * such as "-0.10000000000000001" or "1e+22". Its decimal sign is a point, whatever
 * language the program has set. st_parse_double() reads it back bit for bit.
 * Infinity and "not a number" become "inf" and "nan", which st_parse_double()
 * refuses. "nan" never has a sign.
 *
 * @param double value
 *   The number.
 * @param char *text
 *   Receives the text with its closing NUL, on success only.
 * @param size_t size
 *   The number of bytes at text. ST_DOUBLE_TEXT_SIZE is enough for every double.
 *
 * @return int
 *   0 on success. 1 when text is NULL, or size is too small.
 */
int st_write_double(double value, char *text, size_t size);

/**
 * Writes a double short, for a person to read: "0.1", and not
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
 *   Receives the text with its closing NUL, on success only.
 * @param size_t size
 *   The number of bytes at text. ST_DOUBLE_TEXT_SIZE is enough for every double.
 *
 * @return int
 *   0 on success. 1 when text is NULL, or size is too small.
 */
int st_write_short_double(double value, char *text, size_t size);

/**
 * Reads a whole number from the first characters of a text, or refuses it.
 *
 * All of these characters must be digits. Leading zeros are accepted. A space, a
 * sign and any other character are refused.
 *
 * @param const char *text
 *   The text. It doesn't need a closing NUL.
 * @param size_t length
 *   The number of characters to read.
 * @param size_t *value_out
 *   Receives the number, on success only.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, the length is 0, a character is no
 *   digit, or the number doesn't fit a size_t.
 */
int st_parse_size(const char *text, size_t length, size_t *value_out);

/**
 * Reads a decimal number from a whole text, or refuses the text.
 *
 * The text must be one number and nothing else, in the first of the forms that
 * strtod() reads (C11, section 7.22.1.3): a sign or none, digits with one point or
 * none, and an exponent or none, such as "-12.5e3". "1." and ".5" are numbers too.
 * A space, text around the number, hexadecimal digits, "inf" and "nan" are
 * refused. The decimal sign is a point, whatever language the program has set. A
 * number that is too small for a double gives what strtod() gives: the nearest
 * one, or 0.
 *
 * @param const char *text
 *   The text, with its closing NUL.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, the text isn't one number, the
 *   number is too large for a double, or there is no memory. Only a language
 *   with another decimal sign needs memory.
 */
int st_parse_double(const char *text, double *value_out);

/**
 * Copies a string to a new block.
 *
 * The copy holds the string's characters and its closing NUL. The function is
 * plain C11, so callers need no POSIX string function.
 *
 * @param const char *string
 *   The string to copy.
 *
 * @return char*
 *   A pointer to the new copy, or NULL when string is NULL or the allocation
 *   fails. The caller frees it with allocator_free().
 */
char *st_copy_string(const char *string);

/**
 * Copies the first characters of a text to a new block, and adds a closing NUL.
 *
 * A NUL among these characters is copied like any other character.
 *
 * @param const char *text
 *   The text. It doesn't need a closing NUL.
 * @param size_t length
 *   The number of characters to copy. The text must have as many.
 *
 * @return char*
 *   The copy, which the caller frees with allocator_free(). NULL when text is NULL,
 *   the length is too large for a block, or the memory is missing.
 */
char *st_copy_characters(const char *text, size_t length);

/**
 * Writes a character as UTF-8, as section 3 of RFC 3629 describes it.
 *
 * It writes no closing NUL, so a caller can put characters one after the other.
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
 * Gives the end of a text, with no more bytes than asked for: of a long path in a
 * message, for example, the part with the name of the file.
 *
 * It never starts in the middle of a character of UTF-8, but at the next one. For
 * that it looks at the mark of the bytes that follow the first one (section 3 of
 * RFC 3629), and at nothing else: it doesn't check that the text is UTF-8.
 *
 * @param const char *text
 *   The text.
 * @param size_t length
 *   The most bytes that the end may have, without the closing NUL.
 *
 * @return const char*
 *   A place in the text itself: its start when the whole text fits. NULL when text
 *   is NULL.
 */
const char *st_text_end(const char *text, size_t length);

/**
 * Reads the value of a hexadecimal digit.
 *
 * @param char digit
 *   The digit, in capitals or not.
 *
 * @return int
 *   The value from 0 to 15, or -1 when the character is no such digit.
 */
int st_hexadecimal_value(char digit);

#endif // STRUTILS_H
