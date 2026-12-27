/**
 * @file number_read_unit_tests.h
 * @brief The tests of st_parse_size(), st_parse_double() and st_hexadecimal_value().
 */

#ifndef NUMBER_READ_UNIT_TESTS_H
#define NUMBER_READ_UNIT_TESTS_H

/**
 * Run the unit tests for st_parse_size(), st_parse_double() and st_hexadecimal_value().
 *
 * The tests check the limits of the first two functions, a wrong character at each place,
 * and that a refused text leaves the caller's value alone. Random texts compare
 * st_parse_double() with a second check of the form of a number. Every char has its value
 * as a hexadecimal digit.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_number_read_unit_tests(void);

#endif // NUMBER_READ_UNIT_TESTS_H
