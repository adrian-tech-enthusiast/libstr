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

#endif // STRING_TOKENIZER_UNIT_TESTS_H
