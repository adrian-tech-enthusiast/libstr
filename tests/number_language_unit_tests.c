#include <errno.h>
#include <float.h>
#include <locale.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/strutils.h"
#include "malloc_wrapper.h"
#include "number_language_unit_tests.h"

/**
 * The value that stands in the caller's variable before each call. A refused
 * text must leave it there.
 */
#define UNTOUCHED_DOUBLE 4711.25

/**
 * The number of random values that are written and read back in each language.
 */
#define RANDOM_VALUE_COUNT 20000

/**
 * The number of digits in the long text of a number, more than any buffer on the
 * stack would hold.
 */
#define LONG_TEXT_DIGIT_COUNT 100000

/**
 * The room for the texts that a tokenizer collects.
 */
#define TOKENIZER_SIZE 64

/**
 * The decimal sign of Pashto and Persian, a character with two bytes in UTF-8.
 */
#define ARABIC_DECIMAL_SIGN "\xD9\xAB"

/**
 * Prints the result of one check.
 *
 * @param const int is_right
 *   1 when the check passed, otherwise 0.
 * @param const char *description
 *   What was checked.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int report(const int is_right, const char *description) {
  const char *language = setlocale(LC_ALL, NULL);
  printf("[%s] %s: %s\n", (is_right == 1) ? "Passed" : "Failed", language, description);
  return (is_right == 1) ? 0 : 1;
}

/**
 * Compares two values bit for bit, so that 0 and -0 differ.
 *
 * @param const double first
 *   The first value.
 * @param const double second
 *   The second value.
 *
 * @return int
 *   1 when both have the same bits, otherwise 0.
 */
static int has_same_bits(const double first, const double second) {
  return memcmp(&first, &second, sizeof(double)) == 0;
}

/**
 * Reads numbers with st_parse_double().
 *
 * @return int
 *   The number of failures.
 */
static int check_parse_double_numbers(void) {
  const char *texts[] = {"1.5", "-.5", "1.e2", "15", "+0.25", "-12.5e-3", "1.7976931348623157e308", "4.9406564584124654e-324", "-0.0"};
  const double values[] = {1.5, -0.5, 100.0, 15.0, 0.25, -0.0125, DBL_MAX, DBL_TRUE_MIN, -0.0};
  const size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    double value = UNTOUCHED_DOUBLE;
    const int status = st_parse_double(texts[i], &value);
    const int is_same = has_same_bits(value, values[i]);
    printf("  st_parse_double(\"%s\"): %d\n", texts[i], status);
    failure_count += report(status == 0 && is_same == 1, "a number with a point is read");
  }
  return failure_count;
}

/**
 * Gives st_parse_double() texts that are no number in any language.
 *
 * @return int
 *   The number of failures.
 */
static int check_parse_double_refusals(void) {
  const char *texts[] = {"", "1,5", ",5", "1.234,5", "1,234.5", "1.2.3", "1.5x", "1.5 ", ".", "1.5e999", "1" ARABIC_DECIMAL_SIGN "5"};
  const size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    double value = UNTOUCHED_DOUBLE;
    const int status = st_parse_double(texts[i], &value);
    const int is_untouched = has_same_bits(value, UNTOUCHED_DOUBLE);
    printf("  st_parse_double(\"%s\"): %d\n", texts[i], status);
    failure_count += report(status == 1 && is_untouched == 1, "a text that isn't one number is refused");
  }
  return failure_count;
}

/**
 * Reads numbers with st_stold().
 *
 * @return int
 *   The number of failures.
 */
static int check_stold_numbers(void) {
  const char *texts[] = {"1.5", "-.5", "1.e2", " 15", "0x1.8p1", "118.0472176809648", "1.5e999"};
  const long double values[] = {1.5L, -0.5L, 100.0L, 15.0L, 3.0L, 118.0472176809648L, 1.5e999L};
  const size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    errno = EDOM;
    const long double value = st_stold(texts[i]);
    const int error = errno;
    printf("  st_stold(\"%s\"): %.20Lg, errno %d\n", texts[i], value, error);
    failure_count += report(value == values[i] && error == 0, "a number with a point is read as a long double");
  }
  return failure_count;
}

