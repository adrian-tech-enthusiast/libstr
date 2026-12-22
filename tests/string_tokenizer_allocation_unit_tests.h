#ifndef STRING_TOKENIZER_ALLOCATION_UNIT_TESTS_H
#define STRING_TOKENIZER_ALLOCATION_UNIT_TESTS_H

/**
 * Runs the allocation failure tests for the tokenizer functions.
 *
 * This function checks st_sub_string(), st_slice_string(),
 * st_extract_numbers(), st_extract_double(), st_extract_boolean(),
 * st_expand_string() and st_append_string() under the allocation wrapper: it
 * counts the allocations each function makes with one successful call, then
 * fails each of those calls in turn and requires NULL or 1 back, so every
 * allocation failure path runs without a crash (#14, #15). The checks exist
 * only in a build that defines LIBSTR_TEST_MALLOC_WRAPPER and links the test
 * app with -Wl,--wrap=malloc -Wl,--wrap=realloc (see tests/malloc_wrapper.c).
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_string_tokenizer_allocation_unit_tests(void);

#endif // STRING_TOKENIZER_ALLOCATION_UNIT_TESTS_H
