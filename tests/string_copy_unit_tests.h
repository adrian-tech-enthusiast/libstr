#ifndef STRING_COPY_UNIT_TESTS_H
#define STRING_COPY_UNIT_TESTS_H

/**
 * Runs the unit tests for the st_copy_string() function.
 *
 * This function tests that st_copy_string() returns a new copy of the string
 * the caller frees: the copy holds the original's characters, the copy is a
 * separate buffer, the empty string copies, and a NULL string returns NULL.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_string_copy_unit_tests(void);

/**
 * Runs the allocation failure tests for the st_copy_string() function.
 *
 * This function checks st_copy_string() under the allocation wrapper: it
 * counts the allocations one successful call makes, then fails each of those
 * calls in turn and requires NULL back, so the failure path runs without a
 * crash. The check exists only in a build that defines LIBSTR_TEST_MALLOC_WRAPPER
 * and links the test app with -Wl,--wrap=malloc -Wl,--wrap=realloc (see
 * tests/malloc_wrapper.c).
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_string_copy_allocation_unit_tests(void);

#endif // STRING_COPY_UNIT_TESTS_H
