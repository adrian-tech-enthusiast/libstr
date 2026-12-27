/**
 * @file character_unit_tests.h
 * @brief The tests of UTF-8, the end of a text, and hexadecimal digits.
 */

#ifndef CHARACTER_UNIT_TESTS_H
#define CHARACTER_UNIT_TESTS_H

/**
 * Run the unit tests for st_write_utf8(), st_text_end(), st_text_start(),
 * st_control_length() and st_hexadecimal_value().
 *
 * They check the bytes on both sides of each limit of UTF-8, the numbers that
 * are no characters, the end and the start of a text for each length, every character
 * with one byte or two as a control character, and the value of every char as a
 * hexadecimal digit.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_character_unit_tests(void);

#endif // CHARACTER_UNIT_TESTS_H
