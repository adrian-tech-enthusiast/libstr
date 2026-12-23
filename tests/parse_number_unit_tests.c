#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/strutils.h"
#include "parse_number_unit_tests.h"

/**
 * The value that stands in the caller's variable before each call. A refused
 * text must leave it there.
 */
#define UNTOUCHED_SIZE 4711
#define UNTOUCHED_DOUBLE 4711.25

/**
 * The room for a number as a text.
 */
#define NUMBER_TEXT_SIZE 64

/**
 * The number of random texts, and the length of the longest one.
 */
#define RANDOM_TEXT_COUNT 100000
#define RANDOM_TEXT_MAX_LENGTH 8

/**
 * Parses the first characters of a text as a size, and checks the result.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param const size_t length
 *   The number of characters to parse.
 * @param const int expected_status
 *   The status that st_parse_size() must return.
 * @param const size_t expected_value
 *   The value that it must write when the status is 0.
 *
 * @return int
 *   EXIT_SUCCESS if both are as expected, otherwise EXIT_FAILURE.
 */
static int check_size(const char *text, const size_t length, const int expected_status, const size_t expected_value) {
  size_t value = UNTOUCHED_SIZE;
  const int status = st_parse_size(text, length, &value);
  const size_t wanted_value = (expected_status == 0) ? expected_value : UNTOUCHED_SIZE;
  // The text may have no closing NUL, so print its characters by their number.
  const int shown_length = (text != NULL) ? (int)length : 0;
  const char *shown_text = (text != NULL) ? text : "";
  if (status != expected_status || value != wanted_value) {
    printf("[Failed] st_parse_size(\"%.*s\", %zu) returned %d with %zu, expected %d with %zu.\n", shown_length, shown_text, length, status, value, expected_status, wanted_value);
    return EXIT_FAILURE;
  }
  printf("[Passed] st_parse_size(\"%.*s\", %zu) returned %d with %zu.\n", shown_length, shown_text, length, status, value);
  return EXIT_SUCCESS;
}

/**
 * Checks sizes that are right, and texts that are no size.
 *
 * @return int
 *   EXIT_SUCCESS if every case is as expected, otherwise EXIT_FAILURE.
 */
