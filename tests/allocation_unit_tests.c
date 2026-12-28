/**
 * @file allocation_unit_tests.c
 * @brief The tests of missing memory: each allocation of each job fails, alone and with all
 *   after it.
 */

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
 * Room for the name of a check: the words of a report, and how the requests failed.
 */
#define NAME_SIZE (ALLOCATOR_COUNTER_TEXT_SIZE + 32)

/**
 * Lets each request of a job fail in turn: allocator_counter_fail_each() or
 * allocator_counter_fail_from_each().
 *
 * @param struct allocator_counter *counter
 *   The counter, from which the job gets its memory.
 * @param allocator_job_function job
 *   The job.
 * @param void *context
 *   What the job gets.
 * @param size_t most_rounds
 *   The most rounds.
 *
 * @return struct allocator_counter_report
 *   What it has seen.
 */
typedef struct allocator_counter_report (*fail_function)(struct allocator_counter *counter, allocator_job_function job, void *context, size_t most_rounds);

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
   * The language that the program has during the job.
   *
   * @var const char *language.
   */
  const char *language;

  /**
   * How this language writes 0.5.
   *
   * @var const char *half.
   */
  const char *half;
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
 * Copy a string that may be missing.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result copy_optional_string(void *context) {
  (void)context;
  char place = '#';
  char *copy = &place;
  int status = st_copy_optional_string("copy me", &copy);
  if (status != 0) {
    return (copy == NULL) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
  }
  // A 0 without a copy would say that there was no text.
  return (copy == NULL) ? ALLOCATOR_JOB_WRONG : check_text(copy, "copy me");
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
 * Check a job that has to give its result without any memory.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_without_memory(const struct allocating_job *job) {
  struct allocator_counter *counter = allocator_counter_of_program();
  size_t earlier_call_count = allocator_counter_calls(counter);
  allocator_counter_fail_from(counter, 1);
  enum allocator_job_result result = job->run(NULL);
  allocator_counter_fail_none(counter);
  size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  return unit_test_report(job->name, result == ALLOCATOR_JOB_DONE && call_count == 0, "it asks for no memory, and gives its result without any");
}

/**
 * Let each request of a job fail in turn, and check that the job reports it.
 *
 * @param const struct allocating_job *job
 *   The job.
 * @param fail_function fail_requests
 *   Lets them fail.
 * @param const char *way
 *   How the requests fail, for the line of the check.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_failures(const struct allocating_job *job, fail_function fail_requests, const char *way) {
  struct allocator_counter *counter = allocator_counter_of_program();
  struct allocator_counter_report report = fail_requests(counter, job->run, NULL, job->call_count + 1);
  char text[ALLOCATOR_COUNTER_TEXT_SIZE];
  int is_right = allocator_counter_describe(&report, job->call_count, text, sizeof(text));
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%s, each one %s", text, way);  // The room is enough for both.
  return unit_test_report(job->name, is_right, name);
}

/**
 * Do one job in its language, with too little memory in every way. The last round of each way
 * has enough.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_job(const struct allocating_job *job) {
  int failure_count = unit_test_enter_language(job->language, job->half);
  if (job->call_count == 0) {
    failure_count += check_without_memory(job);
  } else {
    failure_count += check_failures(job, allocator_counter_fail_each, "alone");
    failure_count += check_failures(job, allocator_counter_fail_from_each, "with all after it");
  }
  unit_test_leave_language();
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
    {"st_copy_string()", copy_string, 1, "C", "0.5"},
    {"st_copy_characters()", copy_characters, 1, "C", "0.5"},
    {"st_copy_optional_string()", copy_optional_string, 1, "C", "0.5"},
    {"st_itos()", write_int, 1, "C", "0.5"},
    {"st_ldtos()", write_long_double, 1, "C", "0.5"},
    {"st_parse_double()", parse_double, 0, "C", "0.5"},
    {"st_parse_double() in Spanish", parse_double, 1, "es_ES.utf8", "0,5"},
    {"st_parse_long_double() in Spanish", parse_long_double, 1, "es_ES.utf8", "0,5"},
    {"st_reader_take_double()", take_double, 1, "C", "0.5"},
    {"st_reader_take_double() in Spanish", take_double, 2, "es_ES.utf8", "0,5"},
    {"st_write_short_double() in Spanish", write_short_double, 0, "es_ES.utf8", "0,5"}
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failure_count += check_job(&jobs[i]);
  }
  failure_count += check_failed_print();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
