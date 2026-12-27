/**
 * @file buffer_unit_tests.c
 * @brief The tests of the buffer, which builds a text.
 */

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <prng.h>
#include <test.h>
#include "../include/strutils.h"
#include "buffer_unit_tests.h"
#include "test_memory.h"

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
 * Room for the text of a random round: each piece can have two quotes.
 */
#define RANDOM_TEXT_SIZE (RANDOM_PIECE_COUNT * (RANDOM_PIECE_LENGTH + 2) + 1)

/**
 * The start of the random numbers. It draws the same texts in every run.
 */
#define RANDOM_SEED 1

/**
 * The text of append_sentence(). It has a piece of each kind.
 */
#define SENTENCE "The \"price\" is -12.5!"

/**
 * The text that a random round has to give.
 */
struct expected_text {

  /**
   * The text, with its closing NUL.
   *
   * @var char text[RANDOM_TEXT_SIZE].
   */
  char text[RANDOM_TEXT_SIZE];

  /**
   * Its length, without the closing NUL.
   *
   * @var size_t length.
   */
  size_t length;
};

/**
 * Compare the text of a buffer with the one that is expected, and free it.
 *
 * @param const char *name
 *   Which check it is.
 * @param struct st_buffer *buffer
 *   The buffer. It is empty then.
 * @param const char *expected
 *   The text; NULL when there must be none.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_taken_text(const char *name, struct st_buffer *buffer, const char *expected) {
  char *text = st_buffer_take_text(buffer);
  int failures = unit_test_text(name, text, expected);
  allocator_free(text);
  return failures;
}

/**
 * Append a sentence with a piece of each kind.
 *
 * @param struct st_buffer *buffer
 *   The buffer.
 *
 * @return int
 *   The number of pieces that were refused.
 */
static int append_sentence(struct st_buffer *buffer) {
  int refused_count = st_buffer_append(buffer, "The ");
  refused_count += st_buffer_append_quoted(buffer, "price");
  refused_count += st_buffer_append(buffer, " is ");
  refused_count += st_buffer_append_double(buffer, -12.5);
  refused_count += st_buffer_append(buffer, "!");
  return refused_count;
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
  int failures = 0;
  for (size_t i = 0; i < sizeof(capacities) / sizeof(capacities[0]); i++) {
    struct st_buffer *buffer = st_buffer_create(capacities[i]);
    int refused_count = append_sentence(buffer);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "with room for %zu characters, no piece is refused (%d)", capacities[i], refused_count);
    failures += unit_test_report("st_buffer_append()", refused_count == 0, name);
    (void)snprintf(name, sizeof(name), "a sentence, with room for %zu characters at first", capacities[i]);
    failures += check_taken_text(name, buffer, SENTENCE);
    st_buffer_destroy(buffer);
  }
  return failures;
}

