/**
 * @file number_language_unit_tests.c
 * @brief The tests of numbers in a text, in several languages.
 */

#include <errno.h>
#include <float.h>
#include <inttypes.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <prng.h>
#include <test.h>
#include "../include/strutils.h"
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
 * The start of the random numbers. It draws the same values in every run and in
 * every language.
 */
#define RANDOM_SEED 1

/**
 * The number of digits in the long text of a number, more than any buffer on the
 * stack would hold.
 */
#define LONG_TEXT_DIGIT_COUNT 100000

/**
 * The room for a short text that a check writes.
 */
#define TEXT_SIZE 64

/**
 * The decimal sign of Pashto and Persian, a character with two bytes in UTF-8.
 */
#define ARABIC_DECIMAL_SIGN "\xD9\xAB"

/**
 * The largest whole number that st_write_short_double() writes in full, 2^53.
 */
#define LARGEST_FULL_NUMBER 9007199254740992.0

/**
 * A function that writes a double: st_write_double() or st_write_short_double().
 */
typedef int (*write_function)(double value, char *text, size_t size);

/**
 * Read numbers with st_parse_double().
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_parse_double_numbers(const char *language) {
  const char *texts[] = {"1.5", "-.5", "1.e2", "15", "+0.25", "-12.5e-3", "1.7976931348623157e308", "4.9406564584124654e-324", "-0.0"};
  const double values[] = {1.5, -0.5, 100.0, 15.0, 0.25, -0.0125, DBL_MAX, DBL_TRUE_MIN, -0.0};
  size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    double value = UNTOUCHED_DOUBLE;
    int status = st_parse_double(texts[i], &value);
    int is_same = unit_test_is_same_number(value, values[i]);
    printf("  st_parse_double(\"%s\"): %d\n", texts[i], status);
    failure_count += unit_test_report(language, status == 0 && is_same == 1, "a number with a point is read");
  }
  return failure_count;
}

/**
 * Give st_parse_double() texts that are no number in any language.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_parse_double_refusals(const char *language) {
  const char *texts[] = {"", "1,5", ",5", "1.234,5", "1,234.5", "1.2.3", "1.5x", "1.5 ", ".", "1.5e999", "1" ARABIC_DECIMAL_SIGN "5"};
  size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    double value = UNTOUCHED_DOUBLE;
    int status = st_parse_double(texts[i], &value);
    int is_untouched = unit_test_is_same_number(value, UNTOUCHED_DOUBLE);
    printf("  st_parse_double(\"%s\"): %d\n", texts[i], status);
    failure_count += unit_test_report(language, status == 1 && is_untouched == 1, "a text that isn't one number is refused");
  }
  return failure_count;
}

/**
 * Read numbers with st_parse_long_double().
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_parse_long_double_numbers(const char *language) {
  const char *texts[] = {"1.5", "-.5", "1.e2", "15", "118.0472176809648", "1e-9999", "1.18973149535723176502e+4932"};
  // The last number is one that only a type wider than double holds.
  const long double values[] = {1.5L, -0.5L, 100.0L, 15.0L, 118.0472176809648L, 0.0L, LDBL_MAX};
  size_t text_count = sizeof(texts) / sizeof(texts[0]);
  // Valgrind computes a long double as a double. Its job sets UNDER_VALGRIND.
  if (getenv("UNDER_VALGRIND") != NULL) {
    printf("  st_parse_long_double() of the largest number: skipped under Valgrind, which has no number of this size\n");
    text_count--;
  }
  int failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    long double value = UNTOUCHED_DOUBLE;
    int status = st_parse_long_double(texts[i], &value);
    printf("  st_parse_long_double(\"%s\"): %d, %.20Lg\n", texts[i], status, value);
    failure_count += unit_test_report(language, status == 0 && value == values[i], "a number with a point is read as a long double");
  }
  return failure_count;
}

/**
 * Give st_parse_long_double() texts that are no number in any language, and one that is
 * too large.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_parse_long_double_refusals(const char *language) {
  const char *texts[] = {NULL, "", " ", "invalid", " 15", "0x1.8p1", "inf", "nan", "1,5", ",5", "1.234,5", "1,234.5", "1.2.3", "1.5x", "1.5 ", "1" ARABIC_DECIMAL_SIGN "5", "1.5e99999", "-1.5e99999"};
  size_t text_count = sizeof(texts) / sizeof(texts[0]);
  // The last two are too large. Under Valgrind, isfinite() can't tell that: it computes a
  // long double as a double.
  if (getenv("UNDER_VALGRIND") != NULL) {
    printf("  st_parse_long_double() of too large numbers: skipped under Valgrind\n");
    text_count -= 2;
  }
  int failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    long double value = UNTOUCHED_DOUBLE;
    int status = st_parse_long_double(texts[i], &value);
    printf("  st_parse_long_double(\"%s\"): %d\n", (texts[i] != NULL) ? texts[i] : "(no text)", status);
    failure_count += unit_test_report(language, status == 1 && value == UNTOUCHED_DOUBLE, "a text that isn't one long double is refused");
  }
  int status = st_parse_long_double("1.5", NULL);
  failure_count += unit_test_report(language, status == 1, "no place for the long double is refused");
  return failure_count;
}

/**
 * Check that both functions leave errno as it was, whatever the text is.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_errno(const char *language) {
  const char *texts[] = {"1.5", "4.9406564584124654e-324", "1e-99999", "1e99999", "1.2.3", "x"};
  size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    double value = 0.0;
    errno = EDOM;
    (void)st_parse_double(texts[i], &value);
    int error = errno;
    long double long_value = 0.0L;
    errno = EDOM;
    (void)st_parse_long_double(texts[i], &long_value);
    int long_error = errno;
    printf("  \"%s\": errno %d and %d\n", texts[i], error, long_error);
    failure_count += unit_test_report(language, error == EDOM && long_error == EDOM, "reading a number leaves errno as it was");
  }
  return failure_count;
}

/**
 * Take a number out of a longer text with st_reader_take_double().
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_take_double(const char *language) {
  struct st_reader reader;
  (void)st_reader_start(&reader, "2.25,7");
  double value = UNTOUCHED_DOUBLE;
  int status = st_reader_take_double(&reader, &value);
  char next = st_reader_character(&reader);
  int is_right = unit_test_is_same_number(value, 2.25);
  return unit_test_report(language, status == 0 && is_right == 1 && next == ',', "st_reader_take_double() takes the number up to the comma");
}

/**
 * Read a number with more digits than any buffer on the stack holds.
 *
 * The number is 1.000...01. The last digit is far too small to change the
 * nearest double, which is 1.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_long_text(const char *language) {
  char *text = allocator_allocate(LONG_TEXT_DIGIT_COUNT + 1, sizeof(char));
  if (text == NULL) {
    return unit_test_report(language, 0, "the long text is created");
  }
  memset(text, '0', LONG_TEXT_DIGIT_COUNT);
  text[0] = '1';
  text[1] = '.';
  text[LONG_TEXT_DIGIT_COUNT - 1] = '1';
  text[LONG_TEXT_DIGIT_COUNT] = '\0';
  double value = UNTOUCHED_DOUBLE;
  int status = st_parse_double(text, &value);
  long double long_value = 0.0L;
  int long_status = st_parse_long_double(text, &long_value);
  allocator_free(text);
  int is_one = unit_test_is_same_number(value, 1.0);
  int failure_count = unit_test_report(language, status == 0 && is_one == 1, "a number with 100,000 characters is read");
  failure_count += unit_test_report(language, long_status == 0 && long_value == 1.0L, "a long double with 100,000 characters is read");
  return failure_count;
}

/**
 * Write numbers with st_write_double().
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_write_double(const char *language) {
  // The sign of "not a number" says nothing, and 0.0 / 0.0 has one on some machines.
  const double values[] = {1.5, -0.1, 100.0, -0.0, 1e22, 1.5e300, -DBL_MAX, -DBL_TRUE_MIN, INFINITY, -INFINITY, NAN, copysign(NAN, -1.0)};
  const char *texts[] = {"1.5", "-0.10000000000000001", "100", "-0", "1e+22", "1.5000000000000001e+300", "-1.7976931348623157e+308", "-4.9406564584124654e-324", "inf", "-inf", "nan", "nan"};
  size_t value_count = sizeof(values) / sizeof(values[0]);
  int failure_count = 0;
  for (size_t i = 0; i < value_count; i++) {
    char text[ST_DOUBLE_TEXT_SIZE] = "";
    int status = st_write_double(values[i], text, sizeof(text));
    int is_same = (strcmp(text, texts[i]) == 0);
    printf("  st_write_double(%s): %d, \"%s\"\n", texts[i], status, text);
    failure_count += unit_test_report(language, status == 0 && is_same == 1, "a number is written with a point");
  }
  return failure_count;
}

/**
 * Write numbers with st_write_short_double().
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_write_short_double(const char *language) {
  // Numbers with a few digits, with 16 and with 17 of them, the limits of a double,
  // whole numbers up to 2^53 and larger ones, and what is no number, with both
  // signs. The last one is 2^-44: 5.684341886080802e-14 is the same double and one
  // digit shorter, but printf() gives only the nearest text of each length.
  const double values[] = {0.1, -1.5, 100.5, 0.00001, 1.0 / 3.0, 0.1 + 0.2, 1.5e300, DBL_MAX, DBL_MIN, -DBL_TRUE_MIN, 0.0, -0.0, 7.0, 20000.0, -123456789.0, LARGEST_FULL_NUMBER, -LARGEST_FULL_NUMBER, LARGEST_FULL_NUMBER + 2.0, 1e16, -1e22, INFINITY, -INFINITY, NAN, copysign(NAN, -1.0), 0x1p-44};
  const char *texts[] = {"0.1", "-1.5", "100.5", "1e-05", "0.3333333333333333", "0.30000000000000004", "1.5e+300", "1.7976931348623157e+308", "2.2250738585072014e-308", "-5e-324", "0", "-0", "7", "20000", "-123456789", "9007199254740992", "-9007199254740992", "9007199254740994", "1e+16", "-1e+22", "inf", "-inf", "nan", "nan", "5.6843418860808015e-14"};
  size_t value_count = sizeof(values) / sizeof(values[0]);
  int failure_count = 0;
  for (size_t i = 0; i < value_count; i++) {
    char text[ST_DOUBLE_TEXT_SIZE] = "";
    errno = EDOM;
    int status = st_write_short_double(values[i], text, sizeof(text));
    int error = errno;
    int is_same = (strcmp(text, texts[i]) == 0);
    printf("  st_write_short_double(%s): %d, \"%s\", errno %d\n", texts[i], status, text, error);
    failure_count += unit_test_report(language, status == 0 && is_same == 1, "a number is written short");
    failure_count += unit_test_report(language, error == EDOM, "errno stays as it was");
  }
  return failure_count;
}

/**
 * Give a function that writes a double a place that is just large enough, one that
 * is a byte too small, and none.
 *
 * @param const char *language
 *   The language that the program has now.
 * @param write_function write_number
 *   The function. Both write the same text for -1.5.
 *
 * @return int
 *   The number of failures.
 */
