#include <errno.h>
#include <locale.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/strutils.h"
#include "allocation_unit_tests.h"

/**
 * Room for the name of a check: its text and some numbers.
 */
#define NAME_SIZE 256

/**
 * The size of a buffer that is too small for what the jobs append.
 */
#define SMALL_BUFFER_SIZE 4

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
   * Does the job, and frees everything. JOB_REFUSED says that memory was missing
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
};

/**
 * Compares a text that a function returned with the right one, and frees it.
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
  const int difference = strcmp(text, expected);
  allocator_free(text);
  return (difference == 0) ? JOB_DONE : JOB_WRONG;
}

/**
 * Copies a string.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result copy_string(void) {
  char *copy = st_copy_string("copy me");
  return check_text(copy, "copy me");
}

/**
 * Copies the first characters of a text.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result copy_characters(void) {
  char *copy = st_copy_characters("copy me", 4);
  return check_text(copy, "copy");
}

/**
 * Writes an int as a text.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result write_int(void) {
  char *text = st_itos(-12);
  return check_text(text, "-12");
}

/**
 * Writes a long double as a text.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result write_long_double(void) {
  char *text = st_ldtos(1.5L);
  return check_text(text, "1.5000000000000");
}

/**
 * Takes a text between two quotes out of a longer one.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result take_sub_string(void) {
  char text[] = "\"key\":1";
  struct string_tokenizer *tokenizer = st_create(text);
  if (tokenizer == NULL) {
    return JOB_REFUSED;
  }
  char *key = st_sub_string(tokenizer, '"', '"');
  st_destroy(tokenizer);
  return check_text(key, "key");
}

/**
 * Takes the first characters of a longer text.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result take_slice(void) {
  char text[] = "abcdef";
  struct string_tokenizer *tokenizer = st_create(text);
  if (tokenizer == NULL) {
    return JOB_REFUSED;
  }
  char *slice = st_slice_string(tokenizer, 2);
  st_destroy(tokenizer);
  return check_text(slice, "ab");
}

/**
 * Takes the text of a number out of a longer text.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result take_numbers(void) {
  char text[] = "123,";
  struct string_tokenizer *tokenizer = st_create(text);
  if (tokenizer == NULL) {
    return JOB_REFUSED;
  }
  char *numbers = st_extract_numbers(tokenizer);
  st_destroy(tokenizer);
  return check_text(numbers, "123");
}

/**
 * Takes a number out of a longer text.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result take_double(void) {
  char text[] = "12.5,";
  struct string_tokenizer *tokenizer = st_create(text);
  if (tokenizer == NULL) {
    return JOB_REFUSED;
  }
  double *value = st_extract_double(tokenizer);
  st_destroy(tokenizer);
  if (value == NULL) {
    return JOB_REFUSED;
  }
  const double number = *value;
  allocator_free(value);
  return (number == 12.5) ? JOB_DONE : JOB_WRONG;
}

/**
 * Takes a boolean out of a longer text.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result take_boolean(void) {
  char text[] = "true,";
  struct string_tokenizer *tokenizer = st_create(text);
  if (tokenizer == NULL) {
    return JOB_REFUSED;
  }
  int *value = st_extract_boolean(tokenizer, "true", 1);
  st_destroy(tokenizer);
  if (value == NULL) {
    return JOB_REFUSED;
  }
  const int number = *value;
  allocator_free(value);
  return (number == 1) ? JOB_DONE : JOB_WRONG;
}

/**
 * Looks for a word at the start of a text.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result find_start(void) {
  char text[] = "null,";
  struct string_tokenizer *tokenizer = st_create(text);
  if (tokenizer == NULL) {
    return JOB_REFUSED;
  }
  const int found = st_starts_with(tokenizer, "null");
  st_destroy(tokenizer);
  return (found == 1) ? JOB_DONE : JOB_WRONG;
}

/**
 * Lets an empty buffer grow, or appends a text for which it has to grow.
 *
 * A buffer that can't grow must be as it was: four spaces.
 *
 * @param const char *text
 *   The text to append, or NULL to let the buffer grow only.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result grow_buffer(const char *text) {
  struct string_tokenizer *tokenizer = st_create_empty(SMALL_BUFFER_SIZE);
  if (tokenizer == NULL) {
    return JOB_REFUSED;
  }
  const int status = (text == NULL) ? st_expand_string(tokenizer, 100) : st_append_string(tokenizer, text);
  enum job_result result = JOB_WRONG;
  if (status == 0) {
    result = (tokenizer->length > SMALL_BUFFER_SIZE) ? JOB_DONE : JOB_WRONG;
  } else if (tokenizer->length == SMALL_BUFFER_SIZE && tokenizer->position == 0) {
    result = (strcmp(tokenizer->string, "    ") == 0) ? JOB_REFUSED : JOB_WRONG;
  } else {
    // The buffer changed although it couldn't grow: the job stays wrong.
  }
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
  return result;
}

/**
 * Lets an empty buffer grow.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result expand_buffer(void) {
  return grow_buffer(NULL);
}

/**
 * Appends a text to a buffer that is too small.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result append_string(void) {
  return grow_buffer("0123456789");
}

/**
 * Appends a text in quotes. The buffer grows for the first quote, for the text
 * and for the last quote.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result append_quoted_string(void) {
  struct string_tokenizer *tokenizer = st_create_empty(1);
  if (tokenizer == NULL) {
    return JOB_REFUSED;
  }
  const int status = st_append_quoted_string(tokenizer, "ab");
  const int difference = strcmp(tokenizer->string, "\"ab\"");
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
  if (status != 0) {
    return JOB_REFUSED;
  }
  return (difference == 0) ? JOB_DONE : JOB_WRONG;
}

/**
 * Reads a double. The text needs no copy where the decimal sign is a point.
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
 * Reads a double in a program that is set to Spanish, where the decimal sign is a
 * comma.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result parse_double_in_spanish(void) {
  if (setlocale(LC_ALL, "es_ES.utf8") == NULL) {
    return JOB_WRONG;
  }
  const enum job_result result = parse_double();
  (void)setlocale(LC_ALL, "C");
  return result;
}

/**
 * Reads a long double in a program that is set to Spanish.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result read_long_double_in_spanish(void) {
  if (setlocale(LC_ALL, "es_ES.utf8") == NULL) {
    return JOB_WRONG;
  }
  const long double value = st_stold("1.5");
  const int error = errno;
  (void)setlocale(LC_ALL, "C");
  if (value == 1.5L && error == 0) {
    return JOB_DONE;
  }
  return (value == 0.0L && error == ENOMEM) ? JOB_REFUSED : JOB_WRONG;
}

/**
 * Writes a double with the fewest digits in a program that is set to Spanish.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result write_short_double_in_spanish(void) {
  if (setlocale(LC_ALL, "es_ES.utf8") == NULL) {
    return JOB_WRONG;
  }
  char text[ST_DOUBLE_TEXT_SIZE] = "";
  const int status = st_write_short_double(0.1, text, sizeof(text));
  (void)setlocale(LC_ALL, "C");
  if (status != 0) {
    return JOB_REFUSED;
  }
  return (strcmp(text, "0.1") == 0) ? JOB_DONE : JOB_WRONG;
}

/**
 * Does one job with enough memory, and then with each of its allocations failing:
 * first only that one, and then all from that one on.
 *
 * @param const struct allocating_job *job
 *   The job.
 * @param struct allocator_counter *counter
 *   The counter that is set as the allocator. It has no block now.
 *
 * @return int
 *   The number of failures.
 */
