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
 * @file buffer_unit_tests.c
 * @brief The tests of the buffer, which builds a text.
 */

#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <allocator_counter_failures.h>
#include <prng.h>
#include <test.h>
#include "../include/str_buffer.h"
#include "buffer_unit_tests.h"

/**
 * Room for the name of a check: a few words, and two numbers.
 */
#define NAME_SIZE 160

/**
 * The number of small pieces, and the most requests for memory that they may need: one
 * for the buffer, and one each time when the room doubles.
 */
#define SMALL_PIECE_COUNT 100000
#define MOST_REQUESTS 20

/**
 * The number of random texts, the most pieces in each, and the length of the longest
 * piece.
 */
#define RANDOM_TEXT_COUNT 3000
#define RANDOM_PIECE_COUNT 12
#define RANDOM_PIECE_LENGTH 40

/**
 * Room for the text of a random round.
 */
#define RANDOM_TEXT_SIZE (RANDOM_PIECE_COUNT * RANDOM_PIECE_LENGTH + 1)

/**
 * The start of the random numbers. It draws the same texts in every run.
 */
#define RANDOM_SEED 1

/**
 * The text of append_sentence(). It has a piece of each kind.
 */
#define SENTENCE "The price is -12.5!"

/**
 * A number, and its text.
 */
struct number_case {

  /**
   * The text, as st_write_double() writes it.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The number.
   *
   * @var double value.
   */
  double value;
};

/**
 * A room that no buffer can have.
 */
struct refused_room {

  /**
   * Why it can't.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The number of characters.
   *
   * @var size_t capacity.
   */
  size_t capacity;
};

/**
 * The text that a random round has to give.
 */
struct expected_text {

  /**
   * The text, with its closing zero byte.
   *
   * @var char text[RANDOM_TEXT_SIZE].
   */
  char text[RANDOM_TEXT_SIZE];

  /**
   * Its length, without the closing zero byte.
   *
   * @var size_t length.
   */
  size_t length;
};

/**
 * Finish a buffer, and compare its text with the one that is expected.
 *
 * @param const char *name
 *   Which check it is.
 * @param struct st_buffer *buffer
 *   The buffer. It is gone then.
 * @param const char *expected
 *   The text; NULL when there must be none.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_finished_text(const char *name, struct st_buffer *buffer, const char *expected) {
  char *text = st_buffer_finish(&buffer);
  int failure_count = unit_test_text(name, text, expected);
  allocator_free(text);
  return failure_count;
}

/**
 * Append a sentence with a piece of each kind.
 *
 * @param struct st_buffer *buffer
 *   The buffer.
 */
static void append_sentence(struct st_buffer *buffer) {
  st_buffer_append(buffer, "The price");
  st_buffer_append(buffer, " is ");
  st_buffer_append_double(buffer, -12.5);
  st_buffer_append(buffer, "!");
}

