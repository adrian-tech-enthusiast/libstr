/**
 * @file string_copy_unit_tests.h
 * @brief The tests of the copies of a text, and of the function that frees an array of them.
 */

#ifndef STRING_COPY_UNIT_TESTS_H
#define STRING_COPY_UNIT_TESTS_H

/**
 * Check that st_copy_string(), st_copy_characters() and st_copy_optional_string() give a text
 * of its own, what they refuse, and that st_free_texts() frees every text of an array.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_string_copy_unit_tests(void);

#endif // STRING_COPY_UNIT_TESTS_H