static int check_write_size(const char *language, write_function write_number) {
  // The text -1.5 needs 5 bytes with its closing NUL.
  char text[] = "########";
  int failure_count = 0;
  int status = write_number(-1.5, text, 4);
  int is_same = (strcmp(text, "########") == 0);
  failure_count += unit_test_report(language, status == 1 && is_same == 1, "a place that is one byte too small is refused and left alone");
  status = write_number(-1.5, text, 0);
  is_same = (strcmp(text, "########") == 0);
  failure_count += unit_test_report(language, status == 1 && is_same == 1, "a place without a byte is refused and left alone");
  status = write_number(-1.5, text, 5);
  is_same = (memcmp(text, "-1.5\0###", sizeof(text)) == 0);
  failure_count += unit_test_report(language, status == 0 && is_same == 1, "a place that is just large enough is filled, and nothing behind it");
  status = write_number(-1.5, NULL, ST_DOUBLE_TEXT_SIZE);
  failure_count += unit_test_report(language, status == 1, "no place for the text is refused");
  return failure_count;
}

/**
 * Check the size of the place for both functions that write a double.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_write_sizes(const char *language) {
  int failure_count = check_write_size(language, st_write_double);
  failure_count += check_write_size(language, st_write_short_double);
  return failure_count;
}

/**
 * Append a number to a buffer.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_append_double(const char *language) {
  struct st_buffer *buffer = st_buffer_create(0);
  (void)st_buffer_append_double(buffer, -2.25);
  char *text = st_buffer_take_text(buffer);
  st_buffer_destroy(buffer);
  printf("  The next check is about st_buffer_append_double() in %s.\n", language);
  int failure_count = unit_test_text("st_buffer_append_double() writes a point", text, "-2.25");
  allocator_free(text);
  return failure_count;
}

/**
 * Write long doubles with st_ldtos().
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_ldtos(const char *language) {
  int failure_count = 0;
  char *text = st_ldtos(-1.5L);
  int is_same = (text != NULL && strcmp(text, "-1.5000000000000") == 0);
  failure_count += unit_test_report(language, is_same, "st_ldtos() writes a point");
  allocator_free(text);
  // Valgrind computes a long double as a double, and gives printf() a wrong
  // number for infinity. Its job sets UNDER_VALGRIND.
  if (getenv("UNDER_VALGRIND") != NULL) {
    printf("  st_ldtos() of infinity: skipped under Valgrind, which gives printf() a wrong number\n");
  } else {
    text = st_ldtos(-(long double)INFINITY);
    is_same = (text != NULL && strcmp(text, "-inf") == 0);
    failure_count += unit_test_report(language, is_same, "st_ldtos() writes infinity");
    allocator_free(text);
  }
  // The sign of "not a number" says nothing, and 0.0 / 0.0 has one on some machines.
  long double negative_nan = copysignl((long double)NAN, -1.0L);
  text = st_ldtos(negative_nan);
  is_same = (text != NULL && strcmp(text, "nan") == 0);
  failure_count += unit_test_report(language, is_same, "st_ldtos() writes no sign before nan");
  allocator_free(text);
  // The longest text: the sign, 4933 digits, the point and 13 decimals.
  text = st_ldtos(-LDBL_MAX);
  size_t length = (text != NULL) ? strlen(text) : 0;
  is_same = (length == 4948 && strcmp(&text[4934], ".0000000000000") == 0);
  failure_count += unit_test_report(language, is_same, "st_ldtos() writes the largest number to its end");
  allocator_free(text);
  return failure_count;
}

/**
 * Write random values and reads them back: the same bits must return.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_random_values(const char *language) {
  struct prng *prng = prng_create(RANDOM_SEED);
  if (prng == NULL) {
    return unit_test_report(language, 0, "there is a generator of random numbers");
  }
  int wrong_count = 0;
  for (size_t i = 0; i < RANDOM_VALUE_COUNT; i++) {
    uint64_t bits = prng_next(prng);
    double value = 0.0;
    memcpy(&value, &bits, sizeof(value));
    // One in 2048 has the bits of infinity or of "not a number".
    if (!isfinite(value)) {
      continue;
    }
    char text[ST_DOUBLE_TEXT_SIZE] = "";
    double value_back = UNTOUCHED_DOUBLE;
    int write_status = st_write_double(value, text, sizeof(text));
    int read_status = st_parse_double(text, &value_back);
    if (write_status != 0 || read_status != 0 || !unit_test_is_same_number(value, value_back)) {
      printf("  value %zu with the bits %016llx became \"%s\"\n", i, (unsigned long long)bits, text);
      wrong_count++;
    }
  }
  prng_destroy(prng);
  return unit_test_report(language, wrong_count == 0, "random values come back bit for bit");
}

/**
 * Count the significant digits of a number's text.
 *
 * @param const char *text
 *   The text, such as "-0.025" with 2 of them, or "1.5e+300" with 2.
 *
 * @return int
 *   The digits before the exponent, without the zeros at the start.
 */
