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
 * @file str_question.h
 * @brief Short questions about a text, and about a list of texts, and the word behind a number.
 *
 * No array has more than PTRDIFF_MAX bytes. A count that went below 0, as in
 * argument_count - option_count, is above that, and no text is read then. The answer is the one for
 * an array that is NULL: false, or 0.
 */

#ifndef STR_QUESTION_H
#define STR_QUESTION_H

#include <stdbool.h>
#include <stddef.h>

/**
 * Tell whether there is nothing to read: no text at all, or an empty one.
 *
 * @param const char *text
 *   The text, or NULL.
 *
 * @return bool
 *   True for NULL and for "". A blank is something to read.
 */
bool str_is_empty(const char *text);

/**
 * Tell whether some characters are the same as a whole other text: the name in "--name=value", for
 * example, or a cell of a line.
 *
 * @param const char *text
 *   The characters. They need no closing zero byte, and more may follow.
 * @param size_t length
 *   How many there are.
 * @param const char *expected
 *   The other text, with its closing zero byte.
 *
 * @return bool
 *   True when both have the same bytes and the same length; false also when one of them is NULL.
 */
bool str_is_same_text(const char *text, size_t length, const char *expected);

/**
 * Tell the same without regard to capitals: "NAME" and "Name" are the same as "name".
 *
 * Only the letters A to Z are the same as a to z, whatever language the program has set. Every
 * other byte has to be the same, so a capital letter with an accent differs from its small one.
 *
 * @param const char *text
 *   The characters. They need no closing zero byte, and more may follow.
 * @param size_t length
 *   How many there are.
 * @param const char *expected
 *   The other text, with its closing zero byte. It may have capitals too.
 *
 * @return bool
 *   True when both have the same length, and differ in the case of these letters at most; false
 *   also when one of them is NULL.
 */
bool str_is_same_in_any_case(const char *text, size_t length, const char *expected);

/**
 * Tell what follows the beginning of a text: "12" for "after-12" and "after-".
 *
 * @param const char *text
 *   The text, or NULL.
 * @param const char *beginning
 *   What it should begin with. Every text begins with the empty one.
 *
 * @return const char*
 *   The place in the text right behind the beginning, which is the closing zero byte when nothing
 *   follows. NULL when the text begins with something else, or one of the two is NULL. So the
 *   result can be the text of the next call, and only the last one has to be looked at.
 */
const char* str_text_after(const char *text, const char *beginning);

/**
 * Choose the word that stands behind a number: "1 row", but "0 rows" and "2 rows".
 *
 * It also takes two endings, such as "" and "s", or two verbs, such as "is" and "are". Neither text
 * is read or copied, so the answer is one of the two pointers, also when that one is NULL.
 *
 * @param size_t count
 *   The number.
 * @param const char *one
 *   The word for 1.
 * @param const char *many
 *   The word for every other number, also for 0.
 *
 * @return const char*
 *   One of the two. There is nothing to free.
 *
 * @see https://pubs.opengroup.org/onlinepubs/9799919799/functions/gettext.html
 *   ngettext() of POSIX.1-2024, which also looks for the words of another language.
 */
const char* str_choose_plural(size_t count, const char *one, const char *many);

/**
 * Tell whether an array has a text at each of its places. An empty text is one.
 *
 * @param const char *const *texts
 *   The array.
 * @param size_t count
 *   How many places it has.
 *
 * @return bool
 *   True when none of them is NULL, also when it has no places. False also when the array is NULL
 *   and should have some, and for more places than an array can have.
 */
bool str_are_given(const char *const *texts, size_t count);

/**
 * Tell whether a text is in an array of texts, and where.
 *
 * @param const char *text
 *   The text to look for.
 * @param const char *const *texts
 *   The array. A place may be NULL: no text is found there.
 * @param size_t *place_out
 *   Receives the first place that has the same text, counted from 0. It stays as it is when there
 *   is none. NULL when only the answer counts.
 * @param size_t count
 *   How many places the array has.
 *
 * @return bool
 *   True when it is there; false also when the text or the array is NULL, and for more places than
 *   an array can have.
 */
bool str_has_text(const char *text, const char *const *texts, size_t *place_out, size_t count);

/**
 * Count the texts of a list that ends with NULL, as argv does.
 *
 * The NULL has to be there. Without one, the count goes on behind the list, and no compiler finds
 * that mistake. AddressSanitizer finds it when the program runs.
 *
 * @param const char *const *texts
 *   The list. An empty text is one, too.
 *
 * @return size_t
 *   How many texts stand in front of the first NULL; 0 when the list itself is NULL.
 */
size_t str_count_texts(const char *const *texts);

/**
 * Count the different texts of an array: 2 for "red", "blue" and "red".
 *
 * Each text is compared with the ones before it, up to the first that is the same. So a long array
 * of texts that are all different takes a while.
 *
 * @param const char *const *texts
 *   The array. A place may be NULL: it has no text, and isn't counted.
 * @param size_t count
 *   How many places it has.
 *
 * @return size_t
 *   How many different texts there are; 0 when the array is NULL, and for more places than an array
 *   can have.
 */
size_t str_count_different_texts(const char *const *texts, size_t count);

/**
 * Count the edits that turn one text into another. Each edit adds, drops or changes one character.
 * So a program can find the word that a user probably meant: the one with the fewest edits.
 *
 * It is the distance of Levenshtein, 1966, by the method of Wagner and Fischer. A character is a
 * byte here, so a letter with an accent counts as the two that it has in UTF-8.
 *
 * @see https://doi.org/10.1145/321796.321811
 *   Wagner, R. A. and Fischer, M. J. (1974). The String-to-String Correction Problem. Journal of
 *   the ACM, 21(1), 168-173.
 *
 * @param const char *text
 *   The characters of the first text. They need no closing zero byte, and more may follow.
 * @param size_t length
 *   How many there are.
 * @param const char *expected
 *   The other text, with its closing zero byte.
 * @param size_t *workspace
 *   Room for the numbers in between. What stands there afterwards means nothing.
 * @param size_t room
 *   How many numbers fit. It takes one more than the other text has characters. For an
 *   array, it is sizeof(array) / sizeof(array[0]), and a pointer doesn't know it.
 *
 * @return size_t
 *   The smallest number of edits, which is 0 for the same text. SIZE_MAX when there is too little
 *   room, or a pointer is NULL: no text is further away.
 */
size_t str_count_edits(const char *text, size_t length, const char *expected, size_t *workspace, size_t room);

#endif // STR_QUESTION_H
