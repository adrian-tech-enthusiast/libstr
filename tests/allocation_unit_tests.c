/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file allocation_unit_tests.c
 * @brief The tests of missing memory: each allocation of each job fails, alone and with all
 *   after it.
 */

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <allocator_counter_failures.h>
#include <test.h>
#include <test_surroundings.h>
#include "../include/str.h"
#include "../include/str_long_double.h"
#include "allocation_unit_tests.h"
#include "planned_print.h"

/**
 * The most characters of a number that is read without memory, as number_read.c has it.
 */
#define SHORT_NUMBER_LENGTH 127

/**
 * Room for a number that is longer, and for a character behind it.
 */
#define LONG_NUMBER_SIZE 160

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
 *   ALLOCATOR_JOB_FAILED for NULL, ALLOCATOR_JOB_DONE for the right text, otherwise
 *   ALLOCATOR_JOB_WRONG.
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
 * Copy a text.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result copy_text(void *context) {
  (void)context;
  char *copy = str_copy_text("copy me");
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
  char *copy = str_copy_characters("copy me", 4);
  return check_text(copy, "copy");
}

/**
 * Copy a text that may be missing.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result copy_optional_text(void *context) {
  (void)context;
  char place = '#';
  char *copy = &place;
  enum str_status status = str_copy_optional_text("copy me", &copy);
  if (status != STR_OK) {
    // Missing memory is the only thing that may stop this call, and it leaves no copy.
    return (status == STR_NO_MEMORY && copy == NULL) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
  }

  // A 0 without a copy would say that there was no text.
  return (copy == NULL) ? ALLOCATOR_JOB_WRONG : check_text(copy, "copy me");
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
  char text[STR_LONG_DOUBLE_TEXT_SIZE] = "#";
  enum str_status status = str_write_long_double(1.5L, text);
  if (status == STR_OK) {
    return (strcmp(text, "1.5000000000000") == 0) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
  }
  return (status == STR_NO_MEMORY && text[0] == '#') ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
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
  enum str_status status = str_parse_double("1.5", &value);
  if (status == STR_OK) {
    return (value == 1.5) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
  }
  return (status == STR_NO_MEMORY && value == -1.0) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
}

/**
 * Read a number with a given count of characters, which stands in front of another digit.
 *
 * @param size_t length
 *   The number of characters, at least 3 and less than LONG_NUMBER_SIZE.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result parse_characters(size_t length) {
  // 1.5 with zeros behind it. The 9 is no part of the number.
  char text[LONG_NUMBER_SIZE];
  memset(text, '0', sizeof(text));
  memcpy(text, "1.5", 3);
  text[length] = '9';
  double value = -1.0;
  enum str_status status = str_parse_double_characters(text, length, &value);
  if (status == STR_OK) {
    return (value == 1.5) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
  }
  return (status == STR_NO_MEMORY && value == -1.0) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
}

/**
 * Read the longest number that needs no memory from a longer text.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result parse_short_characters(void *context) {
  (void)context;
  return parse_characters(SHORT_NUMBER_LENGTH);
}

/**
 * Read the shortest number that needs memory from a longer text.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result parse_long_characters(void *context) {
  (void)context;
  return parse_characters(SHORT_NUMBER_LENGTH + 1);
}

/**
 * Read a whole text that is the shortest number which needs memory in a language with a comma.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result parse_long_text(void *context) {
  (void)context;
  char text[LONG_NUMBER_SIZE];
  memset(text, '0', sizeof(text));
  memcpy(text, "1.5", 3);
  text[SHORT_NUMBER_LENGTH + 1] = '\0';
  double value = -1.0;
  enum str_status status = str_parse_double(text, &value);
  if (status == STR_OK) {
    return (value == 1.5) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
  }
  return (status == STR_NO_MEMORY && value == -1.0) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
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
  enum str_status status = str_parse_long_double("1.5", &value);
  if (status == STR_OK) {
    return (value == 1.5L) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
  }
  return (status == STR_NO_MEMORY && value == -1.0L) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
}

/**
 * Read a long double from a whole text that is the shortest number which needs memory in a language
 * with a comma.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result parse_long_double_text(void *context) {
  (void)context;
  char text[LONG_NUMBER_SIZE];
  memset(text, '0', sizeof(text));
  memcpy(text, "1.5", 3);
  text[SHORT_NUMBER_LENGTH + 1] = '\0';
  long double value = -1.0L;
  enum str_status status = str_parse_long_double(text, &value);
  if (status == STR_OK) {
    return (value == 1.5L) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
  }
  return (status == STR_NO_MEMORY && value == -1.0L) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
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
  char text[STR_DOUBLE_TEXT_SIZE] = "";
  str_write_short_double(0.1, text);
  return (strcmp(text, "0.1") == 0) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
}

/**
 * Check a job that has to give its result without any memory.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_without_memory(const struct allocating_job *job) {
  struct allocator_counter *counter = allocator_counter_of_program();
  size_t earlier_call_count = allocator_counter_calls(counter);
  allocator_counter_fail_from(counter, 1);
  enum allocator_job_result result = job->run(NULL);
  allocator_counter_fail_none(counter);
  size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  return unit_test_report(job->name, "it asks for no memory, and gives its result without any", result == ALLOCATOR_JOB_DONE && call_count == 0);
}

/**
 * Do one job with too little memory in every way, in the language that the program has now.
 *
 * @param void *context
 *   The address of the job, a const struct allocating_job *.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_job_in_language(void *context) {
  const struct allocating_job *const *address = context;
  const struct allocating_job *job = *address;
  if (job->call_count == 0) {
    return check_without_memory(job);
  }
  struct allocator_counter *counter = allocator_counter_of_program();
  const struct allocator_counter_job counted_job = {.run = job->run, .request_count = job->call_count};
  struct allocator_counter_result result = allocator_counter_fail_both_ways(counter, &counted_job);
  return unit_test_report(job->name, result.text, result.is_right);
}

/**
 * Do one job in its language, with too little memory in every way.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_job(const struct allocating_job *job) {
  return unit_test_in_language(job->language, job->half, check_job_in_language, &job);
}

/**
 * Check that str_write_long_double() says it when printf() fails, as it does without memory for a
 * long number.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_failed_print(void) {
  if (fail_prints() != 0) {
    printf("[Skipped] str_write_long_double(): with this C library, no test can let printf() fail.\n");
    return 0;
  }
  enum allocator_job_result result = write_long_double(NULL);
  allow_prints();
  size_t failure_count = unit_test_report("str_write_long_double()", "it says that there is no memory when printf() fails, and writes nothing", result == ALLOCATOR_JOB_FAILED);
  result = write_long_double(NULL);
  failure_count += unit_test_report("str_write_long_double()", "it writes the next text when printf() writes again", result == ALLOCATOR_JOB_DONE);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_allocation_unit_tests(void) {
  // The buffer has these tests in its own file. A number is copied before it is read when it
  // has no closing zero byte, and where the decimal sign is no point. Up to 127 characters, the
  // copy needs no memory.
  static const struct allocating_job jobs[] = {
    {"str_copy_text()", copy_text, 1, "C", "0.5"},
    {"str_copy_characters()", copy_characters, 1, "C", "0.5"},
    {"str_copy_optional_text()", copy_optional_text, 1, "C", "0.5"},
    {"str_write_long_double()", write_long_double, 0, "C", "0.5"},
    {"str_parse_double()", parse_double, 0, "C", "0.5"},
    {"str_parse_double() in Spanish", parse_double, 0, "es_ES.utf8", "0,5"},
    {"str_parse_double() in Spanish, 128 characters", parse_long_text, 1, "es_ES.utf8", "0,5"},
    {"str_parse_long_double() in Spanish", parse_long_double, 0, "es_ES.utf8", "0,5"},
    {"str_parse_long_double() in Spanish, 128 characters", parse_long_double_text, 1, "es_ES.utf8", "0,5"},
    {"str_parse_double_characters(), 127 characters", parse_short_characters, 0, "C", "0.5"},
    {"str_parse_double_characters() in Spanish, 127 characters", parse_short_characters, 0, "es_ES.utf8", "0,5"},
    {"str_parse_double_characters(), 128 characters", parse_long_characters, 1, "C", "0.5"},
    {"str_parse_double_characters() in Spanish, 128 characters", parse_long_characters, 2, "es_ES.utf8", "0,5"},
    {"str_write_short_double() in Spanish", write_short_double, 0, "es_ES.utf8", "0,5"},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failure_count += check_job(&jobs[i]);
  }
  failure_count += check_failed_print();
  return failure_count;
}