static int check_size_texts(void) {
  const char *texts[] = {"0", "7", "10", "007", "0000000000000000000000000000000000000042", "123,456", "123"};
  const size_t lengths[] = {1, 1, 2, 3, 40, 3, 2};
  const size_t values[] = {0, 7, 10, 7, 42, 123, 12};
  const size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int exit_status = EXIT_SUCCESS;
  for (size_t i = 0; i < text_count; ++i) {
    if (check_size(texts[i], lengths[i], 0, values[i]) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  // No characters at all, and no text.
  if (check_size("5", 0, 1, 0) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_size(NULL, 1, 1, 0) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (st_parse_size("5", 1, NULL) != 1) {
    printf("[Failed] st_parse_size() without a place for the value must return 1.\n");
    exit_status = EXIT_FAILURE;
  }
  return exit_status;
}

/**
 * Checks the largest size, and the sizes that are too large.
 *
 * @return int
 *   EXIT_SUCCESS if every case is as expected, otherwise EXIT_FAILURE.
 */
static int check_size_limits(void) {
  char text[NUMBER_TEXT_SIZE];
  int exit_status = EXIT_SUCCESS;
  // The largest size.
  const size_t length = (size_t)snprintf(text, sizeof(text), "%zu", SIZE_MAX);
  if (check_size(text, length, 0, SIZE_MAX) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // The largest size with one more digit: about ten times as much.
  text[length] = '0';
  if (check_size(text, length + 1, 1, 0) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // One more than the largest size. Every SIZE_MAX of 16, 32 or 64 bits ends in
  // a 5.
  text[length - 1]++;
  if (check_size(text, length, 1, 0) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // A number far beyond it.
  memset(text, '9', sizeof(text));
  if (check_size(text, sizeof(text), 1, 0) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  return exit_status;
}

/**
 * Checks that a wrong character is refused at each place of a number, and alone.
 *
 * @return int
 *   EXIT_SUCCESS if every text is refused, otherwise EXIT_FAILURE.
 */
static int check_size_wrong_characters(void) {
  // The last two are the neighbours of the digits.
  const char wrong_characters[] = {' ', '\t', '+', '-', '.', ',', 'a', 'x', '\0', '\xc3', '/', ':'};
  const size_t wrong_count = sizeof(wrong_characters);
  const size_t digit_count = 5;
  for (size_t place = 0; place < digit_count; ++place) {
    for (size_t i = 0; i < wrong_count; ++i) {
      char text[] = "12345";
      text[place] = wrong_characters[i];
      size_t value = UNTOUCHED_SIZE;
      if (st_parse_size(text, digit_count, &value) != 1 || value != UNTOUCHED_SIZE) {
        printf("[Failed] st_parse_size() took the character %d at place %zu of 5.\n", wrong_characters[i], place);
        return EXIT_FAILURE;
      }
    }
  }
  // Alone, no other digit can make the text wrong.
  for (size_t i = 0; i < wrong_count; ++i) {
    size_t value = UNTOUCHED_SIZE;
    if (st_parse_size(&wrong_characters[i], 1, &value) != 1 || value != UNTOUCHED_SIZE) {
      printf("[Failed] st_parse_size() took the character %d alone.\n", wrong_characters[i]);
      return EXIT_FAILURE;
    }
  }
  printf("[Passed] st_parse_size() refuses each of %zu wrong characters, at each of 5 places and alone.\n", wrong_count);
  return EXIT_SUCCESS;
}

/**
 * Checks that st_parse_size() reads no character after the given length.
 *
 * The digits fill a block of their own, so the memory checks that run the tests
 * see a read after them.
 *
 * @return int
 *   EXIT_SUCCESS if the size is as expected, otherwise EXIT_FAILURE.
 */
static int check_size_without_closing_nul(void) {
  const size_t length = 3;
  char *digits = allocator_allocate(length, sizeof(char));
  if (digits == NULL) {
    printf("[Failed] The block for the digits could not be allocated.\n");
    return EXIT_FAILURE;
  }
  memcpy(digits, "987", length);
  const int exit_status = check_size(digits, length, 0, 987);
  allocator_free(digits);
  return exit_status;
}

/**
 * Compares two numbers bit by bit, so 0.0 and -0.0 are different.
 *
 * @param const double first
 *   The first number.
 * @param const double second
 *   The second number.
 *
 * @return int
 *   1 when they are the same, otherwise 0.
 */
static int is_same_double(const double first, const double second) {
  return memcmp(&first, &second, sizeof(double)) == 0;
}

/**
 * Parses a text as a decimal number, and checks the result.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param const int expected_status
 *   The status that st_parse_double() must return.
 * @param const double expected_value
 *   The value that it must write when the status is 0.
 *
 * @return int
 *   EXIT_SUCCESS if both are as expected, otherwise EXIT_FAILURE.
 */
static int check_double(const char *text, const int expected_status, const double expected_value) {
  double value = UNTOUCHED_DOUBLE;
  const int status = st_parse_double(text, &value);
  const double wanted_value = (expected_status == 0) ? expected_value : UNTOUCHED_DOUBLE;
  const char *shown_text = (text != NULL) ? text : "(no text)";
  if (status != expected_status || is_same_double(value, wanted_value) == 0) {
    printf("[Failed] st_parse_double(\"%s\") returned %d with %.17g, expected %d with %.17g.\n", shown_text, status, value, expected_status, wanted_value);
    return EXIT_FAILURE;
  }
  printf("[Passed] st_parse_double(\"%s\") returned %d with %.17g.\n", shown_text, status, value);
  return EXIT_SUCCESS;
}

/**
 * Checks texts that are one number.
 *
 * @return int
 *   EXIT_SUCCESS if every value is as expected, otherwise EXIT_FAILURE.
 */
static int check_double_numbers(void) {
  const char *texts[] = {
    "0", "-0", "7", "+7", "-7", "0012", "1.5", "-1.5", "1.", ".5", "-.5",
    "1e3", "1E3", "1e+3", "1e-3", "1.5e2", "1.e2", ".5e1", "1e0003", "0.1",
    "1.7976931348623157e308", "2.2250738585072014e-308", "5e-324",
    // Too small for a double, and a 0 with a large exponent.
    "1e-999", "-1e-999", "0e999"
  };
  const double values[] = {
    0.0, -0.0, 7.0, 7.0, -7.0, 12.0, 1.5, -1.5, 1.0, 0.5, -0.5,
    1000.0, 1000.0, 1000.0, 0.001, 150.0, 100.0, 5.0, 1000.0, 0.1,
    DBL_MAX, DBL_MIN, DBL_TRUE_MIN,
    0.0, -0.0, 0.0
  };
  const size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int exit_status = EXIT_SUCCESS;
  for (size_t i = 0; i < text_count; ++i) {
    if (check_double(texts[i], 0, values[i]) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  return exit_status;
}

/**
 * Checks texts that are no number, or one that is too large.
 *
 * @return int
 *   EXIT_SUCCESS if every text is refused, otherwise EXIT_FAILURE.
 */
static int check_double_refused_texts(void) {
  const char *texts[] = {
    NULL, "", " ", ".", "-", "+", "-.", "e5", ".e5", "--1", "+-1",
    // Something around the number.
    " 1", "\t1", "\n1", "1 ", "1\n", "1a", "1-", "(1)", "$1",
    // Two points, a comma, and a cut exponent.
    "1..2", "1.2.3", "1,5", "1,000.5", "1e", "1e+", "1e-", "1e5.", "1e5.5", "1e5e5", "1e 5", "1f",
    // What strtod() reads too: hexadecimal numbers and names.
    "0x10", "0x1p3", "0x", "inf", "-inf", "INF", "infinity", "nan", "-nan", "NAN(1)",
    // Too large for a double.
    "1e999", "-1e999", "1.8e308"
  };
  const size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int exit_status = EXIT_SUCCESS;
  for (size_t i = 0; i < text_count; ++i) {
    if (check_double(texts[i], 1, 0.0) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  if (st_parse_double("1", NULL) != 1) {
    printf("[Failed] st_parse_double() without a place for the value must return 1.\n");
    exit_status = EXIT_FAILURE;
  }
  return exit_status;
}

/**
 * The states of the second check: what of a number was read so far.
 */
enum number_state {
  STATE_START,
  STATE_SIGN,
  STATE_DIGITS,
  STATE_POINT_FIRST,
  STATE_DECIMALS,
  STATE_EXPONENT,
  STATE_EXPONENT_SIGN,
  STATE_EXPONENT_DIGITS,
  STATE_REFUSED,
  STATE_COUNT
};

/**
 * The kinds of characters that the second check tells apart.
 */
enum character_kind {
  KIND_DIGIT,
  KIND_SIGN,
  KIND_POINT,
  KIND_EXPONENT,
  KIND_OTHER,
  KIND_COUNT
};

/**
 * Names the kind of a character.
 *
 * @param const char character
 *   The character.
 *
 * @return enum character_kind
 *   Its kind.
 */
static enum character_kind kind_of(const char character) {
  if (character >= '0' && character <= '9') {
    return KIND_DIGIT;
  }
  if (character == '+' || character == '-') {
    return KIND_SIGN;
  }
  if (character == '.') {
    return KIND_POINT;
  }
  if (character == 'e' || character == 'E') {
    return KIND_EXPONENT;
  }
  return KIND_OTHER;
}

/**
 * Checks the form of a number a second time, in another way than the library:
 * with a table that says for each state where each kind of character leads.
 *
 * @param const char *text
 *   The text to check.
 *
 * @return int
 *   1 when the whole text is one number, otherwise 0.
 */
static int is_number_by_table(const char *text) {
  // The columns: a digit, a sign, a point, an exponent, any other character.
  static const enum number_state next_states[STATE_COUNT][KIND_COUNT] = {
    [STATE_START] = {STATE_DIGITS, STATE_SIGN, STATE_POINT_FIRST, STATE_REFUSED, STATE_REFUSED},
    [STATE_SIGN] = {STATE_DIGITS, STATE_REFUSED, STATE_POINT_FIRST, STATE_REFUSED, STATE_REFUSED},
    [STATE_DIGITS] = {STATE_DIGITS, STATE_REFUSED, STATE_DECIMALS, STATE_EXPONENT, STATE_REFUSED},
    [STATE_POINT_FIRST] = {STATE_DECIMALS, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED},
    [STATE_DECIMALS] = {STATE_DECIMALS, STATE_REFUSED, STATE_REFUSED, STATE_EXPONENT, STATE_REFUSED},
    [STATE_EXPONENT] = {STATE_EXPONENT_DIGITS, STATE_EXPONENT_SIGN, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED},
    [STATE_EXPONENT_SIGN] = {STATE_EXPONENT_DIGITS, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED},
    [STATE_EXPONENT_DIGITS] = {STATE_EXPONENT_DIGITS, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED},
    [STATE_REFUSED] = {STATE_REFUSED, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED, STATE_REFUSED}
  };
  enum number_state state = STATE_START;
  for (size_t i = 0; text[i] != '\0'; ++i) {
    const enum character_kind kind = kind_of(text[i]);
    state = next_states[state][kind];
  }
  return state == STATE_DIGITS || state == STATE_DECIMALS || state == STATE_EXPONENT_DIGITS;
}

/**
 * Draws the next number of the xorshift64 generator.
 *
 * @param uint64_t *state
 *   The state of the generator, never 0.
 * @param const size_t limit
 *   The number to stay below, greater than 0.
 *
 * @return size_t
 *   A number from 0 to limit - 1.
 */
static size_t draw_below(uint64_t *state, const size_t limit) {
  *state ^= *state << 13;
  *state ^= *state >> 7;
  *state ^= *state << 17;
  return (size_t)(*state % limit);
}

/**
 * Checks random texts of the characters that numbers are made of.
 *
 * st_parse_double() must accept exactly the texts that the second check
 * accepts and whose value is finite, and give the value of strtod().
 *
 * @return int
 *   EXIT_SUCCESS if every text is as expected, otherwise EXIT_FAILURE.
 */
static int check_random_doubles(void) {
  const char alphabet[] = "0123456789.-+eEx ";
  // A fixed seed draws the same texts in every run.
  uint64_t state = 0x9E3779B97F4A7C15ULL;
  size_t accepted_count = 0;
  for (size_t i = 0; i < RANDOM_TEXT_COUNT; ++i) {
    char text[RANDOM_TEXT_MAX_LENGTH + 1];
    const size_t length = draw_below(&state, RANDOM_TEXT_MAX_LENGTH + 1);
    for (size_t j = 0; j < length; ++j) {
      text[j] = alphabet[draw_below(&state, sizeof(alphabet) - 1)];
    }
    text[length] = '\0';
    const double expected_value = strtod(text, NULL);
    const int expected_status = (is_number_by_table(text) == 1 && isfinite(expected_value) != 0) ? 0 : 1;
    double value = UNTOUCHED_DOUBLE;
    const int status = st_parse_double(text, &value);
    const double wanted_value = (expected_status == 0) ? expected_value : UNTOUCHED_DOUBLE;
    if (status != expected_status || is_same_double(value, wanted_value) == 0) {
      printf("[Failed] st_parse_double(\"%s\"), a random text, returned %d with %.17g, expected %d with %.17g.\n", text, status, value, expected_status, wanted_value);
      return EXIT_FAILURE;
    }
    if (status == 0) {
      accepted_count++;
    }
  }
  // Without texts of both kinds, the comparison above says nothing.
  if (accepted_count == 0 || accepted_count == RANDOM_TEXT_COUNT) {
    printf("[Failed] %zu of %d random texts are numbers: the test needs both kinds.\n", accepted_count, RANDOM_TEXT_COUNT);
    return EXIT_FAILURE;
  }
  printf("[Passed] st_parse_double() and the second check agree on %d random texts, %zu of them numbers.\n", RANDOM_TEXT_COUNT, accepted_count);
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_parse_number_unit_tests(void) {
  printf("------------------- st_parse_size(x), st_parse_double(x) -------------------\n");
  // Every check runs, also after one that failed.
  int (*checks[])(void) = {
    check_size_texts,
    check_size_limits,
    check_size_wrong_characters,
    check_size_without_closing_nul,
    check_double_numbers,
    check_double_refused_texts,
    check_random_doubles
  };
  const size_t check_count = sizeof(checks) / sizeof(checks[0]);
  int exit_status = EXIT_SUCCESS;
  for (size_t i = 0; i < check_count; ++i) {
    if (checks[i]() == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  printf("\n");
  return exit_status;
}
