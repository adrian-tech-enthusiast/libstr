/**
 * @file number_write_unit_tests.h
 * @brief The tests of st_itos() and st_ldtos(). number_language_unit_tests.h has those of
 *   st_write_double() and st_write_short_double().
 */

#ifndef NUMBER_WRITE_UNIT_TESTS_H
#define NUMBER_WRITE_UNIT_TESTS_H

/**
 * Check the texts of st_itos() and st_ldtos(), up to the largest numbers.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_number_write_unit_tests(void);

#endif // NUMBER_WRITE_UNIT_TESTS_H
