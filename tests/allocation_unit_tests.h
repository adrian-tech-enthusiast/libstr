/**
 * @file allocation_unit_tests.h
 * @brief The tests of missing memory: each allocation of each job fails, alone and with all
 *   after it.
 */

#ifndef ALLOCATION_UNIT_TESTS_H
#define ALLOCATION_UNIT_TESTS_H

/**
 * Run each function that allocates for a copy or a number, and lets each of its
 * allocations fail.
 *
 * A function must report every failure, and leave no block. It must also ask for memory
 * exactly as often as expected.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_allocation_unit_tests(void);

#endif // ALLOCATION_UNIT_TESTS_H
