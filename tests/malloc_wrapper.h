#ifndef MALLOC_WRAPPER_H
#define MALLOC_WRAPPER_H

/**
 * Reset the call counters and stop failing calls.
 *
 * The wrapper (tests/malloc_wrapper.c) counts every malloc and every realloc
 * call of the test app since the last reset and fails one of them on request,
 * so a test can run each allocation failure path of a function in turn.
 * These functions exist only in a build that defines LIBSTR_TEST_MALLOC_WRAPPER
 * and links the test app with -Wl,--wrap=malloc -Wl,--wrap=realloc; every
 * other build compiles the wrapper away.
 */
void malloc_wrapper_reset(void);

/**
 * Fail the call_number-th malloc call since the last reset.
 *
 * @param int call_number
 *   The 1-based number of the call to fail; 0 fails no call.
 */
void malloc_wrapper_fail_call_number(int call_number);

/**
 * The number of malloc calls seen since the last reset.
 *
 * @return int
 *   The number of calls the wrapper has seen.
 */
int malloc_wrapper_call_count(void);

/**
 * Fail the call_number-th realloc call since the last reset.
 *
 * The realloc counter is separate from the malloc counter: realloc calls
 * neither count nor fail each other.
 *
 * @param int call_number
 *   The 1-based number of the realloc call to fail; 0 fails no call.
 */
void malloc_wrapper_fail_realloc_call_number(int call_number);

/**
 * The number of realloc calls seen since the last reset.
 *
 * @return int
 *   The number of realloc calls the wrapper has seen.
 */
int malloc_wrapper_realloc_call_count(void);

#endif // MALLOC_WRAPPER_H