/**
 * Check that room which is large enough needs no second block.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_exact_room(void) {
  struct allocator_counter *counter = test_memory_counter();
  size_t length = strlen(SENTENCE);
  struct st_buffer *buffer = st_buffer_create(length);
  size_t earlier_count = allocator_counter_calls(counter);
  int refused_count = append_sentence(buffer);
  size_t call_count = allocator_counter_calls(counter) - earlier_count;
  st_buffer_destroy(buffer);
  return unit_test_report("st_buffer_create()", refused_count == 0 && call_count == 0, "a text of the length that was asked for needs no other block");
}

/**
 * Check texts between quotes.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_quoted_texts(void) {
  static const char *const texts[] = {"", "a", "say \"hi\"", "a\\b\n"};
  static const char *const quoted_texts[] = {"\"\"", "\"a\"", "\"say \"hi\"\"", "\"a\\b\n\""};
  struct st_buffer *buffer = st_buffer_create(0);
  int failures = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    int status = st_buffer_append_quoted(buffer, texts[i]);
    failures += unit_test_report("st_buffer_append_quoted()", status == 0, "a text gets its quotes");
    failures += check_taken_text("a text between quotes", buffer, quoted_texts[i]);
  }
  st_buffer_destroy(buffer);
  return failures;
}

/**
 * Check numbers, up to the one with the longest text.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_numbers(void) {
  const double values[] = {0.0, 0.1, -2.25, 1e22, -DBL_TRUE_MIN, -DBL_MAX, INFINITY, NAN};
  struct st_buffer *buffer = st_buffer_create(0);
  int failures = 0;
  for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
    char expected[ST_DOUBLE_TEXT_SIZE] = "";
    (void)st_write_double(values[i], expected, sizeof(expected));
    int status = st_buffer_append_double(buffer, values[i]);
    failures += unit_test_report("st_buffer_append_double()", status == 0, "a number is appended");
    failures += check_taken_text("a number as st_write_double() writes it", buffer, expected);
  }
  st_buffer_destroy(buffer);
  return failures;
}

/**
 * Check what is in a buffer that nobody appended to, and in one whose text was taken.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_empty_buffers(void) {
  struct st_buffer *buffer = st_buffer_create(8);
  int failures = check_taken_text("the text of a new buffer", buffer, "");
  failures += check_taken_text("the text of a buffer whose text was taken", buffer, "");
  (void)append_sentence(buffer);
  failures += check_taken_text("the first sentence", buffer, SENTENCE);
  (void)append_sentence(buffer);
  failures += check_taken_text("the second sentence of the same buffer", buffer, SENTENCE);
  st_buffer_destroy(buffer);
  // A buffer can be freed with its text in it. The counter would see a lost block.
  buffer = st_buffer_create(8);
  (void)append_sentence(buffer);
  st_buffer_destroy(buffer);
  return failures;
}

/**
 * Check what is refused without a buffer or without a text.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_missing_arguments(void) {
  // It may not crash.
  st_buffer_destroy(NULL);
  int refused_count = append_sentence(NULL);
  int failures = unit_test_report("st_buffer_append()", refused_count == 5, "each piece is refused without a buffer");
  failures += check_taken_text("the text without a buffer", NULL, NULL);
  struct st_buffer *buffer = st_buffer_create(8);
  refused_count = st_buffer_append(buffer, NULL) + st_buffer_append(buffer, "a");
  failures += unit_test_report("st_buffer_append()", refused_count == 2, "a missing text is refused, and the next one too");
  failures += check_taken_text("the text with a missing piece", buffer, NULL);
  st_buffer_destroy(buffer);
  buffer = st_buffer_create(8);
  refused_count = st_buffer_append_quoted(buffer, NULL) + st_buffer_append_quoted(buffer, "a");
  failures += unit_test_report("st_buffer_append_quoted()", refused_count == 2, "a missing text is refused, and the next one too");
  failures += check_taken_text("the text with a missing quoted piece", buffer, NULL);
  st_buffer_destroy(buffer);
  return failures;
}

/**
 * Check that a buffer with more room than there is memory for is refused.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_largest_capacities(void) {
  // One wraps around with the closing NUL, and the other one is too large for a block.
  const size_t capacities[] = {SIZE_MAX, SIZE_MAX - 1};
  int failures = 0;
  for (size_t i = 0; i < sizeof(capacities) / sizeof(capacities[0]); i++) {
    struct st_buffer *buffer = st_buffer_create(capacities[i]);
    failures += unit_test_report("st_buffer_create()", buffer == NULL, "room that no block can have is refused");
    st_buffer_destroy(buffer);
  }
  return failures;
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
  struct allocator_counter *counter = test_memory_counter();
  allocator_counter_fail_once(counter, request);
  struct st_buffer *buffer = st_buffer_create(0);
  int refused_count = append_sentence(buffer);
  int last_status = st_buffer_append(buffer, "");
  allocator_counter_fail_none(counter);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "after request %zu failed, each later piece is refused (%d pieces)", request, refused_count);
  int failures = unit_test_report("st_buffer_append()", refused_count > 0 && last_status == 1, name);
  (void)snprintf(name, sizeof(name), "the text after request %zu failed", request);
  failures += check_taken_text(name, buffer, NULL);
  st_buffer_destroy(buffer);
  return failures;
}

/**
 * Check every request of a sentence. It has one for the buffer, one for its first room,
 * and one for each time when the room gets larger.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_failed_requests(void) {
  struct allocator_counter *counter = test_memory_counter();
  size_t earlier_count = allocator_counter_calls(counter);
  struct st_buffer *buffer = st_buffer_create(0);
  (void)append_sentence(buffer);
  st_buffer_destroy(buffer);
  size_t request_count = allocator_counter_calls(counter) - earlier_count;
  int failures = unit_test_report("st_buffer_append()", request_count > 3, "a sentence needs more than one larger room");
  for (size_t i = 1; i <= request_count; i++) {
    failures += check_failed_request(i);
  }
  return failures;
}

/**
 * Check that many small pieces need few blocks.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_growth(void) {
  struct allocator_counter *counter = test_memory_counter();
  size_t earlier_count = allocator_counter_calls(counter);
  struct st_buffer *buffer = st_buffer_create(0);
  int refused_count = 0;
  for (int i = 0; i < SMALL_PIECE_COUNT; i++) {
    refused_count += st_buffer_append(buffer, "x");
  }
  size_t request_count = allocator_counter_calls(counter) - earlier_count;
  char *text = st_buffer_take_text(buffer);
  size_t length = (text != NULL) ? strlen(text) : 0;
  allocator_free(text);
  st_buffer_destroy(buffer);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%d pieces of one character ask for memory %d times at most (%zu)", SMALL_PIECE_COUNT, MOST_REQUESTS, request_count);
  int failures = unit_test_report("st_buffer_append()", request_count <= MOST_REQUESTS, name);
  failures += unit_test_report("st_buffer_append()", refused_count == 0 && length == SMALL_PIECE_COUNT, "all of them are in the text");
  return failures;
}

/**
 * Add a piece to the expected text.
 *
 * @param struct expected_text *expected
 *   The text. It has room for every piece of a round.
 * @param const char *piece
 *   The piece.
 */
