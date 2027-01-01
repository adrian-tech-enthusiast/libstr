# Upgrading libstr

What a program has to change for each new major version of libstr, with the newest first.

## From version 5 to version 6

The header and the names have the library's name now: `strutils.h` is `str.h`, and what began with
`st_` or `ST_` begins with `str_` or `STR_`. First go through the tables below: their left column
has the names of version 5, as you wrote them. Then this line changes all the others in the sources
of a program. It leaves a name alone that stands behind a point or an arrow, because the fields of
`struct stat` begin with `st_` too:

```sh
sed -i -E 's/(^|[^.>[:alnum:]_])st_/\1str_/g; s/\bST_/STR_/g; s/\bstrutils\.h/str.h/g' src/*.c src/*.h
```

`str.h` includes a header for each subject now, so most programs change nothing there. Only the
two functions for `long double` need `#include <str_long_double.h>`. The header files are eight, and
`str.h` doesn't compile without the others beside it.

The type of a function says now which kind of answer it gives. The compiler finds each of these
places:

| Version 5 | Version 6 |
|---|---|
| `enum st_number_status`: `ST_NUMBER_READ`, `ST_NUMBER_WRONG`, `ST_NUMBER_TOO_LARGE`, `ST_NUMBER_NO_MEMORY` | `enum str_status`: `STR_OK`, `STR_WRONG_FORM`, `STR_TOO_LARGE`, `STR_NO_MEMORY`. `str_status_text()` has a sentence for each |
| `st_find_text(text, texts, count)`, which gave the count for "none" | `str_has_text(text, texts, &place, count)`, which is true or false. The place can be `NULL` |
| `text = st_itos(value)`, a block to free | `char text[STR_INT_TEXT_SIZE]` and `str_write_int(value, text)` |
| `text = st_ldtos(value)`, a block to free | `char text[STR_LONG_DOUBLE_TEXT_SIZE]` and `str_write_long_double(value, text)`, which gives a status. The array has 4,949 bytes with the `long double` of an x86 processor |
| `(void)st_write_double(value, text, sizeof(text))`, and `st_write_short_double()` | `str_write_double(value, text)`. The array has `STR_DOUBLE_TEXT_SIZE` bytes, always. It gives nothing, because it can't fail |
| `(void)st_buffer_append(buffer, text)`, and `st_buffer_append_double()` | the same without `(void)`: they give nothing. The end tells whether all is there |
| `st_buffer_take_text(buffer)` and then `st_buffer_destroy(buffer)` | `str_buffer_finish(&buffer)`, which does both and sets your pointer to `NULL`. For a second text, make a second buffer |
| `st_buffer_destroy(buffer)` | `str_buffer_destroy(&buffer)`, which sets your pointer to `NULL` |
| `st_buffer_append_quoted(buffer, text)` | gone: it left a quote inside the text as it was. Append the quotes yourself, or take libjson for JSON |
| `st_copy_string()`, `st_copy_optional_string()` | `str_copy_text()`, `str_copy_optional_text()` |
| `st_copy_start(text, SIZE_MAX, copy, size)` | `str_copy_text_into(text, copy, size)`, with one size |
| `st_copy_start(text, length, copy, size)` | `str_copy_characters_into(text, length, copy, size)` |
| `is_cut = st_copy_start(...)` | ask before the call: `strlen(text) >= size`. Both new functions give nothing |
| `st_hexadecimal_value(digit)`, -1 for no digit | `str_parse_hexadecimal_size(text, length, &value)`, for all digits of a number in one call |

The functions for the characters of UTF-8 are in
[libutf8](https://github.com/adrian-tech-enthusiast/libutf8) now, which is one header and nothing to
link. They give the same results. With `#include <utf8.h>`:

| Version 5 | Version 6 |
|---|---|
| `st_write_utf8(character, bytes)` | `utf8_write_character(character, bytes)` |
| `st_text_start(text, most_bytes)` | `utf8_measure_start(text, most_bytes)` |
| `st_text_end(text, most_bytes)` | `utf8_find_end(text, most_bytes)` |
| `st_count_characters(text)` | `utf8_count_characters(text)` |
| `st_control_length(text)` | `utf8_measure_control(text)` |
| `st_replace_controls(text)` | `utf8_replace_controls(text)` |
| `st_byte_order_mark_length(text, most_bytes)` | `utf8_measure_byte_order_mark(text, most_bytes)` |
| `is_cut = st_end_cut_text(text, size, length)` | `str_end_cut_text(text, size, length)` stays, and gives nothing. Ask what `snprintf()` returned: `length < 0` or `length >= size` |

The compiler finds nothing here:

- **An array for a number that is a plain `char *`,** such as a parameter, can be too small. Version
  5 refused it. Now gcc and clang warn about an array that they see, and the program has to know the
  rest.
- **A `NULL` is `STR_BAD_ARGUMENT`.** Version 5 said `ST_NUMBER_WRONG`, as for a text that is no
  number.
- **`STR_NO_MEMORY` and `STR_TOO_LARGE` have other numbers** than before. The names say what they
  said.
- **A yes or no is a `bool`.** `str_is_empty()` and the other questions gave 1 or 0. Compile the
  program again: one that was compiled with the old header reads the answer wrongly.
- **`str_copy_optional_text()` gives a status.** 0 is still the good answer, and has the name
  `STR_OK`.
- **A decimal number of up to 127 characters needs no memory,** also in a language with a comma. So
  `STR_NO_MEMORY` comes for a longer number only.

The reader is gone: `struct st_reader` and its nine functions. It was made for one caller, which
needs it no more. What it did takes a line or two with a `const char *rest` of the program:

| Version 5 | Version 6 |
|---|---|
| `st_reader_start(&reader, text)`, `st_reader_rest(&reader)`, `st_reader_character(&reader)` | `rest = text`, `rest` and `*rest` |
| `st_reader_step(&reader)` | `rest++`, in front of the closing zero byte only |
| `st_reader_skip_blanks(&reader)` | a loop over the characters from 1 to 32 |
| `st_reader_take_text(&reader, text)` | `str_text_after(rest, text)`, which gives the place behind the text, or `NULL` |
| `st_reader_take_double(&reader, &value)` | `length = strspn(rest, "0123456789+-.eE")` and `str_parse_double_characters(rest, length, &value)`. After `STR_OK`, go on at `&rest[length]` |
| `st_reader_take_characters(&reader, count)` | `str_copy_characters(rest, count)`, when `memchr(rest, 0, count)` finds no end of the text |
| `st_reader_take_between(&reader, first, last)` | `strchr()` for the last mark, and `str_copy_characters()` for what stands in front of it |

`str_take_line()` stays in `str_reader.h`.

**New in version 6.5,** and nothing has to change for it: `str_is_same_in_any_case()` compares two
texts without regard to capitals. It can take the place of `strncasecmp()` and of a loop over
`tolower()`. Both follow the language of the program, so in Turkish the letters I and i differ.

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
