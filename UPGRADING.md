# Upgrading libstr

What a program has to change for each new major version of libstr, with the newest first.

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
