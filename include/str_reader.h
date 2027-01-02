/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file str_reader.h
 * @brief Read a text line by line, from its start to its end.
 */

#ifndef STR_READER_H
#define STR_READER_H

/**
 * Take the next line from a text, without a copy: the text is cut at the line's end.
 *
 * A line ends with "\n", which becomes the closing zero byte of the line. A "\r" before it is part
 * of the line.
 *
 * A text ends at its first zero byte, and so do its lines: a line behind a zero byte is not taken,
 * and when a zero byte stands before a line end, the text is treated as ended there. What is left
 * then is what stands before the first zero byte.
 *
 * When there is no line, what is left tells why: it is empty when every line was taken. Otherwise
 * it is a last line without a line end. Take that one as it is, or refuse it, because a file that
 * was cut off looks like that.
 *
 * @param char **rest
 *   What is left of the text. It moves behind the line, or stays where it is when there is no line.
 *   Keep the start of the text in another pointer: freeing rest after lines were taken frees a
 *   place in the middle of the block, not the block. Free the start when the text came from the
 *   allocator.
 *
 * @return char*
 *   The line, in the place where it stood. NULL when no "\n" is left before the first zero byte, or
 *   when rest or the text is NULL.
 */
char* str_take_line(char **rest);

#endif // STR_READER_H
