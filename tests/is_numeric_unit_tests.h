#ifndef IS_NUMERIC_UNIT_TESTS_H
#define IS_NUMERIC_UNIT_TESTS_H

/**
 * Runs the unit tests for the st_is_numeric() function.
 *
 * This function tests st_is_numeric() against its contract: the characters it
 * returns 1 for are the ten digits, the two sign characters, the decimal
 * point and the two exponent letters; every other character value returns
 * 0. It checks the contract's characters one by one, characters that are
 * not numeric tokens, and then every one of the 256 byte values against
 * the contract.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_is_numeric_unit_tests(void);

#endif // IS_NUMERIC_UNIT_TESTS_H
