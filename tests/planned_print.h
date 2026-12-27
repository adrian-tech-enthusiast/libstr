/**
 * @file planned_print.h
 * @brief Let printf() fail for a number with decimals when a test wants it.
 */

#ifndef PLANNED_PRINT_H
#define PLANNED_PRINT_H

/**
 * Let printf() and its relatives fail from now on for each "%f", also for a long double.
 *
 * It takes glibc, where a program can register its own function for a letter of the format.
 *
 * @return int
 *   0 on success; 1 with another C library, where nothing changes.
 */
int fail_prints(void);

/**
 * Let printf() write each "%f" again.
 */
void allow_prints(void);

#endif // PLANNED_PRINT_H