/**
 * Gives st_stold() texts that are no number in any language.
 *
 * @return int
 *   The number of failures.
 */
static int check_stold_refusals(void) {
  const char *texts[] = {"", " ", "invalid", "1,5", ",5", "1.234,5", "1,234.5", "1.2.3", "1.5x", "1.5 ", "1" ARABIC_DECIMAL_SIGN "5", "1.5e99999", "1.5e99999,", "1.5e99999x"};
  const int errors[] = {EINVAL, EINVAL, EINVAL, EINVAL, EINVAL, EINVAL, EINVAL, EINVAL, EINVAL, EINVAL, EINVAL, ERANGE, EINVAL, EINVAL};
  const size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    errno = 0;
    const long double value = st_stold(texts[i]);
    const int error = errno;
    printf("  st_stold(\"%s\"): %.20Lg, errno %d\n", texts[i], value, error);
    failure_count += report(value == 0.0L && error == errors[i], "a text that isn't one number is refused with its reason");
  }
  return failure_count;
}

/**
 * Takes a number out of a longer text with st_extract_double().
 *
 * @return int
 *   The number of failures.
 */
static int check_extract_double(void) {
  char text[] = "2.25,7";
  struct string_tokenizer *tokenizer = st_create(text);
  if (tokenizer == NULL) {
    return report(0, "a tokenizer is created");
  }
  double *value = st_extract_double(tokenizer);
  const int is_right = (value != NULL && has_same_bits(*value, 2.25) == 1);
  const int failure_count = report(is_right, "st_extract_double() takes the number up to the comma");
  free(value);
  free(tokenizer);
  return failure_count;
}

/**
 * Reads a number with more digits than any buffer on the stack holds.
 *
 * The number is 1.000...01. The last digit is far too small to change the
 * nearest double, which is 1.
 *
 * @return int
 *   The number of failures.
 */
static int check_long_text(void) {
  char *text = malloc(LONG_TEXT_DIGIT_COUNT + 1);
  if (text == NULL) {
    return report(0, "the long text is created");
  }
  memset(text, '0', LONG_TEXT_DIGIT_COUNT);
  text[0] = '1';
  text[1] = '.';
  text[LONG_TEXT_DIGIT_COUNT - 1] = '1';
  text[LONG_TEXT_DIGIT_COUNT] = '\0';
  double value = UNTOUCHED_DOUBLE;
  const int status = st_parse_double(text, &value);
  const long double long_value = st_stold(text);
  free(text);
  const int is_one = has_same_bits(value, 1.0);
  return report(status == 0 && is_one == 1 && long_value == 1.0L, "a number with 100,000 characters is read");
}

/**
 * Writes numbers with st_write_double().
 *
 * @return int
 *   The number of failures.
 */
static int check_write_double(void) {
  const double values[] = {1.5, -0.1, 100.0, -0.0, 1e22, 1.5e300, -DBL_MAX, -DBL_TRUE_MIN, INFINITY, -INFINITY};
  const char *texts[] = {"1.5", "-0.10000000000000001", "100", "-0", "1e+22", "1.5000000000000001e+300", "-1.7976931348623157e+308", "-4.9406564584124654e-324", "inf", "-inf"};
  const size_t value_count = sizeof(values) / sizeof(values[0]);
  int failure_count = 0;
  for (size_t i = 0; i < value_count; i++) {
    char text[ST_DOUBLE_TEXT_SIZE] = "";
    const int status = st_write_double(values[i], text, sizeof(text));
    const int is_same = (strcmp(text, texts[i]) == 0);
    printf("  st_write_double(%s): %d, \"%s\"\n", texts[i], status, text);
    failure_count += report(status == 0 && is_same == 1, "a number is written with a point");
  }
  return failure_count;
}

/**
 * Gives st_write_double() a place that is just large enough, one that is a byte
 * too small, and none.
 *
 * @return int
 *   The number of failures.
 */
