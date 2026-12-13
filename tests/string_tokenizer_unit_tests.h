#ifndef STRING_TOKENIZER_UNIT_TESTS_H
#define STRING_TOKENIZER_UNIT_TESTS_H

/**
 * Runs all the unit tests for the StringTokenizer functions.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_string_tokenizer_tests();

/**
 * Run unit tests for the st_create_empty() function.
 *
 * This function tests that st_create_empty() creates a tokenizer over an
 * empty string of the requested size: the tokenizer must be created, its
 * length must equal the requested size, and the buffer must end with the
 * closing NUL at that position. For every case it frees the buffer the
 * function allocated and destroys the instance.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_create_empty_unit_tests();

/**
 * Run unit tests for the st_extract_numbers() function.
 *
 * This function tests the st_extract_numbers function with a set of tokenized
 * strings and the numbers expected from them. Each string starts at the first
 * character; the extraction must stop at the first character that is not
 * numeric, without including it. It compares the output of st_extract_numbers
 * with the expected string values (or NULL when the string holds no numbers)
 * and prints the results.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_extract_numbers_unit_tests();

/**
 * Run unit tests for the st_next_token() function.
 *
 * This function tests that st_next_token() scans to the end of the string
 * without reading past it: a single character and a string of spaces only,
 * scanned from position 0, and a word scanned from its last character. Each
 * scan must stop on the closing NUL at the end of the string, at position
 * length. Under AddressSanitizer, a read past the string fails the run. It
 * also checks the end of each string on a heap copy of it: after the scan,
 * and with the position set past the end, the current token must be the
 * closing NUL and a slice must return NULL.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_next_token_unit_tests();

/**
 * Run unit tests for the st_starts_with() function.
 *
 * This function walks the JSON snippets {"a":true} and [null,false] through
 * the tokenizer, as the JSON decoder walks them: st_sub_string() for the key,
 * st_next_token() between the tokens, and st_starts_with() for each value.
 * For every value it checks that the value matches, that the position stays
 * on the value's last character, and that the next st_next_token() lands on
 * the character that follows the value: the ',' , the '}' or the ']'.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_starts_with_unit_tests();

/**
 * Run unit tests for the st_append_double() function.
 *
 * This function tests that st_append_double() appends a value in the full
 * precision of a double: for every case it appends the value to an empty
 * tokenizer, then checks that the appended text is the value's exact decimal
 * text and that the text reads back as the same value through strtod().
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_append_double_unit_tests();

#endif // STRING_TOKENIZER_UNIT_TESTS_H
