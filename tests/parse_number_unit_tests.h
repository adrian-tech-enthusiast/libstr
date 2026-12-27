/**
 * @file parse_number_unit_tests.h
 * @brief The tests of st_parse_size() and st_parse_double().
 */

#ifndef PARSE_NUMBER_UNIT_TESTS_H
#define PARSE_NUMBER_UNIT_TESTS_H

/**
 * Run the unit tests for st_parse_size() and st_parse_double().
 *
 * The tests check the limits of both functions, a wrong character at each place,
 * and that a refused text leaves the caller's value alone. Random texts compare
 * st_parse_double() with a second check of the form of a number.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_parse_number_unit_tests(void);

#endif // PARSE_NUMBER_UNIT_TESTS_H
