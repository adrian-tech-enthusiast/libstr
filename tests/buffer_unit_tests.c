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
#define SENTENCE "The price of a ticket for all of us is -12.5!"

/**
 * A number, and its text.
 */
struct number_case {

  /**
   * The text, as str_write_double() writes it.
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
 * @param struct str_buffer *buffer
 *   The buffer. It is gone then.
 * @param const char *expected
 *   The text; NULL when there must be none.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_finished_text(const char *name, struct str_buffer *buffer, const char *expected) {
  char *text = str_buffer_finish(&buffer);
  size_t failure_count = unit_test_text(name, text, expected);
  allocator_free(text);
  return failure_count;
}

/**
 * Append a sentence with a piece of each kind.
 *
 * @param struct str_buffer *buffer
 *   The buffer.
 */
static void append_sentence(struct str_buffer *buffer) {
  str_buffer_append(buffer, "The price of a ticket");
  str_buffer_append(buffer, " for all of us is ");
  str_buffer_append_double(buffer, -12.5);
  str_buffer_append(buffer, "!");
}

/**
 * Check that a buffer builds the same text, whatever room it has at first.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_capacities(void) {
  size_t length = strlen(SENTENCE);
  const size_t capacities[] = {0, 1, 4, length - 1, length, length + 1, 1000};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(capacities) / sizeof(capacities[0]); i++) {
    struct str_buffer *buffer = str_buffer_create(capacities[i]);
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
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_exact_room(void) {
  const struct allocator_counter *counter = allocator_counter_of_program();
  size_t length = strlen(SENTENCE);
  struct str_buffer *buffer = str_buffer_create(length);
  size_t earlier_count = allocator_counter_calls(counter);
  append_sentence(buffer);
  char *text = str_buffer_finish(&buffer);
  size_t call_count = allocator_counter_calls(counter) - earlier_count;
  bool is_right = text != NULL && strcmp(text, SENTENCE) == 0;
  allocator_free(text);
  return unit_test_report("str_buffer_create()", "a text of the length that was asked for needs no other block, up to its end", is_right && call_count == 0);
}

/**
 * Check numbers, up to the one with the longest text.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_numbers(void) {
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
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct str_buffer *buffer = str_buffer_create(0);
    str_buffer_append_double(buffer, cases[i].value);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "%s in a buffer, as str_write_double() writes it", cases[i].text);
    failure_count += check_finished_text(name, buffer, cases[i].text);
  }
  return failure_count;
}

/**
 * Check buffers that nobody appended to, and one that nobody wants any more.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_empty_buffers(void) {
  struct str_buffer *buffer = str_buffer_create(8);
  size_t failure_count = check_finished_text("the text of a new buffer is empty", buffer, "");
  buffer = str_buffer_create(0);
  str_buffer_append(buffer, "");
  failure_count += check_finished_text("the text of a buffer that got an empty one is empty", buffer, "");

  // A buffer can be freed with its text in it. The counter would see a lost block.
  buffer = str_buffer_create(8);
  append_sentence(buffer);
  str_buffer_destroy(&buffer);
  failure_count += unit_test_report("str_buffer_destroy()", "the pointer of the caller is NULL after its buffer was freed", buffer == NULL);

  // A second call finds that pointer, and frees nothing twice.
  str_buffer_destroy(&buffer);
  return failure_count;
}

/**
 * Check that a finished buffer is gone for its caller: what comes after the finish does nothing.
 * The counter would see a block that is freed twice.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_finished_buffers(void) {
  struct str_buffer *buffer = str_buffer_create(8);
  append_sentence(buffer);
  char *text = str_buffer_finish(&buffer);
  size_t failure_count = unit_test_report("str_buffer_finish()", "the pointer of the caller is NULL after its buffer was finished", buffer == NULL);
  failure_count += unit_test_text("str_buffer_finish() gives the text when it takes the pointer away", text, SENTENCE);
  allocator_free(text);

  // An append finds no buffer, and makes none.
  append_sentence(buffer);
  failure_count += unit_test_report("str_buffer_append() after the finish", "it makes no new buffer", buffer == NULL);

  // Neither a second finish nor a destroy finds a buffer there.
  const char *second_text = str_buffer_finish(&buffer);
  failure_count += unit_test_report("a second str_buffer_finish()", "it gives no text, and frees nothing twice", second_text == NULL);
  str_buffer_destroy(&buffer);
  failure_count += unit_test_report("str_buffer_destroy() after the finish", "it frees nothing twice, and the pointer stays NULL", buffer == NULL);
  return failure_count;
}

/**
 * Check what comes of a call without a buffer or without a text.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_missing_arguments(void) {
  // It may not crash.
  str_buffer_destroy(NULL);
  struct str_buffer *no_buffer = NULL;
  str_buffer_destroy(&no_buffer);
  const char *no_text = str_buffer_finish(NULL);
  append_sentence(NULL);
  size_t failure_count = check_finished_text("there is no text without a buffer", NULL, NULL);
  failure_count += unit_test_report("str_buffer_finish() without the address of a pointer", "it gives no text", no_text == NULL);

  // The missing piece is the only one, the first one, the last one, and one in the middle.
  struct str_buffer *buffer = str_buffer_create(8);
  str_buffer_append(buffer, NULL);
  failure_count += check_finished_text("there is no text when the only piece is missing", buffer, NULL);
  buffer = str_buffer_create(8);
  str_buffer_append(buffer, NULL);
  append_sentence(buffer);
  failure_count += check_finished_text("there is no text when the first piece is missing", buffer, NULL);
  buffer = str_buffer_create(8);
  append_sentence(buffer);
  str_buffer_append(buffer, NULL);
  failure_count += check_finished_text("there is no text when the last piece is missing", buffer, NULL);
  buffer = str_buffer_create(8);
  append_sentence(buffer);
  str_buffer_append(buffer, NULL);
  append_sentence(buffer);
  return failure_count + check_finished_text("there is no text when a piece in the middle is missing", buffer, NULL);
}

/**
 * Check characters with zero bytes among them, and the length that the buffer tells.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_characters(void) {
  static const char expected[] = "ab\0cd\0\0e";
  struct str_buffer *buffer = str_buffer_create(0);
  size_t first_length = str_buffer_length(buffer);
  str_buffer_append_characters(buffer, "ab\0c and more", 4);
  size_t middle_length = str_buffer_length(buffer);
  str_buffer_append_characters(buffer, "never read", 0);
  str_buffer_append_characters(buffer, "d\0", 2);
  str_buffer_append(buffer, "");
  str_buffer_append_characters(buffer, "\0e", 2);
  size_t length = str_buffer_length(buffer);
  char *text = str_buffer_finish(&buffer);
  size_t failure_count = unit_test_report("str_buffer_length()", "it counts each character, also a zero byte, and none for a length of 0", first_length == 0 && middle_length == 4 && length == 8);

  // The closing zero byte is the ninth one of both.
  bool is_same = text != NULL && memcmp(text, expected, sizeof(expected)) == 0;
  failure_count += unit_test_report("str_buffer_append_characters()", "zero bytes among the characters are copied like any other, and one closes the text", is_same);
  allocator_free(text);
  return failure_count;
}

/**
 * Check characters that stand in a block of exactly their size, without a closing zero byte. The
 * memory checks that run the tests see a read behind it.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_characters_in_block(void) {
  char *block = allocator_allocate(3, sizeof(*block));
  if (block == NULL) {
    return unit_test_report("str_buffer_append_characters()", "there is memory for a block of three bytes", false);
  }
  memcpy(block, "xyz", 3);
  struct str_buffer *buffer = str_buffer_create(1);
  str_buffer_append_characters(buffer, block, 3);
  str_buffer_append_characters(buffer, block, 2);
  allocator_free(block);
  return check_finished_text("characters without a closing zero byte, twice", buffer, "xyzxy");
}

/**
 * Check the characters that a buffer can't take, and what it tells about its length then.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_characters(void) {
  // It may not crash, and nothing is read.
  str_buffer_append_characters(NULL, "a", 1);
  size_t length = str_buffer_length(NULL);
  size_t failure_count = unit_test_report("str_buffer_length()", "no buffer has no characters", length == 0);
  struct str_buffer *buffer = str_buffer_create(8);
  str_buffer_append_characters(buffer, NULL, 0);
  failure_count += check_finished_text("there is no text when no characters at all are a piece", buffer, NULL);

  // No block has so many bytes, so the piece is a hole before one of them is read. With the three
  // characters before it and the closing zero byte, the last one is exactly SIZE_MAX bytes. A
  // shorter piece would ask the system for its block, and the memory checks end such a program.
  static const size_t lengths[] = {SIZE_MAX, SIZE_MAX - 3, SIZE_MAX - 4};
  for (size_t i = 0; i < sizeof(lengths) / sizeof(lengths[0]); i++) {
    buffer = str_buffer_create(8);
    str_buffer_append(buffer, "old");
    str_buffer_append_characters(buffer, "a", lengths[i]);
    str_buffer_append(buffer, "new");
    length = str_buffer_length(buffer);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "behind a piece of %zu characters, the length is still the one before it", lengths[i]);
    failure_count += unit_test_report("str_buffer_length()", name, length == 3);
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
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_largest_capacities(void) {
  static const struct refused_room cases[] = {
    {"room for SIZE_MAX characters, without a size for the closing zero byte, is refused", SIZE_MAX},
    {"room that is too large for a block is refused", SIZE_MAX - 1},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct str_buffer *buffer = str_buffer_create(cases[i].capacity);
    failure_count += unit_test_report("str_buffer_create()", cases[i].name, buffer == NULL);
    str_buffer_destroy(&buffer);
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
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_failed_request(size_t request) {
  struct allocator_counter *counter = allocator_counter_of_program();
  allocator_counter_fail_once(counter, request);
  struct str_buffer *buffer = str_buffer_create(0);
  append_sentence(buffer);
  allocator_counter_fail_none(counter);

  // There is memory again, and the hole stays.
  str_buffer_append(buffer, " And more.");
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "there is no text after request %zu failed", request);
  return check_finished_text(name, buffer, NULL);
}

/**
 * Check every request of a sentence. It has one for the buffer, one for its first room,
 * and one for each time when the room gets larger.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_failed_requests(void) {
  const struct allocator_counter *counter = allocator_counter_of_program();
  size_t earlier_count = allocator_counter_calls(counter);
  struct str_buffer *buffer = str_buffer_create(0);
  append_sentence(buffer);
  str_buffer_destroy(&buffer);
  size_t request_count = allocator_counter_calls(counter) - earlier_count;
  size_t failure_count = unit_test_report("str_buffer_append()", "a sentence needs more than one larger room", request_count > 3);
  for (size_t i = 1; i <= request_count; i++) {
    failure_count += check_failed_request(i);
  }
  return failure_count;
}

/**
 * Check that many small pieces need few blocks.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_growth(void) {
  const struct allocator_counter *counter = allocator_counter_of_program();
  size_t earlier_count = allocator_counter_calls(counter);
  struct str_buffer *buffer = str_buffer_create(0);
  for (int i = 0; i < SMALL_PIECE_COUNT; i++) {
    str_buffer_append(buffer, "x");
  }
  size_t request_count = allocator_counter_calls(counter) - earlier_count;
  char *text = str_buffer_finish(&buffer);
  size_t length = (text != NULL) ? strlen(text) : 0;
  allocator_free(text);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%d pieces of one character ask for memory %d times at most (%zu)", SMALL_PIECE_COUNT, MOST_REQUESTS, request_count);
  size_t failure_count = unit_test_report("str_buffer_append()", name, request_count <= MOST_REQUESTS);
  failure_count += unit_test_report("str_buffer_append()", "all of them are in the text", length == SMALL_PIECE_COUNT);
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
 * @param struct str_buffer *buffer
 *   The buffer.
 * @param struct expected_text *expected
 *   The expected text so far.
 */
static void append_random_piece(struct prng *prng, struct str_buffer *buffer, struct expected_text *expected) {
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
    str_buffer_append_characters(buffer, piece, length);
  } else {
    str_buffer_append(buffer, piece);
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
  struct str_buffer *buffer = str_buffer_create(capacity);
  for (uint64_t i = 0; i < piece_count; i++) {
    append_random_piece(prng, buffer, &expected);
  }
  size_t length = str_buffer_length(buffer);
  char *text = str_buffer_finish(&buffer);
  bool is_right = text != NULL && length == expected.length && memcmp(text, expected.text, length + 1) == 0;
  allocator_free(text);
  return is_right;
}

/**
 * Check random texts of random pieces.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_random_texts(void) {
  struct prng prng = prng_start(RANDOM_SEED);
  int wrong_count = 0;
  for (int i = 0; i < RANDOM_TEXT_COUNT; i++) {
    if (!is_random_text_right(&prng)) {
      wrong_count++;
    }
  }
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%d random texts are the sum of their pieces (%d are not)", RANDOM_TEXT_COUNT, wrong_count);
  return unit_test_report("str_buffer_append()", name, wrong_count == 0);
}

/** {@inheritdoc} */
size_t run_buffer_unit_tests(void) {
  size_t failure_count = check_capacities();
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
  return failure_count;
}
