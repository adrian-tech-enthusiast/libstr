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
 * The room for the texts that a tokenizer collects.
 */
#define TOKENIZER_SIZE 64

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
 * Reads numbers with st_parse_double().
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
  const size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    double value = UNTOUCHED_DOUBLE;
    const int status = st_parse_double(texts[i], &value);
    const int is_same = unit_test_is_same_number(value, values[i]);
    printf("  st_parse_double(\"%s\"): %d\n", texts[i], status);
    failure_count += unit_test_report(language, status == 0 && is_same == 1, "a number with a point is read");
  }
  return failure_count;
}

/**
 * Gives st_parse_double() texts that are no number in any language.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_parse_double_refusals(const char *language) {
  const char *texts[] = {"", "1,5", ",5", "1.234,5", "1,234.5", "1.2.3", "1.5x", "1.5 ", ".", "1.5e999", "1" ARABIC_DECIMAL_SIGN "5"};
  const size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    double value = UNTOUCHED_DOUBLE;
    const int status = st_parse_double(texts[i], &value);
    const int is_untouched = unit_test_is_same_number(value, UNTOUCHED_DOUBLE);
    printf("  st_parse_double(\"%s\"): %d\n", texts[i], status);
    failure_count += unit_test_report(language, status == 1 && is_untouched == 1, "a text that isn't one number is refused");
  }
  return failure_count;
}

/**
 * Reads numbers with st_stold().
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_stold_numbers(const char *language) {
  const char *texts[] = {"1.5", "-.5", "1.e2", " 15", "0x1.8p1", "118.0472176809648", "1.5e999"};
  // The last value is 1.5e999, written in hexadecimal because cppcheck reads a decimal exponent past the range of a double as an error. The two agree only for the 80-bit long double of x86; a wider one, such as the 128-bit one of ARM, reads "1.5e999" more exactly, so this case would fail there.
  const long double values[] = {1.5L, -0.5L, 100.0L, 15.0L, 3.0L, 118.0472176809648L, 0x9.221d12f84be9a6ap+3316L};
  const size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    errno = EDOM;
    const long double value = st_stold(texts[i]);
    const int error = errno;
    printf("  st_stold(\"%s\"): %.20Lg, errno %d\n", texts[i], value, error);
    failure_count += unit_test_report(language, value == values[i] && error == 0, "a number with a point is read as a long double");
  }
  return failure_count;
}

/**
 * Gives st_stold() texts that are no number in any language.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_stold_refusals(const char *language) {
  const char *texts[] = {"", " ", "invalid", "1,5", ",5", "1.234,5", "1,234.5", "1.2.3", "1.5x", "1.5 ", "1" ARABIC_DECIMAL_SIGN "5", "1.5e99999", "1.5e99999,", "1.5e99999x"};
  const int errors[] = {EINVAL, EINVAL, EINVAL, EINVAL, EINVAL, EINVAL, EINVAL, EINVAL, EINVAL, EINVAL, EINVAL, ERANGE, EINVAL, EINVAL};
  const size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    errno = 0;
    const long double value = st_stold(texts[i]);
    const int error = errno;
    printf("  st_stold(\"%s\"): %.20Lg, errno %d\n", texts[i], value, error);
    failure_count += unit_test_report(language, value == 0.0L && error == errors[i], "a text that isn't one number is refused with its reason");
  }
  return failure_count;
}

/**
 * Takes a number out of a longer text with st_extract_double().
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_extract_double(const char *language) {
  char text[] = "2.25,7";
  struct string_tokenizer *tokenizer = st_create(text);
  if (tokenizer == NULL) {
    return unit_test_report(language, 0, "a tokenizer is created");
  }
  double *value = st_extract_double(tokenizer);
  const int is_right = (value != NULL && unit_test_is_same_number(*value, 2.25) == 1);
  const int failure_count = unit_test_report(language, is_right, "st_extract_double() takes the number up to the comma");
  allocator_free(value);
  allocator_free(tokenizer);
  return failure_count;
}

/**
 * Reads a number with more digits than any buffer on the stack holds.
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
  const int status = st_parse_double(text, &value);
  const long double long_value = st_stold(text);
  allocator_free(text);
  const int is_one = unit_test_is_same_number(value, 1.0);
  return unit_test_report(language, status == 0 && is_one == 1 && long_value == 1.0L, "a number with 100,000 characters is read");
}

/**
 * Writes numbers with st_write_double().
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
  const size_t value_count = sizeof(values) / sizeof(values[0]);
  int failure_count = 0;
  for (size_t i = 0; i < value_count; i++) {
    char text[ST_DOUBLE_TEXT_SIZE] = "";
    const int status = st_write_double(values[i], text, sizeof(text));
    const int is_same = (strcmp(text, texts[i]) == 0);
    printf("  st_write_double(%s): %d, \"%s\"\n", texts[i], status, text);
    failure_count += unit_test_report(language, status == 0 && is_same == 1, "a number is written with a point");
  }
  return failure_count;
}

/**
 * Writes numbers with st_write_short_double().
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
  const size_t value_count = sizeof(values) / sizeof(values[0]);
  int failure_count = 0;
  for (size_t i = 0; i < value_count; i++) {
    char text[ST_DOUBLE_TEXT_SIZE] = "";
    errno = EDOM;
    const int status = st_write_short_double(values[i], text, sizeof(text));
    const int error = errno;
    const int is_same = (strcmp(text, texts[i]) == 0);
    printf("  st_write_short_double(%s): %d, \"%s\", errno %d\n", texts[i], status, text, error);
    failure_count += unit_test_report(language, status == 0 && is_same == 1, "a number is written short");
    failure_count += unit_test_report(language, error == EDOM, "errno stays as it was");
  }
  return failure_count;
}

/**
 * Gives a function that writes a double a place that is just large enough, one that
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
 * Checks the size of the place for both functions that write a double.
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
 * Appends a number to a tokenizer.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_append_double(const char *language) {
  struct string_tokenizer *tokenizer = st_create_empty(TOKENIZER_SIZE);
  if (tokenizer == NULL) {
    return unit_test_report(language, 0, "an empty tokenizer is created");
  }
  const double value = -2.25;
  const int status = st_append_double(tokenizer, &value);
  const int is_same = (strcmp(tokenizer->string, "-2.25") == 0);
  const int failure_count = unit_test_report(language, status == 0 && is_same == 1, "st_append_double() writes a point");
  allocator_free(tokenizer->string);
  allocator_free(tokenizer);
  return failure_count;
}

/**
 * Writes long doubles with st_ldtos().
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
  // The longest text: the sign, 4933 digits, the point and 13 decimals.
  text = st_ldtos(-LDBL_MAX);
  const size_t length = (text != NULL) ? strlen(text) : 0;
  is_same = (length == 4948 && strcmp(&text[4934], ".0000000000000") == 0);
  failure_count += unit_test_report(language, is_same, "st_ldtos() writes the largest number to its end");
  allocator_free(text);
  return failure_count;
}

/**
 * Writes random values and reads them back: the same bits must return.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_random_values(const char *language) {
  struct prng prng;
  prng_seed(&prng, RANDOM_SEED);
  for (size_t i = 0; i < RANDOM_VALUE_COUNT; i++) {
    const uint64_t bits = prng_next(&prng);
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
    if (write_status != 0 || read_status != 0 || unit_test_is_same_number(value, value_back) == 0) {
      printf("  value %zu with the bits %016llx became \"%s\"\n", i, (unsigned long long)bits, text);
      return unit_test_report(language, 0, "random values come back bit for bit");
    }
  }
  return unit_test_report(language, 1, "random values come back bit for bit");
}

/**
 * Counts the significant digits of a number's text.
 *
 * @param const char *text
 *   The text, such as "-0.025" with 2 of them, or "1.5e+300" with 2.
 *
 * @return int
 *   The digits before the exponent, without the zeros at the start.
 */