static int check_write_double_size(void) {
  // The text -1.5 needs 5 bytes with its closing NUL.
  char text[] = "########";
  int failure_count = 0;
  int status = st_write_double(-1.5, text, 4);
  int is_same = (strcmp(text, "########") == 0);
  failure_count += report(status == 1 && is_same == 1, "a place that is one byte too small is refused and left alone");
  status = st_write_double(-1.5, text, 0);
  is_same = (strcmp(text, "########") == 0);
  failure_count += report(status == 1 && is_same == 1, "a place without a byte is refused and left alone");
  status = st_write_double(-1.5, text, 5);
  is_same = (memcmp(text, "-1.5\0###", sizeof(text)) == 0);
  failure_count += report(status == 0 && is_same == 1, "a place that is just large enough is filled, and nothing behind it");
  status = st_write_double(-1.5, NULL, ST_DOUBLE_TEXT_SIZE);
  failure_count += report(status == 1, "no place for the text is refused");
  return failure_count;
}

/**
 * Appends a number to a tokenizer.
 *
 * @return int
 *   The number of failures.
 */
static int check_append_double(void) {
  struct string_tokenizer *tokenizer = st_create_empty(TOKENIZER_SIZE);
  if (tokenizer == NULL) {
    return report(0, "an empty tokenizer is created");
  }
  const double value = -2.25;
  const int status = st_append_double(tokenizer, &value);
  const int is_same = (strcmp(tokenizer->string, "-2.25") == 0);
  const int failure_count = report(status == 0 && is_same == 1, "st_append_double() writes a point");
  free(tokenizer->string);
  free(tokenizer);
  return failure_count;
}

/**
 * Writes long doubles with st_ldtos().
 *
 * @return int
 *   The number of failures.
 */
static int check_ldtos(void) {
  int failure_count = 0;
  char *text = st_ldtos(-1.5L);
  int is_same = (text != NULL && strcmp(text, "-1.5000000000000") == 0);
  failure_count += report(is_same, "st_ldtos() writes a point");
  free(text);
  // Valgrind computes a long double as a double, and gives printf() a wrong
  // number for infinity. Its job sets UNDER_VALGRIND.
  if (getenv("UNDER_VALGRIND") != NULL) {
    printf("  st_ldtos() of infinity: skipped under Valgrind, which gives printf() a wrong number\n");
  } else {
    text = st_ldtos(-(long double)INFINITY);
    is_same = (text != NULL && strcmp(text, "-inf") == 0);
    failure_count += report(is_same, "st_ldtos() writes infinity");
    free(text);
  }
  // The longest text: the sign, 4933 digits, the point and 13 decimals.
  text = st_ldtos(-LDBL_MAX);
  const size_t length = (text != NULL) ? strlen(text) : 0;
  is_same = (length == 4948 && strcmp(&text[4934], ".0000000000000") == 0);
  failure_count += report(is_same, "st_ldtos() writes the largest number to its end");
  free(text);
  return failure_count;
}

/**
 * Draws the next number of the xorshift64 generator.
 *
 * @param uint64_t *state
 *   The state of the generator, never 0.
 *
 * @return uint64_t
 *   A number with 64 random bits.
 */
static uint64_t draw_bits(uint64_t *state) {
  *state ^= *state << 13;
  *state ^= *state >> 7;
  *state ^= *state << 17;
  return *state;
}

/**
 * Writes random values and reads them back: the same bits must return.
 *
 * @return int
 *   The number of failures.
 */
static int check_random_values(void) {
  // A fixed seed draws the same values in every run and in every language.
  uint64_t state = 0x9E3779B97F4A7C15ULL;
  for (size_t i = 0; i < RANDOM_VALUE_COUNT; i++) {
    const uint64_t bits = draw_bits(&state);
    double value = 0.0;
    memcpy(&value, &bits, sizeof(value));
    // One in 2048 has the bits of infinity or of "not a number".
    if (isfinite(value) == 0) {
      continue;
    }
    char text[ST_DOUBLE_TEXT_SIZE] = "";
    double value_back = UNTOUCHED_DOUBLE;
    const int write_status = st_write_double(value, text, sizeof(text));
    const int read_status = st_parse_double(text, &value_back);
    if (write_status != 0 || read_status != 0 || has_same_bits(value, value_back) == 0) {
      printf("  value %zu with the bits %016llx became \"%s\"\n", i, (unsigned long long)bits, text);
      return report(0, "random values come back bit for bit");
    }
  }
  return report(1, "random values come back bit for bit");
}

