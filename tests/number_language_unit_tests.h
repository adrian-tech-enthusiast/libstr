/**
 * @file number_language_unit_tests.h
 * @brief The tests of numbers in a text, in several languages.
 */

#ifndef NUMBER_LANGUAGE_UNIT_TESTS_H
#define NUMBER_LANGUAGE_UNIT_TESTS_H

/**
 * Run the unit tests for numbers in a text in several languages.
 *
 * The program is set to one language after the other, some of them with a comma
 * as the decimal sign. In each one the functions must read the same number from
 * the same text, refuse the same texts, and write the same text for the same
 * number. A language that the machine doesn't have is skipped, and the test says
 * so. At the end the program has the language "C" again.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_number_language_unit_tests(void);

#endif // NUMBER_LANGUAGE_UNIT_TESTS_H
