# libstr

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libstr/actions/workflows/unit-tests.yml) |

A C library that reads and builds texts: a buffer that grows as you append to it, conversions
between numbers and texts, and the short questions about a text. It reads decimal numbers in the
form that the [C11 standard](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) gives
`strtod()`, and never cuts a character of UTF-8 in the middle. Everything else about the characters
of UTF-8 is in [libutf8](https://github.com/adrian-tech-enthusiast/libutf8).

## Features

- **Building:** `str_buffer_create()` gives an empty buffer, which grows when it needs room. It
  remembers a piece that it couldn't take, so you append as often as you like, and look once:
  `str_buffer_finish()` gives the text, frees the buffer and sets the pointer to `NULL`.
  `str_buffer_append_characters()` takes any bytes with their length, also zero bytes.
- **Numbers:** `str_write_double()` writes a number that `str_parse_double()` reads back bit for
  bit, and `str_write_short_double()` does it with the shortest text that `printf()` writes for
  that. They write into an array of yours whose size is a name, so they need no memory and can't
  fail. `str_parse_size()`, `str_parse_double()` and `str_parse_long_double()` read a number, or say
  why not: the text isn't one, it is too large for its type, or there is no memory.
  `str_status_text()` has a sentence for each answer. The decimal sign is always a point, also in a
  program that is set to a language with a comma. `str_parse_double_characters()` reads a number
  from the middle of a text: it takes the count of its characters, and needs no closing zero byte
  behind them. `str_parse_hexadecimal_size()` reads the digits of an escape such as `\u00e9`.
- **Cutting:** `str_copy_text_into()` copies as much of a text as fits into an array of yours,
  `str_append_text_into()` puts a further one behind it, and `str_end_cut_text()` repairs a text
  that `snprintf()` has cut in the middle of a character. All three leave a text that fits as it is,
  also when it isn't UTF-8. `str_end_text()` ends a text that somebody else wrote into an array of
  yours: one without a closing zero byte gets it.
- **Sentences with values:** `str_format_text()` writes a sentence as `printf()` does into an array
  of yours, and ends it with a whole character. It is one call in place of `snprintf()` and
  `str_end_cut_text()`. `str_choose_plural()` gives the word behind a number: "1 row", and "2 rows".
- **Questions:** `str_is_empty()`, `str_is_same_text()` and `str_has_text()` compare, and
  `str_text_after()` gives what follows a beginning such as `--count=`. Each one takes `NULL`, so a
  text that may be missing needs no question of its own before. `str_is_same_in_any_case()` takes
  `.CSV` for `.csv`, in every language that a program can set. `str_count_edits()` helps to find the
  word that a user probably meant.
- **Lines:** `str_take_line()` takes the next line from a text, and tells the end of the text from a
  last line that was cut off.
- **Clear ownership:** a text that a function reads is yours, and nothing changes it. A function
  that makes a new text gives you a block, which you free with `allocator_free()`.
  `str_text_after()` makes none: it gives a place in your own text. And `str_take_line()` cuts your
  text in the place where it stands, and moves your pointer behind each line, so keep the
  start of the text in another one.
- **Several threads** can use it at the same time, each with texts, buffers and readers of its own:
  the library keeps nothing between two calls.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| [RFC 3629, UTF-8, a transformation format of ISO 10646](https://www.rfc-editor.org/rfc/rfc3629) (IETF, 2003, STD 63), section 3 | the marks of the bytes of a character, through libutf8: a text that is too long ends with a whole character | `str_copy_text_into()`, `str_copy_characters_into()`, `str_append_text_into()`, `str_end_cut_text()` |
| [C11, its last public draft N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) (ISO/IEC 9899, 2011), section 7.22.1.3 | the first of the forms of a number that `strtod()` reads: a sign or none, decimal digits with one point or none, and an exponent or none | `str_parse_double()`, `str_parse_double_characters()`, `str_parse_long_double()` |
| [Wagner and Fischer, The String-to-String Correction Problem](https://doi.org/10.1145/321796.321811) (Journal of the ACM, 1974) | a table of the edits between all beginnings of two texts; one row of it is kept | `str_count_edits()` |
| C11, section 5.2.4.2.2 | `DBL_DECIMAL_DIG`: with 17 digits, every `double` reads back without a change | `str_write_double()` |

Three things are different from `strtod()` and `strtold()`: the whole text has to be one number, the
decimal sign is a point in every language, and a number that is too large is refused. No function
checks whether a text is UTF-8.

## Requirements

You need a C compiler, such as `gcc` or `clang`. This library comes first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [4.3.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v4.3.0) or later | gives the memory, and lets your program replace where it comes from |

The build also needs these two, which are only headers. `.github/build.sh` fetches them. A program
that uses libstr doesn't need them:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [2.2.1](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v2.2.1) or later | compares two sizes, and tells whether a number is finite, or between two others |
| [libutf8](https://github.com/adrian-tech-enthusiast/libutf8#installation) | [1.1.1](https://github.com/adrian-tech-enthusiast/libutf8/releases/tag/v1.1.1) or later | finds the last whole character of a text that is cut |

Only the tests need [libtest](https://github.com/adrian-tech-enthusiast/libtest) and
[libprng](https://github.com/adrian-tech-enthusiast/libprng), and `.github/build.sh` fetches them.

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libstr/releases). These commands install
version 6.7.1:

1. Download the library and its headers:

   ```bash
   VERSION=v6.7.1
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libstr/releases/download/$VERSION/libstr.so.6 -o /usr/local/lib/libstr.so.6
   sudo ln -sf libstr.so.6 /usr/local/lib/libstr.so
   for header in str str_buffer str_copy str_long_double str_number str_question str_reader str_rule_exceptions str_status_codes; do
     sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libstr/$VERSION/include/$header.h -o /usr/local/include/$header.h
   done
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libstr.so
   ```

To put the library into your program instead, take `libstr.a` from the same release:
[Compiling](#compiling) has the command. To build the library yourself, clone the repository, run
`.github/build.sh`, and then `sudo .github/build.sh install`, which writes to `/usr/local`, or to
the folder in `PREFIX`.

## Usage

### Example 1: build a text

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <str.h>

int main(void) {
  // It has room for 16 characters, and grows when a text needs more.
  struct str_buffer *buffer = str_buffer_create(16);

  // The buffer remembers a piece that it couldn't take, so one look at the end is enough.
  str_buffer_append(buffer, "The price is ");
  str_buffer_append_double(buffer, 12.5);

  // The first four characters of a longer text.
  str_buffer_append_characters(buffer, " EUR, and more", 4);
  size_t length = str_buffer_length(buffer);
  char *text = str_buffer_finish(&buffer);
  if (text == NULL) {
    fprintf(stderr, "There is no memory for the text.\n");
    return EXIT_FAILURE;
  }
  printf("%s (%zu characters)\n", text, length);
  allocator_free(text);
  return EXIT_SUCCESS;
}
```

It prints `The price is 12.5 EUR (21 characters)`. For JSON, take
[libjson](https://github.com/adrian-tech-enthusiast/libjson), which knows what a text needs there.

### Example 2: read numbers from a text

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <str.h>

int main(void) {
  const char *part = "3.5,-20,8";
  double sum = 0.0;

  // A number stands in front of each comma, and the last one in front of the end of the text.
  while (part != NULL) {
    size_t length = strcspn(part, ",");
    double number = 0.0;
    enum str_status status = str_parse_double_characters(part, length, &number);
    if (status != STR_OK) {
      const char *reason = str_status_text(status);
      fprintf(stderr, "No sum, because of \"%s\". %s\n", part, reason);
      return EXIT_FAILURE;
    }
    sum += number;
    part = (part[length] == ',') ? &part[length + 1] : NULL;
  }
  printf("The sum is %.1f.\n", sum);
  return EXIT_SUCCESS;
}
```

It prints `The sum is -8.5.` With `"3.5,-20,"`, it prints no sum, but
`No sum, because of "". The text doesn't have the right form.`: nothing stands behind the last
comma. With `"3.5,-20,1e999,8"`, it prints
`No sum, because of "1e999,8". The number is too large for its type, or the text for its array.`: a
`double` can't hold it.

### Example 3: read an argument

`str_text_after()` gives `NULL` when a text begins with something else, and each function takes that
`NULL`. So only the last answer has to be looked at. The list of colors ends with `NULL`, as `argv`
does, so the program counts it itself:

```c
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <str.h>

/** Read an argument such as "--count=12". */
static void read_argument(const char *argument) {
  static const char *const colors[] = {"red", "green", "blue", NULL};
  const char *name = str_text_after(argument, "--color=");
  size_t color_count = str_count_texts(colors);
  size_t color = 0;
  if (str_has_text(name, colors, &color, color_count)) {
    printf("The color is number %zu.\n", color);
    return;
  }
  const char *digits = str_text_after(argument, "--count=");
  size_t length = (digits != NULL) ? strlen(digits) : 0;
  size_t count = 0;
  if (str_parse_size(digits, length, &count) == STR_OK) {
    printf("The count is %zu.\n", count);
    return;
  }

  // The array has room for 20 bytes of an argument of any length.
  char start[21];
  bool is_cut = (strlen(argument) >= sizeof(start));
  str_copy_text_into(argument, start, sizeof(start));
  printf("Not known: %s%s\n", start, is_cut ? "..." : "");
}

int main(void) {
  read_argument("--color=blue");
  read_argument("--count=12");
  read_argument("--color=an even longer name");
  return 0;
}
```

It prints:

```text
The color is number 2.
The count is 12.
Not known: --color=an even long...
```

`str_parse_size()` takes a length, because a whole number often stands inside a longer text, such as
the `12` in `12-34`. `str_parse_double()` takes none, and reads a whole text. For a decimal number
inside a longer text, take `str_parse_double_characters()`, as example 2 does.

### Example 4: go through the lines of a text

```c
#include <stdio.h>
#include <str.h>

int main(void) {
  char text[] = "first line\n\nthird line\nfour";
  char *rest = text;
  const char *line = str_take_line(&rest);
  while (line != NULL) {
    printf("A line: \"%s\"\n", line);
    line = str_take_line(&rest);
  }
  if (!str_is_empty(rest)) {
    printf("Without a line end: \"%s\"\n", rest);
  }
  return 0;
}
```

It prints:

```text
A line: "first line"
A line: ""
A line: "third line"
Without a line end: "four"
```

`rest` moves behind each line, and `text` stays at the start. When the text came from the allocator,
free `text`: `rest` stands in the middle of the block after the first line. A text ends at its first
zero byte, so the lines behind one are not found.

### Example 5: write numbers

Each size has a name, so an array has room for every number of its type:

```c
#include <stdio.h>
#include <str_long_double.h>
#include <str.h>

int main(void) {
  char number[STR_DOUBLE_TEXT_SIZE];
  str_write_short_double(0.1, number);
  printf("For a person: %s\n", number);
  str_write_double(0.1, number);
  printf("For a program that reads it back: %s\n", number);
  char count[STR_INT_TEXT_SIZE];
  str_write_int(-12, count);
  printf("A whole number: %s\n", count);
  char size[STR_SIZE_TEXT_SIZE];
  str_write_size(sizeof(size), size);
  printf("A size: %s\n", size);

  // A long double can have thousands of digits, for which printf() needs memory.
  char wide[STR_LONG_DOUBLE_TEXT_SIZE];
  enum str_status status = str_write_long_double(0.1L, wide);
  if (status != STR_OK) {
    const char *reason = str_status_text(status);
    printf("%s\n", reason);
    return 1;
  }
  printf("A long double: %s\n", wide);
  return 0;
}
```

It prints:

```text
For a person: 0.1
For a program that reads it back: 0.10000000000000001
A whole number: -12
A size: 21
A long double: 0.1000000000000
```

gcc and clang warn about an array that is too small. Behind a plain `char *` they can't see it.

### Example 6: write a sentence with values

An array for a message has an end. A sentence that is too long loses whole characters there, and
never half of one:

```c
#include <stdio.h>
#include <str.h>
#include <str_rule_exceptions.h>

int main(void) {
  char reason[40];
  size_t row_count = 1;
  const char *word = str_choose_plural(row_count, "row", "rows");
  str_format_text(reason, sizeof(reason), "the city '%s' has %zu %s", "Bonn", row_count, word);
  printf("%s\n", reason);
  char short_reason[13];
  str_format_text(short_reason, sizeof(short_reason), "the city '%s' has %d rows", "K\xC3\xB6ln", 7);
  printf("%s\n", short_reason);
  return 0;
}
```

It prints:

```text
the city 'Bonn' has 1 row
the city 'K
```

`str_choose_plural()` gives `rows` for every number but 1, also for 0.

Nothing says that the end is missing. So it is for a sentence that a person reads, and a path or a
command takes the buffer of example 1.

### Example 7: a line of several pieces, without memory

Each piece goes behind the others. The answer says when one didn't fit:

```c
#include <stdio.h>
#include <str.h>

static void print_names(const char *const *names, size_t count) {
  char line[24] = "Found: ";
  enum str_status status = STR_OK;
  for (size_t i = 0; i < count && status == STR_OK; i++) {
    status = str_append_text_into(names[i], line, sizeof(line));
  }
  printf("%s%s\n", line, (status == STR_TOO_LARGE) ? "..." : "");
}

int main(void) {
  const char *const names[] = {"Bonn", " and ", "K\xC3\xB6ln"};
  print_names(names, 3);
  const char *const long_names[] = {"Bonn", " and ", "D\xC3\xBCsseldorf"};
  print_names(long_names, 3);
  return 0;
}
```

It prints:

```text
Found: Bonn and Köln
Found: Bonn and Düssel...
```

### Compiling

Save an example as `my_program.c`, and link it with both libraries:

```bash
gcc -o my_program my_program.c -lstr -lallocator
```

With the static libraries, the program needs neither of them when it runs. liballocator comes
last, because libstr calls it:

```bash
gcc -o my_program my_program.c libstr.a liballocator.a
```

## API

Each name begins with `str_` or `STR_`. C keeps the names for itself that begin with `str` and a
lowercase letter, such as `strlen()`; these have an underscore there, so none of them is one of
those.

`str.h` includes a header for each subject, and each function is described there. A program
that needs one subject can include that header alone.

### Read a text

[`include/str_reader.h`](include/str_reader.h)

| Function | What it does |
|---|---|
| `str_take_line()` | takes the next line from a text, without a copy |

### Build a text

[`include/str_buffer.h`](include/str_buffer.h)

| Function | What it does |
|---|---|
| `str_buffer_create()` | makes an empty buffer |
| `str_buffer_append()`, `str_buffer_append_double()` | add a text or a number to its end |
| `str_buffer_append_characters()` | adds a number of characters, which can be any bytes, such as a piece of a file |
| `str_buffer_length()` | tells how many characters the text has so far |
| `str_buffer_finish()` | gives you the text, frees the buffer, and sets the pointer to `NULL` |
| `str_buffer_destroy()` | frees a buffer that nobody wants any more, with its text, and sets the pointer to `NULL` |

### Numbers

[`include/str_number.h`](include/str_number.h)

| Function | What it does |
|---|---|
| `str_parse_size()`, `str_parse_double()` | read a text that must be one whole number, or one decimal number, or say why it is refused |
| `str_parse_plain_size()` | reads a whole number in the one form that a program writes, so `07` is refused |
| `str_parse_positive_size()` | the same for a number above 0, such as an id that counts from 1 |
| `str_parse_hexadecimal_size()` | reads a whole number in hexadecimal digits, in capitals or not |
| `str_write_int()`, `str_write_size()` | write a whole number into an array of yours: an `int`, or a count of the type `size_t` |
| `str_write_double()` | writes a decimal number in the same way, with up to 17 significant digits |
| `str_write_short_double()` | the same with the shortest text that `printf()` writes, for a person to read: `0.1` |
| `str_is_digit()` | tells whether a character is one of the digits 0 to 9 |
| `str_digits_length()` | tells how many digits a text begins with |

### Copies

[`include/str_copy.h`](include/str_copy.h)

| Function | What it does |
|---|---|
| `str_copy_text()`, `str_copy_characters()` | copy a whole text, or its first characters, to new memory |
| `str_copy_optional_text()` | copies a text that may be missing, and tells no text from no memory |
| `str_copy_text_into()`, `str_copy_characters_into()` | copy as much of a text, or of its first characters, as fits into an array, without cutting a character |
| `str_append_text_into()` | appends a text, or as much of it as fits, to the one that an array holds, and tells whether it was cut |
| `str_end_cut_text()` | ends a text that `snprintf()` has cut with a whole character |
| `str_end_text()` | ends a text that somebody else wrote into an array, and gives its length |
| `str_free_texts()` | frees the texts of an array, and the array itself |

### Questions

[`include/str_question.h`](include/str_question.h)

| Function | What it does |
|---|---|
| `str_is_empty()`, `str_are_given()` | tell whether there is nothing to read, and whether an array has a text at each place |
| `str_is_same_text()` | tells whether some characters are the same as a whole other text |
| `str_is_same_in_any_case()` | tells the same without regard to capitals, for the letters A to Z |
| `str_text_after()` | gives what follows the beginning of a text |
| `str_choose_plural()` | gives the word behind a number: one for 1, and another one for every other number |
| `str_has_text()` | tells whether a text is in an array of texts, and where |
| `str_count_texts()` | counts the texts of a list that ends with `NULL` |
| `str_count_different_texts()` | counts the different texts of an array |
| `str_count_edits()` | counts the edits that turn one text into another, to find the word that a user probably meant |

### Answers

[`include/str_status_codes.h`](include/str_status_codes.h)

| Function | What it does |
|---|---|
| `enum str_status`, `str_status_text()` | how a call ended, and a sentence for it |

### Numbers of type `long double`

[`include/str_long_double.h`](include/str_long_double.h). `str.h` doesn't include this one:

| Function | What it does |
|---|---|
| `str_write_long_double()`, `str_parse_long_double()` | write a `long double` into an array of yours, for a person to read, and read one |

### A sentence with values

[`include/str_rule_exceptions.h`](include/str_rule_exceptions.h). `str.h` doesn't include this one,
because its function breaks two rules of the library on purpose: it takes any number of values, and
has an attribute that isn't C11. The header says why:

| Function | What it does |
|---|---|
| `str_format_text()` | writes a sentence with values into an array, as `printf()` does, without cutting a character |

## How it is built

Each file of `src/` is one part. The parts call each other only through the functions of
`include/`, so there is no other header:

| File | Header | What it does |
|---|---|---|
| `string_copy.c` | `str_copy.h` | copies a text, or its first characters, to a new block or into an array, ends a text that was cut, and frees an array of texts |
| `format_text.c` | `str_rule_exceptions.h` | writes a sentence with values into an array |
| `number_read.c` | `str_number.h`, `str_long_double.h` | reads a number from a text |
| `number_write.c` | `str_number.h`, `str_long_double.h` | writes a number as a text, with all digits or with as few as it needs |
| `buffer.c` | `str_buffer.h` | builds a text that grows at its end |
| `question.c` | `str_question.h` | answers the short questions: is a text empty, is it the same as another one, what follows its beginning, where does it stand in an array, how many different ones does an array have, and which word stands behind a number |
| `line.c` | `str_reader.h` | takes a text apart line by line, in the place where it stands |
| `edits.c` | `str_question.h` | counts the edits between two texts |
| `status_codes.c` | `str_status_codes.h` | has a sentence for each answer |

`string_copy.c`, `number_read.c`, `number_write.c`, `question.c`, `line.c`, `edits.c` and
`status_codes.c` need none of the others. `buffer.c` needs `number_write.c`, and `format_text.c`
needs `string_copy.c`.

`str_parse_double_characters()` first looks whether its characters have the form of a number. Then
it copies them, because `strtod()`, which reads the number, needs a closing zero byte behind them.
Where the language of the program has a comma, `strtod()` stops at the point, and reads a second
copy that has a comma. A copy of up to 127 characters stands in an array of the function, so only a
longer number needs memory.

## Upgrading

[UPGRADING.md](UPGRADING.md) says what a program has to change for each new major version.

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests. The tests need four languages: Spanish (`es_ES.utf8`), German (`de_DE.utf8`), Pashto
   (`ps_AF.utf8`) and Turkish (`tr_TR.utf8`). The build makes them for itself with `localedef`,
   which needs the package `locales` on Debian and Ubuntu. A test whose language is missing fails.
3. Open a pull request that says what you changed and why.

What you send in comes under Apache-2.0 too, as section 5 of the license says.

## License

[Apache License 2.0](LICENSE), from version 5.8.0 on. You may use, change and pass on the library,
also in a program that is closed or sold. The license, the copyright lines and [NOTICE](NOTICE) have
to stay with it, and a file that you change has to say so. The versions before stay under the GNU
General Public License v3.0.

To credit the library, name it with its author and its address:

> libstr by Adrián Morelos,
> https://github.com/adrian-tech-enthusiast/libstr

[CITATION.cff](CITATION.cff) has the same for a program that writes a list of references.

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