static void expect(struct expected_text *expected, const char *piece) {
  size_t length = strlen(piece);
  memcpy(&expected->text[expected->length], piece, length + 1);
  expected->length += length;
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
 *
 * @return int
 *   What the append gives.
 */
static int append_random_piece(struct prng *prng, struct st_buffer *buffer, struct expected_text *expected) {
  char piece[RANDOM_PIECE_LENGTH + 1];
  size_t length = (size_t)prng_next_below(prng, sizeof(piece));
  for (size_t i = 0; i < length; i++) {
    // Every character but the NUL.
    piece[i] = (char)(1 + prng_next_below(prng, UINT8_MAX));
  }
  piece[length] = '\0';
  int is_quoted = (int)prng_next_below(prng, 2);
  const char *quote = (is_quoted != 0) ? "\"" : "";
  expect(expected, quote);
  expect(expected, piece);
  expect(expected, quote);
  return (is_quoted != 0) ? st_buffer_append_quoted(buffer, piece) : st_buffer_append(buffer, piece);
}

/**
 * Build one random text in a buffer, and tell whether it is right.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return int
 *   1 when it is right; otherwise 0.
 */
static int is_random_text_right(struct prng *prng) {
  struct expected_text expected = {.length = 0};
  size_t capacity = (size_t)prng_next_below(prng, RANDOM_TEXT_SIZE);
  uint64_t piece_count = prng_next_below(prng, RANDOM_PIECE_COUNT + 1);
  struct st_buffer *buffer = st_buffer_create(capacity);
  int refused_count = 0;
  for (uint64_t i = 0; i < piece_count; i++) {
    refused_count += append_random_piece(prng, buffer, &expected);
  }
  char *text = st_buffer_take_text(buffer);
  st_buffer_destroy(buffer);
  int is_right = refused_count == 0 && text != NULL && strcmp(text, expected.text) == 0;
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
  int failures = check_capacities();
  failures += check_exact_room();
  failures += check_quoted_texts();
  failures += check_numbers();
  failures += check_empty_buffers();
  failures += check_missing_arguments();
  failures += check_largest_capacities();
  failures += check_failed_requests();
  failures += check_growth();
  failures += check_random_texts();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