/**
 * Check that a buffer builds the same text, whatever room it has at first.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_capacities(void) {
  size_t length = strlen(SENTENCE);
  const size_t capacities[] = {0, 1, 4, length - 1, length, length + 1, 1000};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(capacities) / sizeof(capacities[0]); i++) {
    struct st_buffer *buffer = st_buffer_create(capacities[i]);
    append_sentence(buffer);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "a sentence, with room for %zu characters at first", capacities[i]);
    failure_count += check_finished_text(name, buffer, SENTENCE);
  }
  return failure_count;
}

/**
 * Check that room which is large enough needs no second block.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_exact_room(void) {
  const struct allocator_counter *counter = allocator_counter_of_program();
  size_t length = strlen(SENTENCE);
  struct st_buffer *buffer = st_buffer_create(length);
  size_t earlier_count = allocator_counter_calls(counter);
  append_sentence(buffer);
  char *text = st_buffer_finish(&buffer);
  size_t call_count = allocator_counter_calls(counter) - earlier_count;
  bool is_right = text != NULL && strcmp(text, SENTENCE) == 0;
  allocator_free(text);
  return unit_test_report("st_buffer_create()", is_right && call_count == 0, "a text of the length that was asked for needs no other block, up to its end");
}

/**
 * Check numbers, up to the one with the longest text.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_numbers(void) {
  static const struct number_case cases[] = {
    {"0", 0.0},
    {"0.10000000000000001", 0.1},
    {"-2.25", -2.25},
    {"1e+22", 1e22},
    {"-4.9406564584124654e-324", -DBL_TRUE_MIN},
    {"-1.7976931348623157e+308", -DBL_MAX},
    {"inf", INFINITY},
    {"nan", NAN},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct st_buffer *buffer = st_buffer_create(0);
    st_buffer_append_double(buffer, cases[i].value);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "%s in a buffer, as st_write_double() writes it", cases[i].text);
    failure_count += check_finished_text(name, buffer, cases[i].text);
  }
  return failure_count;
}

/**
 * Check buffers that nobody appended to, and one that nobody wants any more.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_empty_buffers(void) {
  struct st_buffer *buffer = st_buffer_create(8);
  int failure_count = check_finished_text("the text of a new buffer is empty", buffer, "");
  buffer = st_buffer_create(0);
  st_buffer_append(buffer, "");
  failure_count += check_finished_text("the text of a buffer that got an empty one is empty", buffer, "");

  // A buffer can be freed with its text in it. The counter would see a lost block.
  buffer = st_buffer_create(8);
  append_sentence(buffer);
  st_buffer_destroy(&buffer);
  failure_count += unit_test_report("st_buffer_destroy()", buffer == NULL, "the pointer of the caller is NULL after its buffer was freed");

  // A second call finds that pointer, and frees nothing twice.
  st_buffer_destroy(&buffer);
  return failure_count;
}

/**
 * Check that a finished buffer is gone for its caller: what comes after the finish does nothing.
 * The counter would see a block that is freed twice.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_finished_buffers(void) {
  struct st_buffer *buffer = st_buffer_create(8);
  append_sentence(buffer);
  char *text = st_buffer_finish(&buffer);
  int failure_count = unit_test_report("st_buffer_finish()", buffer == NULL, "the pointer of the caller is NULL after its buffer was finished");
  failure_count += unit_test_text("st_buffer_finish() gives the text when it takes the pointer away", text, SENTENCE);
  allocator_free(text);

  // An append finds no buffer, and makes none.
  append_sentence(buffer);
  failure_count += unit_test_report("st_buffer_append() after the finish", buffer == NULL, "it makes no new buffer");

  // Neither a second finish nor a destroy finds a buffer there.
  const char *second_text = st_buffer_finish(&buffer);
  failure_count += unit_test_report("a second st_buffer_finish()", second_text == NULL, "it gives no text, and frees nothing twice");
  st_buffer_destroy(&buffer);
  failure_count += unit_test_report("st_buffer_destroy() after the finish", buffer == NULL, "it frees nothing twice, and the pointer stays NULL");
  return failure_count;
}

/**
 * Check what comes of a call without a buffer or without a text.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_missing_arguments(void) {
  // It may not crash.
  st_buffer_destroy(NULL);
  struct st_buffer *no_buffer = NULL;
  st_buffer_destroy(&no_buffer);
  const char *no_text = st_buffer_finish(NULL);
  append_sentence(NULL);
  int failure_count = check_finished_text("there is no text without a buffer", NULL, NULL);
  failure_count += unit_test_report("st_buffer_finish() without the address of a pointer", no_text == NULL, "it gives no text");

  // The missing piece is the only one, the first one, the last one, and one in the middle.
  struct st_buffer *buffer = st_buffer_create(8);
  st_buffer_append(buffer, NULL);
  failure_count += check_finished_text("there is no text when the only piece is missing", buffer, NULL);
  buffer = st_buffer_create(8);
  st_buffer_append(buffer, NULL);
  append_sentence(buffer);
  failure_count += check_finished_text("there is no text when the first piece is missing", buffer, NULL);
  buffer = st_buffer_create(8);
  append_sentence(buffer);
  st_buffer_append(buffer, NULL);
  failure_count += check_finished_text("there is no text when the last piece is missing", buffer, NULL);
  buffer = st_buffer_create(8);
  append_sentence(buffer);
  st_buffer_append(buffer, NULL);
  append_sentence(buffer);
  return failure_count + check_finished_text("there is no text when a piece in the middle is missing", buffer, NULL);
}

/**
 * Check characters with zero bytes among them, and the length that the buffer tells.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_characters(void) {
  static const char expected[] = "ab\0cd\0\0e";
  struct st_buffer *buffer = st_buffer_create(0);
  size_t first_length = st_buffer_length(buffer);
  st_buffer_append_characters(buffer, "ab\0c and more", 4);
  size_t middle_length = st_buffer_length(buffer);
  st_buffer_append_characters(buffer, "never read", 0);
  st_buffer_append_characters(buffer, "d\0", 2);
  st_buffer_append(buffer, "");
  st_buffer_append_characters(buffer, "\0e", 2);
  size_t length = st_buffer_length(buffer);
  char *text = st_buffer_finish(&buffer);
  int failure_count = unit_test_report("st_buffer_length()", first_length == 0 && middle_length == 4 && length == 8, "it counts each character, also a zero byte, and none for a length of 0");

  // The closing zero byte is the ninth one of both.
  bool is_same = text != NULL && memcmp(text, expected, sizeof(expected)) == 0;
  failure_count += unit_test_report("st_buffer_append_characters()", is_same, "zero bytes among the characters are copied like any other, and one closes the text");
  allocator_free(text);
  return failure_count;
}

/**
 * Check characters that stand in a block of exactly their size, without a closing zero byte. The
 * memory checks that run the tests see a read behind it.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_characters_in_block(void) {
  char *block = allocator_allocate(3, sizeof(char));
  if (block == NULL) {
    return unit_test_report("st_buffer_append_characters()", 0, "there is memory for a block of three bytes");
  }
  memcpy(block, "xyz", 3);
  struct st_buffer *buffer = st_buffer_create(1);
  st_buffer_append_characters(buffer, block, 3);
  st_buffer_append_characters(buffer, block, 2);
  allocator_free(block);
  return check_finished_text("characters without a closing zero byte, twice", buffer, "xyzxy");
}

/**
 * Check the characters that a buffer can't take, and what it tells about its length then.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_characters(void) {
  // It may not crash, and nothing is read.
  st_buffer_append_characters(NULL, "a", 1);
  size_t length = st_buffer_length(NULL);
  int failure_count = unit_test_report("st_buffer_length()", length == 0, "no buffer has no characters");
  struct st_buffer *buffer = st_buffer_create(8);
  st_buffer_append_characters(buffer, NULL, 0);
  failure_count += check_finished_text("there is no text when no characters at all are a piece", buffer, NULL);

  // No block has so many bytes, so the piece is a hole before one of them is read. With the three
  // characters before it and the closing zero byte, the last one is exactly SIZE_MAX bytes. A
  // shorter piece would ask the system for its block, and the memory checks end such a program.
  static const size_t lengths[] = {SIZE_MAX, SIZE_MAX - 3, SIZE_MAX - 4};
  for (size_t i = 0; i < sizeof(lengths) / sizeof(lengths[0]); i++) {
    buffer = st_buffer_create(8);
    st_buffer_append(buffer, "old");
    st_buffer_append_characters(buffer, "a", lengths[i]);
    st_buffer_append(buffer, "new");
    length = st_buffer_length(buffer);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "behind a piece of %zu characters, the length is still the one before it", lengths[i]);
    failure_count += unit_test_report("st_buffer_length()", length == 3, name);
    (void)snprintf(name, sizeof(name), "there is no text with a piece of %zu characters", lengths[i]);
    failure_count += check_finished_text(name, buffer, NULL);
  }
  return failure_count;
}

/**
 * Check that a buffer with more room than there is memory for is refused.
 *
 * The allocator refuses both sizes too, also the 0 to which the larger one would wrap around. So
 * this doesn't show that the buffer looks at the size itself: only a text of nearly SIZE_MAX
 * characters could show it.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_largest_capacities(void) {
  static const struct refused_room cases[] = {
    {"room for SIZE_MAX characters, without a size for the closing zero byte, is refused", SIZE_MAX},
    {"room that is too large for a block is refused", SIZE_MAX - 1},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct st_buffer *buffer = st_buffer_create(cases[i].capacity);
    failure_count += unit_test_report("st_buffer_create()", buffer == NULL, cases[i].name);
    st_buffer_destroy(&buffer);
  }
  return failure_count;
}

/**
 * Build a sentence while one request for memory fails, and check that nobody gets a text
 * with a hole.
 *
 * @param size_t request
 *   Which request fails, from 1. There is memory again after it.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_failed_request(size_t request) {
  struct allocator_counter *counter = allocator_counter_of_program();
  allocator_counter_fail_once(counter, request);
  struct st_buffer *buffer = st_buffer_create(0);
  append_sentence(buffer);
  allocator_counter_fail_none(counter);

  // There is memory again, and the hole stays.
  st_buffer_append(buffer, " And more.");
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "there is no text after request %zu failed", request);
  return check_finished_text(name, buffer, NULL);
}

/**
 * Check every request of a sentence. It has one for the buffer, one for its first room,
 * and one for each time when the room gets larger.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_failed_requests(void) {
  const struct allocator_counter *counter = allocator_counter_of_program();
  size_t earlier_count = allocator_counter_calls(counter);
  struct st_buffer *buffer = st_buffer_create(0);
  append_sentence(buffer);
  st_buffer_destroy(&buffer);
  size_t request_count = allocator_counter_calls(counter) - earlier_count;
  int failure_count = unit_test_report("st_buffer_append()", request_count > 3, "a sentence needs more than one larger room");
  for (size_t i = 1; i <= request_count; i++) {
    failure_count += check_failed_request(i);
  }
  return failure_count;
}

/**
 * Check that many small pieces need few blocks.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_growth(void) {
  const struct allocator_counter *counter = allocator_counter_of_program();
  size_t earlier_count = allocator_counter_calls(counter);
  struct st_buffer *buffer = st_buffer_create(0);
  for (int i = 0; i < SMALL_PIECE_COUNT; i++) {
    st_buffer_append(buffer, "x");
  }
  size_t request_count = allocator_counter_calls(counter) - earlier_count;
  char *text = st_buffer_finish(&buffer);
  size_t length = (text != NULL) ? strlen(text) : 0;
  allocator_free(text);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%d pieces of one character ask for memory %d times at most (%zu)", SMALL_PIECE_COUNT, MOST_REQUESTS, request_count);
  int failure_count = unit_test_report("st_buffer_append()", request_count <= MOST_REQUESTS, name);
  failure_count += unit_test_report("st_buffer_append()", length == SMALL_PIECE_COUNT, "all of them are in the text");
  return failure_count;
}

/**
 * Add a piece to the expected text.
 *
 * @param struct expected_text *expected
 *   The text. It has room for every piece of a round.
 * @param const char *piece
 *   The piece.
 * @param size_t length
 *   How many characters it has.
 */
