#ifndef STRING_TOKENIZER_LIMITS_UNIT_TESTS_H
#define STRING_TOKENIZER_LIMITS_UNIT_TESTS_H

/**
 * Runs the checks of the tokenizer's limits: the end of its buffer, sizes near
 * SIZE_MAX, characters above 127, and NULL.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int run_string_tokenizer_limits_unit_tests(void);

#endif // STRING_TOKENIZER_LIMITS_UNIT_TESTS_H
