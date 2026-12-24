# libstr

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libstr/actions/workflows/unit-tests.yml) |

A C library that reads and builds texts: a tokenizer that takes a text apart piece by piece, a
buffer that grows as you append to it, and conversions between numbers and texts. It writes UTF-8 as
[RFC 3629](https://www.rfc-editor.org/rfc/rfc3629) defines it, and reads numbers in the forms that
the [C11 standard](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) gives `strtod()`.

## Features

- **Reading:** `st_create()` puts a cursor on a text. The next functions take a number, a boolean,
  or the part between two delimiters from where the cursor is, and move it forward.
- **Building:** `st_create_empty()` gives an empty buffer. Each append grows it when it needs room.
- **Numbers:** `st_itos()`, `st_ldtos()` and `st_stold()` convert between numbers and texts.
  `st_parse_size()` and `st_parse_double()` read a number or say that the text isn't one.
  `st_write_double()` writes one that `st_parse_double()` reads back bit for bit, and
  `st_write_short_double()` does it with as few digits as `printf()` needs for that. The decimal sign
  is always a point, also in a program that is set to a language with a comma.
- **Characters:** `st_write_utf8()` writes any character of Unicode as UTF-8, `st_text_end()` gives
  the end of a long text without cutting one, and `st_hexadecimal_value()` reads a hexadecimal digit.
- **Clear ownership:** the text in a tokenizer is yours, and `st_destroy()` leaves it alone. Each
  text a function returns is a new block, which you free with `allocator_free()`.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| [RFC 3629, UTF-8, a transformation format of ISO 10646](https://www.rfc-editor.org/rfc/rfc3629) (IETF, 2003, STD 63), section 3 | the one to four bytes of each character, and the numbers that are refused: U+D800 to U+DFFF, and above U+10FFFF | `st_write_utf8()` |
| the same section | the mark of the bytes that follow the first one | `st_text_end()` |
| [C11, its last public draft N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) (ISO/IEC 9899, 2011), section 7.22.1.3 | every form of a number that `strtold()` reads, also hexadecimal ones, `inf` and `nan` | `st_stold()` |
| C11, the same section | only the first of these forms: a sign or none, decimal digits with one point or none, and an exponent or none | `st_parse_double()`, `st_extract_double()` |
| C11, section 5.2.4.2.2 | `DBL_DECIMAL_DIG`: with 17 digits, every `double` reads back without a change | `st_write_double()` |

Three things are different from `strtod()` and `strtold()`: the whole text has to be one number, the
decimal sign is a point in every language, and a number that is too large is refused. No function
checks whether a text is UTF-8.

## Requirements

You need a C compiler, such as `gcc` or `clang`. This library comes first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [1.0.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v1.0.0) or later | gives the memory, and lets your program replace where it comes from |

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libstr/releases). These commands install
version 4.1.0:

1. Download the library and its header:

   ```bash
   VERSION=v4.1.0
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libstr/releases/download/$VERSION/libstr.so -o /usr/local/lib/libstr.so
   sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libstr/$VERSION/include/strutils.h -o /usr/local/include/strutils.h
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libstr.so
   ```

To put the library into your program instead, link `libstr.a` from the same release, and
`liballocator.a` after it. To build both yourself, clone the repository, run `.github/build.sh`, and
then `sudo .github/build.sh install`, which writes to `/usr/local`, or to the folder in `PREFIX`.

## Usage

### Example 1: build a text

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <strutils.h>

int main(void) {
  // An empty buffer; it grows when a text needs more room.
  struct string_tokenizer *buffer = st_create_empty(8);
  if (buffer == NULL) {
    return EXIT_FAILURE;
  }
  const double price = 12.5;
  int status = st_append_quoted_string(buffer, "price");
  status += st_append_string(buffer, ": ");
  status += st_append_double(buffer, &price);
  if (status == 0) {
    printf("%s\n", buffer->string);
  }
  // The text is the caller's: st_destroy() frees the tokenizer only.
  allocator_free(buffer->string);
  st_destroy(buffer);
  return status == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints `"price": 12.5`.

### Example 2: read numbers from a text

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <strutils.h>

int main(void) {
  char text[] = "3.5,-20,8";
  struct string_tokenizer *tokenizer = st_create(text);
  if (tokenizer == NULL) {
    return EXIT_FAILURE;
  }
  double sum = 0.0;
  double *number = st_extract_double(tokenizer);
  while (number != NULL) {
    sum += *number;
    allocator_free(number);
    // The cursor is on the number's last digit: step onto the comma, then past it.
    st_next_token(tokenizer);
    st_next_token(tokenizer);
    number = st_extract_double(tokenizer);
  }
  printf("The sum is %.1f.\n", sum);
  st_destroy(tokenizer);
  return EXIT_SUCCESS;
}
```

It prints `The sum is -8.5.`

### Compiling

Save an example as `my_program.c`, and link it with both libraries:

```bash
gcc -o my_program my_program.c -lstr -lallocator
```

## API

Each function is described in [`include/strutils.h`](include/strutils.h):

| Function | What it does |
|---|---|
| `st_create()`, `st_create_empty()`, `st_destroy()` | make a tokenizer over a text or an empty buffer, and free it |
| `st_current_token()`, `st_next_token()` | give the character under the cursor, and move to the next one |
| `st_starts_with()` | tells whether the text at the cursor starts with another text |
| `st_sub_string()`, `st_slice_string()` | take the part between two delimiters, or a number of characters |
| `st_extract_numbers()`, `st_extract_double()`, `st_extract_boolean()` | take a number or a boolean |
| `st_append_string()`, `st_append_quoted_string()`, `st_append_double()` | add to the end of the buffer |
| `st_expand_string()` | makes room before many appends |
| `st_itos()`, `st_ldtos()`, `st_stold()` | convert between numbers and texts |
| `st_parse_size()`, `st_parse_double()` | read a text that must be one whole number, or one decimal number |
| `st_write_double()` | writes a decimal number into a place of yours, with 17 digits |
| `st_write_short_double()` | the same with as few digits as `printf()` needs, for a person to read: `0.1` |
| `st_is_numeric()` | checks a character |
| `st_copy_string()`, `st_copy_characters()` | copy a whole text, or its first characters |
| `st_write_utf8()` | writes a character of Unicode as UTF-8 |
| `st_text_end()` | gives the end of a long text, such as a path in a message, without cutting a character |
| `st_hexadecimal_value()` | gives the value of a hexadecimal digit |

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

## License

This library is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
