/**
 * @file allocation_unit_tests.c
 * @brief The tests of missing memory: each allocation of each job fails, alone and with all
 *   after it.
 */

#include <locale.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <test.h>
#include "../include/strutils.h"
#include "allocation_unit_tests.h"
#include "planned_print.h"

/**
 * Room for the name of a check: its text and some numbers.
 */
#define NAME_SIZE 256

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
   * Does the job, and frees everything it made. ALLOCATOR_JOB_FAILED says that the library
   * reported the failure as its header says. It takes no context.
   *
   * @var allocator_job_function run.
   */
  allocator_job_function run;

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
 * @return enum allocator_job_result
 *   ALLOCATOR_JOB_FAILED for NULL, ALLOCATOR_JOB_DONE for the right text, otherwise ALLOCATOR_JOB_WRONG.
 */
static enum allocator_job_result check_text(char *text, const char *expected) {
  if (text == NULL) {
    return ALLOCATOR_JOB_FAILED;
  }
  int difference = strcmp(text, expected);
  allocator_free(text);
  return (difference == 0) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
}

/**
 * Copy a string.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result copy_string(void *context) {
  (void)context;
  char *copy = st_copy_string("copy me");
  return check_text(copy, "copy me");
}

/**
 * Copy the first characters of a text.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result copy_characters(void *context) {
  (void)context;
  char *copy = st_copy_characters("copy me", 4);
  return check_text(copy, "copy");
}

/**
 * Write an int as a text.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result write_int(void *context) {
  (void)context;
  char *text = st_itos(-12);
  return check_text(text, "-12");
}

/**
 * Write a long double as a text.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result write_long_double(void *context) {
  (void)context;
  char *text = st_ldtos(1.5L);
  return check_text(text, "1.5000000000000");
}

/**
 * Read a double.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result parse_double(void *context) {
  (void)context;
  double value = -1.0;
  enum st_number_status status = st_parse_double("1.5", &value);
  if (status == ST_NUMBER_READ) {
    return (value == 1.5) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
  }
  return (status == ST_NUMBER_NO_MEMORY && value == -1.0) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
}

/**
 * Take a double from a longer text.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result take_double(void *context) {
  (void)context;
  struct st_reader reader;
  (void)st_reader_start(&reader, "1.5,");
  double value = -1.0;
  enum st_number_status status = st_reader_take_double(&reader, &value);
  char next = st_reader_character(&reader);
  if (status == ST_NUMBER_READ) {
    return (value == 1.5 && next == ',') ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
  }
  int is_untouched = value == -1.0 && next == '1';
  return (status == ST_NUMBER_NO_MEMORY && is_untouched != 0) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
}

/**
 * Read a long double.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result parse_long_double(void *context) {
  (void)context;
  long double value = -1.0L;
  enum st_number_status status = st_parse_long_double("1.5", &value);
  if (status == ST_NUMBER_READ) {
    return (value == 1.5L) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
  }
  return (status == ST_NUMBER_NO_MEMORY && value == -1.0L) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
}

/**
 * Write a double with the fewest digits.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result write_short_double(void *context) {
  (void)context;
  char text[ST_DOUBLE_TEXT_SIZE] = "";
  if (st_write_short_double(0.1, text, sizeof(text)) != 0) {
    return ALLOCATOR_JOB_FAILED;
  }
  return (strcmp(text, "0.1") == 0) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
}

/**
 * Check that a job gives its result, and count its requests for memory.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_whole_job(const struct allocating_job *job) {
  const struct allocator_counter *counter = allocator_counter_of_program();
  size_t earlier_call_count = allocator_counter_calls(counter);
  enum allocator_job_result result = job->run(NULL);
  size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "it asks for memory %zu times (%zu), and gives its result (%d)", job->call_count, call_count, (int)result);
  return unit_test_report(job->name, result == ALLOCATOR_JOB_DONE && call_count == job->call_count, name);
}

/**
 * Check that a job reports each request that fails alone.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_each_failure(const struct allocating_job *job) {
  struct allocator_counter *counter = allocator_counter_of_program();
  struct allocator_counter_report report = allocator_counter_fail_each(counter, job->run, NULL, job->call_count + 1);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "it reports each request that fails alone (%zu wrong, the first is %zu)", report.wrong_count, report.first_wrong);
  return unit_test_report(job->name, report.wrong_count == 0 && report.failed_count == job->call_count, name);
}

/**
 * Check that a job reports a request that fails with all after it, and leaves no block.
 *
 * @param const struct allocating_job *job
 *   The job.
 * @param size_t request
 *   The number of the request, from 1.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_no_memory_from(const struct allocating_job *job, size_t request) {
  struct allocator_counter *counter = allocator_counter_of_program();
  allocator_counter_fail_from(counter, request);
  enum allocator_job_result result = job->run(NULL);
  allocator_counter_fail_none(counter);
  size_t block_count = allocator_counter_blocks(counter);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "it reports that request %zu fails with all after it (%d, %zu blocks left)", request, (int)result, block_count);
  return unit_test_report(job->name, result == ALLOCATOR_JOB_FAILED && block_count == 0, name);
}

/**
 * Do one job in its language, with enough memory and with too little in every way.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_job(const struct allocating_job *job) {
  if (setlocale(LC_ALL, job->language) == NULL) {
    printf("[Skipped] %s: this machine doesn't have the language %s.\n", job->name, job->language);
    return 0;
  }
  int failure_count = check_whole_job(job);
  // The rounds take a job without a request for one whose memory comes from elsewhere.
  if (job->call_count > 0) {
    failure_count += check_each_failure(job);
  }
  for (size_t request = 1; request <= job->call_count; request++) {
    failure_count += check_no_memory_from(job, request);
  }
  (void)setlocale(LC_ALL, "C");
  return failure_count;
}

/**
 * Check that st_ldtos() gives no text when printf() fails, as it does without memory for a
 * long number.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_failed_print(void) {
  if (fail_prints() != 0) {
    printf("[Skipped] st_ldtos(): with this C library, no test can let printf() fail.\n");
    return 0;
  }
  enum allocator_job_result result = write_long_double(NULL);
  allow_prints();
  int failure_count = unit_test_report("st_ldtos()", result == ALLOCATOR_JOB_FAILED, "it gives no text when printf() fails");
  result = write_long_double(NULL);
  failure_count += unit_test_report("st_ldtos()", result == ALLOCATOR_JOB_DONE, "it gives the next text when printf() writes again");
  return failure_count;
}

/** {@inheritdoc} */
int run_allocation_unit_tests(void) {
  // The reader and the buffer have these tests in their own files. Only where the
  // decimal sign is no point, a number is copied before it is read.
  static const struct allocating_job jobs[] = {
    {"st_copy_string()", copy_string, 1, "C"},
    {"st_copy_characters()", copy_characters, 1, "C"},
    {"st_itos()", write_int, 1, "C"},
    {"st_ldtos()", write_long_double, 1, "C"},
    {"st_parse_double()", parse_double, 0, "C"},
    {"st_parse_double() in Spanish", parse_double, 1, "es_ES.utf8"},
    {"st_parse_long_double() in Spanish", parse_long_double, 1, "es_ES.utf8"},
    {"st_reader_take_double()", take_double, 1, "C"},
    {"st_reader_take_double() in Spanish", take_double, 2, "es_ES.utf8"},
    {"st_write_short_double() in Spanish", write_short_double, 0, "es_ES.utf8"}
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failure_count += check_job(&jobs[i]);
  }
  failure_count += check_failed_print();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
