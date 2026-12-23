#ifndef STRING_TOKENIZER_UNIT_TESTS_H
#define STRING_TOKENIZER_UNIT_TESTS_H

/**
 * Runs all the unit tests for the tokenizer functions.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_string_tokenizer_tests(void);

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
int run_st_create_empty_unit_tests(void);

/**
 * Run unit tests for the st_extract_numbers() function.
 *
 * This function tests the st_extract_numbers function with a set of tokenized
 * strings, their start positions, the numbers expected from them and the
 * positions expected after them. The extraction must stop at the first
 * character that is not numeric, without including it, and leave the position
 * on the run's last character; a call that finds no number must return NULL
 * and leave the position unchanged, also when the position is past the end of
 * the string. It compares the output of st_extract_numbers with the expected
 * string values (or NULL when the string holds no numbers) and prints the
 * results.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_extract_numbers_unit_tests(void);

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
int run_st_next_token_unit_tests(void);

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
int run_st_starts_with_unit_tests(void);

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
int run_st_append_double_unit_tests(void);

/**
 * Run unit tests for the st_create() function.
 *
 * This function tests st_create() with the two inputs it must reject, the
 * NULL string and the empty string, which must return NULL, and with a
 * normal string, whose instance must hold the string as given, with the
 * length of the string, the position and the incremental factor at their
 * start values.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_create_unit_tests(void);

/**
 * Run unit tests for the st_destroy() function.
 *
 * This function tests that st_destroy() frees an instance of each create
 * function and touches nothing else: the caller's string of an st_create()
 * instance must stay intact, and both instances must free cleanly. The leak
 * checks run under Valgrind and LeakSanitizer: a destroy that misses the
 * instance, or frees it twice, fails those runs.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_destroy_unit_tests(void);

/**
 * Run unit tests for the st_current_token() function.
 *
 * This function tests st_current_token() at every position of small strings,
 * including the closing NUL at the string's end, and after st_next_token(),
 * which the function reads through: the token is the character the scan
 * stops on, the whitespace between the characters skipped.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_current_token_unit_tests(void);

/**
 * Run unit tests for the st_sub_string() function.
 *
 * This function tests st_sub_string() with well-formed and malformed
 * strings: a key between matching delimiters, the two different delimiters,
 * an empty substring, the start delimiter as the last character, a string
 * with no end delimiter, which runs to the closing NUL, and a string that
 * does not start with the start delimiter, which must return NULL and leave
 * the position unchanged. The same holds at the end of the string and past it,
 * with the closing NUL as the start delimiter too.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_sub_string_unit_tests(void);

/**
 * Run unit tests for the st_slice_string() function.
 *
 * This function tests st_slice_string() with the boundary lengths: zero,
 * the characters that remain, one past them and a negative length, at the
 * start of the string and at its end. A failed slice must return NULL and
 * leave the position unchanged.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_slice_string_unit_tests(void);

/**
 * Run unit tests for the st_extract_double() function.
 *
 * This function tests st_extract_double() with well-formed numbers and with
 * numeric runs that are not one number or that overflow a double: the
 * extracted value must be the run's value, and a run that is not one
 * number, that overflows a double, or that the string does not hold at all
 * must return NULL.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_extract_double_unit_tests(void);

/**
 * Run unit tests for the st_extract_boolean() function.
 *
 * This function tests st_extract_boolean() with a matching value, a value
 * that does not match, a needle longer than the string, the empty needle,
 * which matches without moving the position, and a case mismatch. On a
 * match it must return the int value and leave the position on the needle's
 * last character; on a mismatch it must return NULL and leave the position
 * unchanged.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_extract_boolean_unit_tests(void);

/**
 * Run unit tests for the st_expand_string() function.
 *
 * This function tests st_expand_string() step by step on one tokenizer: a
 * size below the buffer needs no growth, the sizes at and past the buffer's
 * end grow it by the larger of the requested size and the incremental
 * factor, the growth keeps the buffer's content, and a position past the
 * start counts towards the room the size needs.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_expand_string_unit_tests(void);

/**
 * Run unit tests for the st_append_string() function.
 *
 * This function tests st_append_string() on tokenizers from st_create_empty():
 * a single append, the empty string, an append that grows the buffer, and a
 * sequence of appends that grows the buffer twice. Every append must report
 * success, hold the appended text at the position, and close the buffer
 * with the NUL.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_append_string_unit_tests(void);

/**
 * Run unit tests for the st_append_quoted_string() function.
 *
 * This function tests st_append_quoted_string(): the appended text is the
 * string wrapped in double quotes, the empty string becomes two quotes, and
 * a quoted string that needs a growth appends in full.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_st_append_quoted_string_unit_tests(void);

/**
 * Runs the random input checks for the tokenizer functions.
 *
 * This function walks 256 random strings of printable ASCII characters,
 * from the empty string to 40 characters, through every tokenizer function:
 * the current token, the token scan, the substring extraction, the slice,
 * the number and double extractions, the boolean and substring matches with
 * random needles, and the append. Every check compares the result with an
 * expected value worked out from the random string itself, so the run fails
 * on any wrong result; under the sanitizers it also fails on any read past
 * a buffer. The random values come from a linear congruential generator
 * with a fixed seed, so the same run always walks the same strings. The run
 * prints one line per failed case and one summary at the end.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all random cases pass, otherwise returns
 *   EXIT_FAILURE.
 */
int run_tokenizer_random_input_unit_tests(void);

#endif // STRING_TOKENIZER_UNIT_TESTS_H
