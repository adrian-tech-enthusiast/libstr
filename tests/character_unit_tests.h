#ifndef CHARACTER_UNIT_TESTS_H
#define CHARACTER_UNIT_TESTS_H

/**
 * Runs the unit tests for st_write_utf8(), st_text_end() and
 * st_hexadecimal_value().
 *
 * They check the bytes on both sides of each limit of UTF-8, the numbers that
 * are no characters, the end of a text for each length, and the value of every
 * char as a hexadecimal digit.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_character_unit_tests(void);

#endif // CHARACTER_UNIT_TESTS_H