/**
 * Lets each allocation of the reading functions fail in turn.
 *
 * Where the decimal sign is a point, they read the text as it is and allocate
 * nothing. Elsewhere each of them needs one copy. Only a build with the wrapper
 * around malloc() can make it fail; see malloc_wrapper.h.
 *
 * @param const int has_point
 *   1 when the decimal sign of the language is a point, otherwise 0.
 *
 * @return int
 *   The number of failures.
 */
static int check_failed_allocation(const int has_point) {
  int failure_count = 0;
#ifdef LIBSTR_TEST_MALLOC_WRAPPER
  double value = UNTOUCHED_DOUBLE;
  malloc_wrapper_reset();
  malloc_wrapper_fail_call_number(1);
  const int status = st_parse_double("1.5", &value);
  const int double_call_count = malloc_wrapper_call_count();
  malloc_wrapper_reset();
  malloc_wrapper_fail_call_number(1);
  const long double long_value = st_stold("1.5");
  const int error = errno;
  const int long_double_call_count = malloc_wrapper_call_count();
  malloc_wrapper_reset();
  const int expected_call_count = (has_point == 1) ? 0 : 1;
  failure_count += report(double_call_count == expected_call_count && long_double_call_count == expected_call_count, "only a language with another sign needs memory");
  if (has_point == 0) {
    const int is_untouched = has_same_bits(value, UNTOUCHED_DOUBLE);
    failure_count += report(status == 1 && is_untouched == 1, "st_parse_double() without memory returns 1");
    failure_count += report(long_value == 0.0L && error == ENOMEM, "st_stold() without memory says so");
  }
#else
  (void)has_point;
#endif
  return failure_count;
}

/**
 * Runs every check in the language that the program has now.
 *
 * @param const int has_point
 *   1 when the decimal sign of the language is a point, otherwise 0.
 *
 * @return int
 *   The number of failures.
 */
static int check_language(const int has_point) {
  int (*checks[])(void) = {
    check_parse_double_numbers,
    check_parse_double_refusals,
    check_stold_numbers,
    check_stold_refusals,
    check_extract_double,
    check_long_text,
    check_write_double,
    check_write_double_size,
    check_append_double,
    check_ldtos,
    check_random_values
  };
  const size_t check_count = sizeof(checks) / sizeof(checks[0]);
  int failure_count = 0;
  for (size_t i = 0; i < check_count; i++) {
    failure_count += checks[i]();
  }
  failure_count += check_failed_allocation(has_point);
  return failure_count;
}

/** {@inheritdoc} */
int run_number_language_unit_tests(void) {
  printf("------------------- numbers in every language -------------------\n");
  const char *languages[] = {"C", "es_ES.utf8", "de_DE.utf8", "ps_AF.utf8"};
  // How printf() writes 0.5 in each language.
  const char *halves[] = {"0.5", "0,5", "0,5", "0" ARABIC_DECIMAL_SIGN "5"};
  const size_t language_count = sizeof(languages) / sizeof(languages[0]);
  int failure_count = 0;
  for (size_t i = 0; i < language_count; i++) {
    if (setlocale(LC_ALL, languages[i]) == NULL) {
      printf("[Skipped] This machine doesn't have the language %s.\n", languages[i]);
      continue;
    }
    // With another sign than the expected one, a language would prove nothing.
    char sample[TOKENIZER_SIZE];
    (void)snprintf(sample, sizeof(sample), "%.1f", 0.5);
    const int is_expected = (strcmp(sample, halves[i]) == 0);
    failure_count += report(is_expected, "the language has the decimal sign that this test needs");
    const int has_point = (strcmp(halves[i], "0.5") == 0);
    failure_count += check_language(has_point);
  }
  // A program starts in this language, and the tests after this one need it.
  (void)setlocale(LC_ALL, "C");
  printf("\n");
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