static int count_significant_digits(const char *text) {
  size_t start = strspn(text, "-0.");
  int digit_count = 0;
  for (size_t i = start; text[i] != '\0' && text[i] != 'e'; i++) {
    if (text[i] != '.') {
      digit_count++;
    }
  }
  return digit_count;
}

/**
 * Check that a number reads back from its short text, and that the text which
 * printf() writes with one digit less is another number.
 *
 * @param double value
 *   The number.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int check_fewest_digits(double value) {
  char text[ST_DOUBLE_TEXT_SIZE] = "";
  double value_back = UNTOUCHED_DOUBLE;
  int write_status = st_write_short_double(value, text, sizeof(text));
  int read_status = st_parse_double(text, &value_back);
  int is_right = (write_status == 0 && read_status == 0 && unit_test_is_same_number(value, value_back));
  int digit_count = count_significant_digits(text);
  if (digit_count > 1 && digit_count <= DBL_DECIMAL_DIG) {
    // Both functions have the language's own decimal sign here.
    char shorter_text[TEXT_SIZE];
    (void)snprintf(shorter_text, sizeof(shorter_text), "%.*g", digit_count - 1, value);
    double shorter_value = strtod(shorter_text, NULL);
    is_right = (is_right == 1 && shorter_value != value);
  }
  if (is_right == 0) {
    printf("  st_write_short_double(%.17g): \"%s\"\n", value, text);
  }
  return (is_right == 1) ? 0 : 1;
}

/**
 * Check that a whole number up to 2^53 stands in full, as printf() writes an
 * integer.
 *
 * @param int64_t whole
 *   The number.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int check_full_number(int64_t whole) {
  char text[ST_DOUBLE_TEXT_SIZE] = "";
  char full_text[TEXT_SIZE];
  (void)snprintf(full_text, sizeof(full_text), "%" PRId64, whole);
  int status = st_write_short_double((double)whole, text, sizeof(text));
  if (status == 0 && strcmp(text, full_text) == 0) {
    return 0;
  }
  printf("  st_write_short_double(%s): \"%s\"\n", full_text, text);
  return 1;
}

/**
 * Write random values with st_write_short_double(): of every size, with three
 * decimals, and whole ones.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_random_short_values(const char *language) {
  struct prng *prng = prng_create(RANDOM_SEED);
  if (prng == NULL) {
    return unit_test_report(language, 0, "there is a generator of random numbers");
  }
  int wrong_count = 0;
  for (size_t i = 0; i < RANDOM_VALUE_COUNT; i++) {
    uint64_t bits = prng_next(prng);
    double value = 0.0;
    memcpy(&value, &bits, sizeof(value));
    // A few of these are whole numbers up to 2^53.
    if (fabs(value) <= LARGEST_FULL_NUMBER && (double)(int64_t)value == value) {
      wrong_count += check_full_number((int64_t)value);
    } else if (isfinite(value)) {
      wrong_count += check_fewest_digits(value);
    } else {
      // Infinity and "not a number" have no digits.
    }
    // Up to 8 digits. The last of the three decimals is never 0.
    uint64_t thousandths = 10 * (bits % 10000000) + 1 + bits % 9;
    wrong_count += check_fewest_digits((double)thousandths / 1000.0);
    // From 1 to 53 of the bits, so up to 16 digits.
    uint64_t whole = bits >> (11 + bits % 53);
    wrong_count += check_full_number((int64_t)whole);
  }
  prng_destroy(prng);
  return unit_test_report(language, wrong_count == 0, "random values are written short, and whole ones stand in full");
}

/**
 * Run every check in the language that the program has now.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_language(const char *language) {
  int (*checks[])(const char *language) = {
    check_parse_double_numbers,
    check_parse_double_refusals,
    check_parse_long_double_numbers,
    check_parse_long_double_refusals,
    check_errno,
    check_take_double,
    check_long_text,
    check_write_double,
    check_write_short_double,
    check_write_sizes,
    check_append_double,
    check_ldtos,
    check_random_values,
    check_random_short_values
  };
  size_t check_count = sizeof(checks) / sizeof(checks[0]);
  int failure_count = 0;
  for (size_t i = 0; i < check_count; i++) {
    failure_count += checks[i](language);
  }
  return failure_count;
}

/** {@inheritdoc} */
int run_number_language_unit_tests(void) {
  printf("------------------- numbers in every language -------------------\n");
  const char *languages[] = {"C", "es_ES.utf8", "de_DE.utf8", "ps_AF.utf8"};
  // How printf() writes 0.5 in each language.
  const char *halves[] = {"0.5", "0,5", "0,5", "0" ARABIC_DECIMAL_SIGN "5"};
  size_t language_count = sizeof(languages) / sizeof(languages[0]);
  int failure_count = 0;
  for (size_t i = 0; i < language_count; i++) {
    if (setlocale(LC_ALL, languages[i]) == NULL) {
      printf("[Skipped] This machine doesn't have the language %s.\n", languages[i]);
      continue;
    }
    // With another sign than the expected one, a language would prove nothing.
    char sample[TEXT_SIZE];
    (void)snprintf(sample, sizeof(sample), "%.1f", 0.5);
    int is_expected = (strcmp(sample, halves[i]) == 0);
    failure_count += unit_test_report(languages[i], is_expected, "the language has the decimal sign that this test needs");
    failure_count += check_language(languages[i]);
  }
  // A program starts in this language, and the tests after this one need it.
  (void)setlocale(LC_ALL, "C");
  printf("\n");
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