static int count_significant_digits(const char *text) {
  const size_t start = strspn(text, "-0.");
  int digit_count = 0;
  for (size_t i = start; text[i] != '\0' && text[i] != 'e'; i++) {
    if (text[i] != '.') {
      digit_count++;
    }
  }
  return digit_count;
}

/**
 * Checks that a number reads back from its short text, and that the text which
 * printf() writes with one digit less is another number.
 *
 * @param const double value
 *   The number.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int check_fewest_digits(const double value) {
  char text[ST_DOUBLE_TEXT_SIZE] = "";
  double value_back = UNTOUCHED_DOUBLE;
  const int write_status = st_write_short_double(value, text, sizeof(text));
  const int read_status = st_parse_double(text, &value_back);
  int is_right = (write_status == 0 && read_status == 0 && unit_test_is_same_number(value, value_back) == 1);
  const int digit_count = count_significant_digits(text);
  if (digit_count > 1 && digit_count <= DBL_DECIMAL_DIG) {
    // Both functions have the language's own decimal sign here.
    char shorter_text[TOKENIZER_SIZE];
    (void)snprintf(shorter_text, sizeof(shorter_text), "%.*g", digit_count - 1, value);
    const double shorter_value = strtod(shorter_text, NULL);
    is_right = (is_right == 1 && shorter_value != value);
  }
  if (is_right == 0) {
    printf("  st_write_short_double(%.17g): \"%s\"\n", value, text);
  }
  return (is_right == 1) ? 0 : 1;
}

/**
 * Checks that a whole number up to 2^53 stands in full, as printf() writes an
 * integer.
 *
 * @param const int64_t whole
 *   The number.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int check_full_number(const int64_t whole) {
  char text[ST_DOUBLE_TEXT_SIZE] = "";
  char full_text[TOKENIZER_SIZE];
  (void)snprintf(full_text, sizeof(full_text), "%" PRId64, whole);
  const int status = st_write_short_double((double)whole, text, sizeof(text));
  if (status == 0 && strcmp(text, full_text) == 0) {
    return 0;
  }
  printf("  st_write_short_double(%s): \"%s\"\n", full_text, text);
  return 1;
}

/**
 * Writes random values with st_write_short_double(): of every size, with three
 * decimals, and whole ones.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failures.
 */
