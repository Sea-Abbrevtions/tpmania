#ifndef SYSTEM_TIME_H
#define SYSTEM_TIME_H

#include <stdint.h>

/**
 * system_time_init()
 * Initialises Timer 1 to generate an interrupt every millisecond.
 *
 * Must be called before get_system_time().
 */
void system_time_init(void);

/**
 * get_system_time()
 * Returns the number of milliseconds elapsed since system_time_init() was
 * called.
 *
 * Returns: Millisecond tick count.
 */
uint32_t get_system_time(void);

#endif /* SYSTEM_TIME_H */