static void expect(struct expected_text *expected, const char *piece, size_t length) {
  memcpy(&expected->text[expected->length], piece, length);
  expected->length += length;
  expected->text[expected->length] = '\0';
}

/**
 * Append a random piece to a buffer, and to the expected text.
 *
 * @param struct prng *prng
 *   The generator.
 * @param struct st_buffer *buffer
 *   The buffer.
 * @param struct expected_text *expected
 *   The expected text so far.
 */
static void append_random_piece(struct prng *prng, struct st_buffer *buffer, struct expected_text *expected) {
  char piece[RANDOM_PIECE_LENGTH + 1];
  size_t length = (size_t)prng_next_below(prng, sizeof(piece));
  uint64_t choice = prng_next_below(prng, 2);

  // A piece with its length can have every byte, and a text every one but the zero byte.
  uint64_t first_byte = (choice == 0) ? 0 : 1;
  for (size_t i = 0; i < length; i++) {
    piece[i] = (char)(first_byte + prng_next_below(prng, UINT8_MAX + 1 - first_byte));
  }
  piece[length] = '\0';
  expect(expected, piece, length);
  if (choice == 0) {
    st_buffer_append_characters(buffer, piece, length);
  } else {
    st_buffer_append(buffer, piece);
  }
}

/**
 * Build one random text in a buffer, and tell whether it is right.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return bool
 *   True when it is right.
 */
