/**
 * @file string_copy_unit_tests.h
 * @brief The tests of the copies of a text.
 */

#ifndef STRING_COPY_UNIT_TESTS_H
#define STRING_COPY_UNIT_TESTS_H

/**
 * Check that st_copy_string() and st_copy_characters() give a text of its own, and what
 * they refuse.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_string_copy_unit_tests(void);

#endif // STRING_COPY_UNIT_TESTS_H
