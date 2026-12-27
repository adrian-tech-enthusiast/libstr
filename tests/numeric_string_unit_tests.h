/**
 * @file numeric_string_unit_tests.h
 * @brief The tests of whole numbers and long doubles as texts, and back.
 */

#ifndef NUMERIC_STRING_UNIT_TESTS_H
#define NUMERIC_STRING_UNIT_TESTS_H

/**
 * Check the texts of st_itos() and st_ldtos(), up to the largest numbers, and that
 * st_parse_long_double() reads them back.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_numeric_string_unit_tests(void);

#endif // NUMERIC_STRING_UNIT_TESTS_H