static int check_job(const struct allocating_job *job, struct allocator_counter *counter) {
  const size_t earlier_call_count = allocator_counter_calls(counter);
  const enum job_result result = job->run();
  const size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "it asks for memory %zu times (%zu), and gives its result (%d)", job->call_count, call_count, (int)result);
  int failure_count = unit_test_report(job->name, result == JOB_DONE && call_count == job->call_count, name);
  for (size_t i = 1; i <= call_count; i++) {
    allocator_counter_fail_once(counter, i);
    const enum job_result result_of_one = job->run();
    allocator_counter_fail_from(counter, i);
    const enum job_result result_of_all = job->run();
    allocator_counter_fail_none(counter);
    const size_t block_count = allocator_counter_blocks(counter);
    const int is_reported = (result_of_one == JOB_REFUSED && result_of_all == JOB_REFUSED && block_count == 0);
    snprintf(name, sizeof(name), "it reports that request %zu fails (%d and %d, %zu blocks left)", i, (int)result_of_one, (int)result_of_all, block_count);
    failure_count += unit_test_report(job->name, is_reported, name);
  }
  return failure_count;
}

/** {@inheritdoc} */
int run_allocation_unit_tests(struct allocator_counter *counter) {
  // A job that reads from a text needs one allocation for its tokenizer, and one
  // that appends needs two.
  const struct allocating_job jobs[] = {
    {"st_copy_string()", copy_string, 1},
    {"st_copy_characters()", copy_characters, 1},
    {"st_itos()", write_int, 1},
    {"st_ldtos()", write_long_double, 1},
    {"st_sub_string()", take_sub_string, 2},
    {"st_slice_string()", take_slice, 2},
    {"st_extract_numbers()", take_numbers, 2},
    {"st_extract_double()", take_double, 3},
    {"st_extract_boolean()", take_boolean, 2},
    {"st_starts_with()", find_start, 1},
    {"st_expand_string()", expand_buffer, 3},
    {"st_append_string()", append_string, 3},
    {"st_append_quoted_string()", append_quoted_string, 5},
    {"st_parse_double()", parse_double, 0},
    {"st_parse_double() in Spanish", parse_double_in_spanish, 1},
    {"st_stold() in Spanish", read_long_double_in_spanish, 1},
    {"st_write_short_double() in Spanish", write_short_double_in_spanish, 0}
  };
  printf("------------------- each allocation fails -------------------\n");
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failure_count += check_job(&jobs[i], counter);
  }
  printf("\n");
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