static int check_random_short_values(const char *language) {
  struct prng prng;
  prng_seed(&prng, RANDOM_SEED);
  int wrong_count = 0;
  for (size_t i = 0; i < RANDOM_VALUE_COUNT; i++) {
    const uint64_t bits = prng_next(&prng);
    double value = 0.0;
    memcpy(&value, &bits, sizeof(value));
    // A few of these are whole numbers up to 2^53.
    if (fabs(value) <= LARGEST_FULL_NUMBER && (double)(int64_t)value == value) {
      wrong_count += check_full_number((int64_t)value);
    } else if (isfinite(value) != 0) {
      wrong_count += check_fewest_digits(value);
    } else {
      // Infinity and "not a number" have no digits.
    }
    // Up to 8 digits. The last of the three decimals is never 0.
    const uint64_t thousandths = 10 * (bits % 10000000) + 1 + bits % 9;
    wrong_count += check_fewest_digits((double)thousandths / 1000.0);
    // From 1 to 53 of the bits, so up to 16 digits.
    const uint64_t whole = bits >> (11 + bits % 53);
    wrong_count += check_full_number((int64_t)whole);
  }
  return unit_test_report(language, wrong_count == 0, "random values are written short, and whole ones stand in full");
}

/**
 * Runs every check in the language that the program has now.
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
    check_stold_numbers,
    check_stold_refusals,
    check_extract_double,
    check_long_text,
    check_write_double,
    check_write_short_double,
    check_write_sizes,
    check_append_double,
    check_ldtos,
    check_random_values,
    check_random_short_values
  };
  const size_t check_count = sizeof(checks) / sizeof(checks[0]);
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
    failure_count += unit_test_report(languages[i], is_expected, "the language has the decimal sign that this test needs");
    failure_count += check_language(languages[i]);
  }
  // A program starts in this language, and the tests after this one need it.
  (void)setlocale(LC_ALL, "C");
  printf("\n");
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
