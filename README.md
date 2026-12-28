# libstr

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libstr/actions/workflows/unit-tests.yml) |

A C library that reads and builds texts: a reader that takes a text apart piece by piece, a buffer
that grows as you append to it, conversions between numbers and texts, and the short questions about
a text. It writes UTF-8 as
[RFC 3629](https://www.rfc-editor.org/rfc/rfc3629) defines it, and reads decimal numbers in the
form that the [C11 standard](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) gives
`strtod()`.

## Features

- **Reading:** `st_reader_start()` puts a reader at the start of a text. The next functions take a
  number, a word, or the part between two marks, and move it forward. After a refusal, it is where
  it was. It stands on your stack, so there is nothing to free.
- **Building:** `st_buffer_create()` gives an empty buffer, which grows when it needs room. It
  remembers a piece that was refused, so you can append as often as you like, and look once.
- **Numbers:** `st_itos()` and `st_ldtos()` write a number as a new text. `st_parse_size()`,
  `st_parse_double()` and `st_parse_long_double()` read a number, or say why not: the text isn't
  one, it is too large for its type, or there is no memory. `st_write_double()` writes one that
  `st_parse_double()` reads back bit for bit, and `st_write_short_double()` does it with as few
  digits as `printf()` needs for that. The decimal sign is always a point, also in a program that is
  set to a language with a comma.
- **Characters:** `st_write_utf8()` writes any character of Unicode as UTF-8. `st_text_end()` and
  `st_text_start()` give the end or the start of a long text without cutting one, and
  `st_control_length()` finds a control character before it reaches a terminal.
  `st_hexadecimal_value()` reads a hexadecimal digit.
- **Cutting:** `st_copy_start()` copies as much of a text as fits into an array of yours, and
  `st_end_cut_text()` repairs a text that `snprintf()` has cut in the middle of a character. Both
  say whether something is missing, and leave a text that fits as it is, also when it isn't UTF-8.
- **Questions:** `st_is_empty()`, `st_is_same_text()` and `st_find_text()` compare, and
  `st_text_after()` gives what follows a beginning such as `--count=`. Each one takes `NULL`, so a
  text that may be missing needs no question of its own before. `st_count_edits()` helps to find the
  word that a user probably meant.
- **Lines:** `st_take_line()` takes the next line from a text, and tells the end of the text from a
  last line that was cut off.
- **Clear ownership:** the text that a reader reads is yours, and nothing changes it. A function
  that makes a new text gives you a block, which you free with `allocator_free()`.
  `st_reader_rest()`, `st_text_after()` and `st_text_end()` make none: they give a place in your own
  text. And `st_take_line()` cuts your text in the place where it stands.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| [RFC 3629, UTF-8, a transformation format of ISO 10646](https://www.rfc-editor.org/rfc/rfc3629) (IETF, 2003, STD 63), section 3 | the one to four bytes of each character, and the numbers that are refused: U+D800 to U+DFFF, and above U+10FFFF | `st_write_utf8()` |
| the same section | the marks of the first byte and of the bytes that follow it | `st_text_end()`, `st_text_start()`, `st_count_characters()` |
| the same RFC, section 6 | the byte-order mark, and its three bytes | `st_byte_order_mark_length()` |
| [C11, its last public draft N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) (ISO/IEC 9899, 2011), section 7.22.1.3 | the first of the forms of a number that `strtod()` reads: a sign or none, decimal digits with one point or none, and an exponent or none | `st_parse_double()`, `st_parse_long_double()`, `st_reader_take_double()` |
| [Wagner and Fischer, The String-to-String Correction Problem](https://doi.org/10.1145/321796.321811) (Journal of the ACM, 1974) | a table of the edits between all beginnings of two texts; one row of it is kept | `st_count_edits()` |
| C11, section 5.2.4.2.2 | `DBL_DECIMAL_DIG`: with 17 digits, every `double` reads back without a change | `st_write_double()` |

Three things are different from `strtod()` and `strtold()`: the whole text has to be one number, the
decimal sign is a point in every language, and a number that is too large is refused. No function
checks whether a text is UTF-8.

## Requirements

You need a C compiler, such as `gcc` or `clang`. This library comes first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [3.2.1](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v3.2.1) or later | gives the memory, and lets your program replace where it comes from |

The build also needs this one, which is only a header. `.github/build.sh` fetches it. A program
that uses libstr doesn't need it:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [1.5.0](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v1.5.0) or later | compares two sizes, and tells whether a number is between two others |

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libstr/releases). These commands install
version 5.6.1:

1. Download the library and its header:

   ```bash
   VERSION=v5.6.1
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libstr/releases/download/$VERSION/libstr.so -o /usr/local/lib/libstr.so
   sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libstr/$VERSION/include/strutils.h -o /usr/local/include/strutils.h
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
#include <strutils.h>

int main(void) {
  // It has room for 16 characters, and grows when a text needs more.
  struct st_buffer *buffer = st_buffer_create(16);

  // The buffer remembers a piece that was refused, so one look at the end is enough.
  (void)st_buffer_append_quoted(buffer, "price");
  (void)st_buffer_append(buffer, ": ");
  (void)st_buffer_append_double(buffer, 12.5);
  char *text = st_buffer_take_text(buffer);
  st_buffer_destroy(buffer);
  if (text == NULL) {
    fprintf(stderr, "There is no memory for the text.\n");
    return EXIT_FAILURE;
  }
  printf("%s\n", text);
  allocator_free(text);
  return EXIT_SUCCESS;
}
```

It prints `"price": 12.5`. A quote inside a text stays as it is, so for JSON with texts from
outside, take [libndjson](https://github.com/adrian-tech-enthusiast/libndjson).

### Example 2: read numbers from a text

```c
#include <stdio.h>
#include <stdlib.h>
#include <strutils.h>

// What stands in the way, by the status of the last number.
static const char *const reasons[] = {
  [ST_NUMBER_READ] = "no comma",
  [ST_NUMBER_WRONG] = "no number",
  [ST_NUMBER_TOO_LARGE] = "a number that is too large",
  [ST_NUMBER_NO_MEMORY] = "no memory for the number",
};

int main(void) {
  struct st_reader reader;

  // Only a text that is NULL is refused.
  (void)st_reader_start(&reader, "3.5,-20,8");
  double sum = 0.0;
  enum st_number_status status = ST_NUMBER_READ;

  // A number comes first, and another one behind each comma.
  do {
    double number = 0.0;
    status = st_reader_take_double(&reader, &number);
    sum += number;
  } while (status == ST_NUMBER_READ && st_reader_take_text(&reader, ",") == 0);

  // The last number has to stand at the end of the text.
  if (status != ST_NUMBER_READ || st_reader_character(&reader) != '\0') {
    const char *rest = st_reader_rest(&reader);
    fprintf(stderr, "There is %s at \"%s\".\n", reasons[status], rest);
    return EXIT_FAILURE;
  }
  printf("The sum is %.1f.\n", sum);
  return EXIT_SUCCESS;
}
```

It prints `The sum is -8.5.` With `"3.5,-20,"`, it prints no sum, but `There is no number at "".`:
nothing stands behind the last comma. With `"3.5,-20,1e999,8"`, it prints
`There is a number that is too large at "1e999,8".`: a `double` can't hold it.

### Example 3: read an argument

`st_text_after()` gives `NULL` when a text begins with something else, and each function takes that
`NULL`. So only the last answer has to be looked at:

```c
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strutils.h>

/** Read an argument such as "--count=12". */
static void read_argument(const char *argument) {
  static const char *const colors[] = {"red", "green", "blue"};
  const char *name = st_text_after(argument, "--color=");
  size_t color = st_find_text(name, colors, 3);
  if (color < 3) {
    printf("The color is number %zu.\n", color);
    return;
  }
  const char *digits = st_text_after(argument, "--count=");
  size_t length = (digits != NULL) ? strlen(digits) : 0;
  size_t count = 0;
  if (st_parse_size(digits, length, &count) == ST_NUMBER_READ) {
    printf("The count is %zu.\n", count);
    return;
  }

  // The array has room for 20 bytes of an argument of any length.
  char start[21];
  int is_cut = st_copy_start(argument, SIZE_MAX, start, sizeof(start));
  printf("Not known: %s%s\n", start, (is_cut != 0) ? "..." : "");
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

`st_parse_size()` takes a length, because a whole number often stands inside a longer text, such as
the `12` in `12-34`. `st_parse_double()` takes none: `strtod()`, which reads the number, needs a
text with its closing zero byte. For a decimal number inside a longer text, take
`st_reader_take_double()`.

### Example 4: go through the lines of a text

```c
#include <stdio.h>
#include <strutils.h>

int main(void) {
  char text[] = "first line\n\nthird line\nfour";
  char *rest = text;
  const char *line = st_take_line(&rest);
  while (line != NULL) {
    printf("A line: \"%s\"\n", line);
    line = st_take_line(&rest);
  }
  if (!st_is_empty(rest)) {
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

Each function is described in [`include/strutils.h`](include/strutils.h):

| Function | What it does |
|---|---|
| `st_reader_start()` | puts a reader at the start of a text |
| `st_reader_character()`, `st_reader_rest()` | give the next character, and all that is left, without taking it |
| `st_reader_step()`, `st_reader_skip_blanks()` | step over one character, and over all blanks |
| `st_reader_take_text()` | takes a text such as `true` when it comes next |
| `st_reader_take_double()` | takes a number, or says why not |
| `st_reader_take_between()`, `st_reader_take_characters()` | take the part between two marks, or a number of characters |
| `st_take_line()` | takes the next line from a text, without a copy |
| `st_buffer_create()`, `st_buffer_destroy()` | make an empty buffer, and free it |
| `st_buffer_append()`, `st_buffer_append_quoted()`, `st_buffer_append_double()` | add to the end of the buffer |
| `st_buffer_take_text()` | gives you the text, and leaves the buffer empty |
| `st_itos()`, `st_ldtos()` | write a number as a new text, for a person to read |
| `st_parse_plain_size()` | reads a whole number in the one form that a program writes, so `07` is refused |
| `st_parse_positive_size()` | the same for a number above 0, such as an id that counts from 1 |
| `st_parse_size()`, `st_parse_double()`, `st_parse_long_double()` | read a text that must be one whole number, or one decimal number, or say why it is refused |
| `st_write_double()` | writes a decimal number into a place of yours, with up to 17 significant digits |
| `st_write_short_double()` | the same with as few digits as `printf()` needs, for a person to read: `0.1` |
| `st_is_digit()`, `st_hexadecimal_value()` | tell whether a character is one of the digits 0 to 9, and give the value of a hexadecimal digit |
| `st_digits_length()` | tells how many digits a text begins with |
| `st_copy_string()`, `st_copy_characters()` | copy a whole text, or its first characters |
| `st_copy_optional_string()` | copies a text that may be missing, and tells no text from no memory |
| `st_free_texts()` | frees the texts of an array, and the array itself |
| `st_copy_start()` | copies as much of a text as fits into an array, without cutting a character |
| `st_end_cut_text()` | ends a text that `snprintf()` has cut with a whole character |
| `st_write_utf8()` | writes a character of Unicode as UTF-8 |
| `st_text_end()` | gives the end of a long text, such as a path in a message, without cutting a character |
| `st_text_start()` | gives the length of the longest start of a text that fits, without cutting a character |
| `st_control_length()` | tells whether a text begins with a control character, and how many bytes that has |
| `st_replace_controls()` | replaces each control character with a space |
| `st_count_characters()` | counts the characters of a text in UTF-8 |
| `st_byte_order_mark_length()` | tells whether a text begins with a byte-order mark, and how many bytes that has |
| `st_is_empty()`, `st_are_given()` | tell whether there is nothing to read, and whether an array has a text at each place |
| `st_is_same_text()` | tells whether some characters are the same as a whole other text |
| `st_text_after()` | gives what follows the beginning of a text |
| `st_find_text()` | finds a text in an array of texts |
| `st_count_different_texts()` | counts the different texts of an array |
| `st_count_edits()` | counts the edits that turn one text into another, to find the word that a user probably meant |

## How it is built

Each file of `src/` is one part. The parts call each other only through the functions of
`include/strutils.h`, so that is the only header:

| File | What it does |
|---|---|
| `string_copy.c` | copies a text, or its first characters, to a new block, and frees an array of texts. `st_copy_start()`, which copies into an array, is in `character.c`, because it cuts between two characters |
| `number_read.c` | reads a number from a text, and a hexadecimal digit |
| `number_write.c` | writes a number as a text, with all digits or with as few as it needs |
| `reader.c` | takes a text apart: what comes next, a word, the part between two marks, a number |
| `buffer.c` | builds a text that grows at its end |
| `question.c` | answers the short questions: is a text empty, is it the same as another one, what follows its beginning, where does it stand in an array, and how many different ones does an array have |
| `line.c` | takes a text apart line by line, in the place where it stands |
| `edits.c` | counts the edits between two texts |
| `character.c` | writes a character as UTF-8, cuts and copies a text between two characters, counts them, finds a control character and a byte-order mark |

`string_copy.c`, `number_read.c`, `question.c`, `line.c` and `edits.c` need none of the others.
`reader.c` needs the first two, `number_write.c` needs `string_copy.c`, `buffer.c` needs
`number_write.c`, and `character.c` needs `question.c`.

So `st_reader_take_double()` first finds the characters that a number can have, and
`st_copy_characters()` makes a text of them. Then `st_parse_double()` looks whether that text has
the form of a number, and lets `strtod()` read it. Where the language of the program has a comma,
`strtod()` stops at the point, and reads a second copy that has a comma. Only when all of it was a
number does the reader move behind it.

## From version 4 to version 5

One struct did two jobs in version 4: it read a text and built one. Now each job has a struct of its
own. The compiler finds each of these places:

| Version 4 | Version 5 |
|---|---|
| `st_create(text)`, `st_destroy()` | `st_reader_start(&reader, text)` with a `struct st_reader` of yours. There is nothing to free |
| `st_current_token()`, `st_next_token()` | `st_reader_character()`, and `st_reader_step()` or `st_reader_skip_blanks()` |
| `st_sub_string()`, `st_slice_string()` | `st_reader_take_between()`, `st_reader_take_characters()` |
| `st_starts_with()`, `st_extract_boolean()` | `st_reader_take_text()`, with `true` and `false` as texts |
| `st_extract_double()`, a block for each number | `st_reader_take_double(&reader, &value)` |
| `st_create_empty()`, `tokenizer->string` | `st_buffer_create()`, `st_buffer_take_text()`, `st_buffer_destroy()` |
| `st_append_string()`, `st_append_quoted_string()`, `st_append_double()` | `st_buffer_append()`, `st_buffer_append_quoted()`, `st_buffer_append_double()` |
| `st_expand_string()` | gone: a buffer grows by itself |
| `st_stold(text)` and `errno` | `st_parse_long_double(text, &value)`, which takes the forms of `st_parse_double()` |
| `st_extract_numbers()`, `st_is_numeric()` | gone: `st_reader_take_double()` says whether a number comes next, and `st_parse_double()` whether a text is one |

Here the compiler finds nothing, but the library does something else:

- **Reading a number leaves `errno` as it was.** Version 4 set it for a number that is too small.
- **"Not a number" is always `nan`.** Version 4 wrote `-nan` for one with a sign.
- **An empty buffer has an empty text.** In version 4, the text was full of spaces.

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests. The tests need three languages: Spanish (`es_ES.utf8`), German (`de_DE.utf8`) and
   Pashto (`ps_AF.utf8`). The build makes them for itself with `localedef`, which needs the package
   `locales` on Debian and Ubuntu. A test whose language is missing fails.
3. Open a pull request that says what you changed and why.

## License

This library is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
