#include "system_time.h"
#include "input.h"
#include <avr/interrupt.h>
#include <avr/io.h>

// Stores milliseconds elapsed since system_time_init() is called.
static volatile uint32_t system_ms = 0;

/**
 * TIMER1_COMPA_vect:
 * ------------------
 * Interrupt handler for Timer 1 compare match A.
 *
 * Increments the millisecond system counter each time the timer reaches
 * the compare value.
 */
ISR(TIMER1_COMPA_vect)
{
    system_ms++;
    button_sample_isr(system_ms);
}

/**
 * system_time_init()
 * ------------------
 * Initialises Timer 1 to generate an interrupt every millisecond.
 *
 * Sets Timer1 to CTC mode with a prescaler of 64 and a compare value of
 * 124 (for an 8 MHz clock) so that TIMER1_COMPA_vect triggers at a
 * 1 ms interval. The compare match interrupt is enabled to update the
 * system time counter.
 */
void system_time_init(void)
{
    uint8_t saved = SREG;
    cli(); // Disable global interrupts during initialisation.
    system_ms = 0;
    TCNT1 = 0;

    // Clear control registers A and B.
    TCCR1A = 0;
    TCCR1B = 0;

    TCCR1B |= (1 << WGM12); // Set CTC mode.
    OCR1A = 124; // Set compare value to 124.
    TIMSK1 |= (1 << OCIE1A); // Enable compare match A interrupt
    TCCR1B |= (1 << CS11) | (1 << CS10); // Set prescalar to 64

    SREG = saved;
}

/**
 * get_system_time()
 * -----------------
 * Returns the number of milliseconds elapsed since system_time_init() was
 * called.
 *
 * Returns: Millisecond tick count
 */
uint32_t get_system_time(void)
{
    uint32_t ms;
    uint8_t saved = SREG;
    cli(); // Disable global interrupts to avoid partial read of system_ms.
    ms = system_ms;
    SREG = saved; // Preserve the caller's interrupt state, including in ISRs.
    return ms;
}