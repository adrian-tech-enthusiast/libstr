#include <stddef.h>
#include "malloc_wrapper.h"

/**
 * The wrapper serves the build that links the test app with -Wl,--wrap=malloc
 * and defines LIBSTR_TEST_MALLOC_WRAPPER (the canonical test build,
 * .github/build.sh); every other build compiles it away.
 */
#ifdef LIBSTR_TEST_MALLOC_WRAPPER

/**
 * The C library's malloc(): the linker gives it this name when it redirects
 * every call of the app to __wrap_malloc().
 *
 * @param size_t size
 *   The number of bytes to allocate.
 *
 * @return void*
 *   The new block; otherwise NULL.
 */
void *__real_malloc(size_t size);

/**
 * Serve one malloc call of the test app.
 *
 * The linker redirects every malloc call in the app here
 * (-Wl,--wrap=malloc). It counts the call and either fails it, when the test
 * asked for this call number to fail, or serves it from the real allocator.
 *
 * @param size_t size
 *   The number of bytes to allocate.
 *
 * @return void*
 *   The allocated block, or NULL for the call number the test asked to fail.
 */
void *__wrap_malloc(size_t size);

/**
 * The C library's realloc(): the linker gives it this name when it redirects
 * every call of the app to __wrap_realloc().
 *
 * @param void *pointer
 *   The block to grow, or NULL as malloc() does.
 * @param size_t size
 *   The number of bytes to allocate.
 *
 * @return void*
 *   The grown block; otherwise NULL, with the old block untouched.
 */
void *__real_realloc(void *pointer, size_t size);

/**
 * Serve one realloc call of the test app.
 *
 * The linker redirects every realloc call in the app here
 * (-Wl,--wrap=realloc). It counts the call and either fails it, when the test
 * asked for this call number to fail, or serves it from the real allocator.
 * On a failed call the real allocator leaves the block untouched, so the
 * caller keeps its old block, as realloc() itself promises.
 *
 * @param void *pointer
 *   The block to grow, or NULL as malloc() does.
 * @param size_t size
 *   The number of bytes to allocate.
 *
 * @return void*
 *   The grown block, or NULL for the call number the test asked to fail.
 */
void *__wrap_realloc(void *pointer, size_t size);

/**
 * The number of calls since the last reset, and the number of the call to
 * fail (0 fails none), for malloc and for realloc. The tests are
 * single-threaded, so plain globals need no lock.
 */
static int call_count = 0;
static int fail_call_number = 0;
static int realloc_call_count = 0;
static int fail_realloc_call_number = 0;

/** {@inheritdoc} */
void malloc_wrapper_reset(void) {
  call_count = 0;
  fail_call_number = 0;
  realloc_call_count = 0;
  fail_realloc_call_number = 0;
}

/** {@inheritdoc} */
void malloc_wrapper_fail_call_number(int call_number) {
  fail_call_number = call_number;
}

/** {@inheritdoc} */
int malloc_wrapper_call_count(void) {
  return call_count;
}

/** {@inheritdoc} */
void malloc_wrapper_fail_realloc_call_number(int call_number) {
  fail_realloc_call_number = call_number;
}

/** {@inheritdoc} */
int malloc_wrapper_realloc_call_count(void) {
  return realloc_call_count;
}

/** {@inheritdoc} */
void *__wrap_malloc(size_t size) {
  // Count the call.
  call_count = call_count + 1;
  // Fail the call the test asked for, and only that one.
  if (fail_call_number != 0 && call_count == fail_call_number) {
    return NULL;
  }
  // Serve every other call from the real allocator.
  return __real_malloc(size);
}

/** {@inheritdoc} */
void *__wrap_realloc(void *pointer, size_t size) {
  // Count the call.
  realloc_call_count = realloc_call_count + 1;
  // Fail the call the test asked for, and only that one.
  if (fail_realloc_call_number != 0 && realloc_call_count == fail_realloc_call_number) {
    return NULL;
  }
  // Serve every other call from the real allocator.
  return __real_realloc(pointer, size);
}

#endif // LIBSTR_TEST_MALLOC_WRAPPER