static bool is_random_text_right(struct prng *prng) {
  struct expected_text expected = {.length = 0};
  size_t capacity = (size_t)prng_next_below(prng, RANDOM_TEXT_SIZE);
  uint64_t piece_count = prng_next_below(prng, RANDOM_PIECE_COUNT + 1);
  struct st_buffer *buffer = st_buffer_create(capacity);
  for (uint64_t i = 0; i < piece_count; i++) {
    append_random_piece(prng, buffer, &expected);
  }
  size_t length = st_buffer_length(buffer);
  char *text = st_buffer_finish(&buffer);
  bool is_right = text != NULL && length == expected.length && memcmp(text, expected.text, length + 1) == 0;
  allocator_free(text);
  return is_right;
}

/**
 * Check random texts of random pieces.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_random_texts(void) {
  struct prng *prng = prng_create(RANDOM_SEED);
  if (prng == NULL) {
    return unit_test_report("prng_create()", 0, "there is a generator");
  }
  int wrong_count = 0;
  for (int i = 0; i < RANDOM_TEXT_COUNT; i++) {
    if (!is_random_text_right(prng)) {
      wrong_count++;
    }
  }
  prng_destroy(prng);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%d random texts are the sum of their pieces (%d are not)", RANDOM_TEXT_COUNT, wrong_count);
  return unit_test_report("st_buffer_append()", wrong_count == 0, name);
}

/** {@inheritdoc} */
int run_buffer_unit_tests(void) {
  int failure_count = check_capacities();
  failure_count += check_exact_room();
  failure_count += check_numbers();
  failure_count += check_empty_buffers();
  failure_count += check_finished_buffers();
  failure_count += check_missing_arguments();
  failure_count += check_characters();
  failure_count += check_characters_in_block();
  failure_count += check_refused_characters();
  failure_count += check_largest_capacities();
  failure_count += check_failed_requests();
  failure_count += check_growth();
  failure_count += check_random_texts();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
