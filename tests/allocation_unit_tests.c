/**
 * @file allocation_unit_tests.c
 * @brief The tests of missing memory: each allocation of each job fails once.
 */

#include <locale.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/strutils.h"
#include "allocation_unit_tests.h"
#include "test_memory.h"

/**
 * Room for the name of a check: its text and some numbers.
 */
#define NAME_SIZE 256

/**
 * How a job can end.
 */
enum job_result {
  JOB_DONE,
  JOB_REFUSED,
  JOB_WRONG
};

/**
 * One job that allocates.
 */
struct allocating_job {
  /**
   * What the job is, for the lines of its checks.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Does the job, and frees everything it made. JOB_REFUSED says that memory was missing
   * and that the library reported it as its header says.
   *
   * @var enum job_result (*run)(void).
   */
  enum job_result (*run)(void);

  /**
   * How often the job asks for memory.
   *
   * @var size_t call_count.
   */
  size_t call_count;

  /**
   * The language that the program has during the job. A machine that doesn't have it skips
   * the job.
   *
   * @var const char *language.
   */
  const char *language;
};

/**
 * Compare a text that a function gave with the right one, and free it.
 *
 * @param char *text
 *   The text, or NULL.
 * @param const char *expected
 *   The right text.
 *
 * @return enum job_result
 *   JOB_REFUSED for NULL, JOB_DONE for the right text, otherwise JOB_WRONG.
 */
static enum job_result check_text(char *text, const char *expected) {
  if (text == NULL) {
    return JOB_REFUSED;
  }
  int difference = strcmp(text, expected);
  allocator_free(text);
  return (difference == 0) ? JOB_DONE : JOB_WRONG;
}

/**
 * Copy a string.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result copy_string(void) {
  char *copy = st_copy_string("copy me");
  return check_text(copy, "copy me");
}

/**
 * Copy the first characters of a text.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result copy_characters(void) {
  char *copy = st_copy_characters("copy me", 4);
  return check_text(copy, "copy");
}

/**
 * Write an int as a text.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result write_int(void) {
  char *text = st_itos(-12);
  return check_text(text, "-12");
}

/**
 * Write a long double as a text.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result write_long_double(void) {
  char *text = st_ldtos(1.5L);
  return check_text(text, "1.5000000000000");
}

/**
 * Read a double.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result parse_double(void) {
  double value = -1.0;
  if (st_parse_double("1.5", &value) == 0) {
    return (value == 1.5) ? JOB_DONE : JOB_WRONG;
  }
  return (value == -1.0) ? JOB_REFUSED : JOB_WRONG;
}

/**
 * Read a long double.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result parse_long_double(void) {
  long double value = -1.0L;
  if (st_parse_long_double("1.5", &value) == 0) {
    return (value == 1.5L) ? JOB_DONE : JOB_WRONG;
  }
  return (value == -1.0L) ? JOB_REFUSED : JOB_WRONG;
}

/**
 * Write a double with the fewest digits.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result write_short_double(void) {
  char text[ST_DOUBLE_TEXT_SIZE] = "";
  if (st_write_short_double(0.1, text, sizeof(text)) != 0) {
    return JOB_REFUSED;
  }
  return (strcmp(text, "0.1") == 0) ? JOB_DONE : JOB_WRONG;
}

/**
 * Check that a job gives its result, and count its requests for memory.
 *
 * @param const struct allocating_job *job
 *   The job.
 * @param const struct allocator_counter *counter
 *   The counter in front of the memory.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_whole_job(const struct allocating_job *job, const struct allocator_counter *counter) {
  size_t earlier_call_count = allocator_counter_calls(counter);
  enum job_result result = job->run();
  size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "it asks for memory %zu times (%zu), and gives its result (%d)", job->call_count, call_count, (int)result);
  return unit_test_report(job->name, result == JOB_DONE && call_count == job->call_count, name);
}

/**
 * Check that a job reports a request that fails, alone and with all after it, and leaves
 * no block.
 *
 * @param const struct allocating_job *job
 *   The job.
 * @param struct allocator_counter *counter
 *   The counter in front of the memory. It has no block now.
 * @param size_t request
 *   The number of the request, from 1.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_failed_request(const struct allocating_job *job, struct allocator_counter *counter, size_t request) {
  allocator_counter_fail_once(counter, request);
  enum job_result result_of_one = job->run();
  allocator_counter_fail_from(counter, request);
  enum job_result result_of_all = job->run();
  allocator_counter_fail_none(counter);
  size_t block_count = allocator_counter_blocks(counter);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "it reports that request %zu fails (%d and %d, %zu blocks left)", request, (int)result_of_one, (int)result_of_all, block_count);
  return unit_test_report(job->name, result_of_one == JOB_REFUSED && result_of_all == JOB_REFUSED && block_count == 0, name);
}

/**
 * Do one job in its language: with enough memory, and with each of its requests failing.
 *
 * @param const struct allocating_job *job
 *   The job.
 * @param struct allocator_counter *counter
 *   The counter in front of the memory.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_job(const struct allocating_job *job, struct allocator_counter *counter) {
  if (setlocale(LC_ALL, job->language) == NULL) {
    printf("[Skipped] %s: this machine doesn't have the language %s.\n", job->name, job->language);
    return 0;
  }
  int failure_count = check_whole_job(job, counter);
  for (size_t request = 1; request <= job->call_count; request++) {
    failure_count += check_failed_request(job, counter, request);
  }
  (void)setlocale(LC_ALL, "C");
  return failure_count;
}

/** {@inheritdoc} */
int run_allocation_unit_tests(void) {
  // The reader and the buffer have these tests in their own files. Only where the decimal
  // sign is no point, a number is copied before it is read.
  static const struct allocating_job jobs[] = {
    {"st_copy_string()", copy_string, 1, "C"},
    {"st_copy_characters()", copy_characters, 1, "C"},
    {"st_itos()", write_int, 1, "C"},
    {"st_ldtos()", write_long_double, 1, "C"},
    {"st_parse_double()", parse_double, 0, "C"},
    {"st_parse_double() in Spanish", parse_double, 1, "es_ES.utf8"},
    {"st_parse_long_double() in Spanish", parse_long_double, 1, "es_ES.utf8"},
    {"st_write_short_double() in Spanish", write_short_double, 0, "es_ES.utf8"}
  };
  struct allocator_counter *counter = test_memory_counter();
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failure_count += check_job(&jobs[i], counter);
  }
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
