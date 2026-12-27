/**
 * @file numeric_string_unit_tests.h
 * @brief The tests of whole numbers and long doubles as texts, and back.
 */

#ifndef NUMERIC_STRING_UNIT_TESTS_H
#define NUMERIC_STRING_UNIT_TESTS_H

/**
 * Run all the unit tests for numeric string functions.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_numeric_string_tests(void);

/**
 * Run unit tests for the st_itos() function.
 *
 * This function tests the st_itos function with a set of predefined integers and their
 * corresponding string representations. It compares the output of st_itos with the expected
 * string values and prints the results.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_itos_unit_tests(void);

/**
 * Run unit tests for the st_ldtos() function.
 *
 * This function tests the st_ldtos function with a set of predefined long doubles and their
 * corresponding string representations. It compares the output of st_ldtos with the expected
 * string values and prints the results.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_ldtos_unit_tests(void);

/**
 * Run the unit tests of st_parse_long_double() with the numbers that st_ldtos() writes.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_parse_long_double_unit_tests(void);

#endif // NUMERIC_STRING_UNIT_TESTS_H
