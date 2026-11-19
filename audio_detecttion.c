#define F_CPU 8000000UL
#include <avr/interrupt.h>
#include <avr/io.h>
#include <stdbool.h>

// #include "game_logic.h"
#include "hardware_config.h"
#include "led.h"
#include "system_time.h"
// Pin Configuration
#define AUDIO_ADC_CHANNEL 3
#define LED_DDR DDRC
#define LED_PORT PORTC
#define LED_PIN PC0

#define DC_BASELINE_SHIFT 6
#define VOLUME_SHIFT 1

#define THRESHOLD_HIGH 17
#define THRESHOLD_LOW 15
// volatile bool debug_print_flag = false;
volatile uint16_t debug_counter = 0;
volatile uint16_t finalVolume = 0;
volatile bool audioPresent = false; // The final digital signal.
static volatile bool startArmed;
static volatile bool startPending;
static volatile uint32_t audioStartTimeMs;

void audio_arm_start(void)
{
    uint8_t saved = SREG;
    cli();
    startPending = false;
    startArmed = true;
    SREG = saved;
}

void audio_cancel_start(void)
{
    uint8_t saved = SREG;
    cli();
    startArmed = startPending = false;
    SREG = saved;
}

bool audio_take_start(uint32_t* timeMs)
{
    uint8_t saved = SREG;
    cli();
    bool pending = startPending;
    if (pending) {
        *timeMs = audioStartTimeMs;
        startPending = false;
    }
    SREG = saved;
    return pending;
}

/* audio_adc_init()
 * ----------------
 * Function initializes the ADC for audio input monitoring on channel 3. It sets
 * the ADC reference voltage to AVCC, enables auto-trigger mode and interrupts,
 * and starts the first conversion.
 */
void audio_adc_init(void)
{
    LED_DDR |= (1 << LED_PIN);
    LED_PORT &= ~(1 << LED_PIN);
    ADMUX = (1 << REFS0) | (1 << MUX1) | (1 << MUX0);
    ADCSRA = (1 << ADEN) | (1 << ADATE) | (1 << ADIE) | (1 << ADPS2) | (1 << ADPS1);
    ADCSRB = 0;
    DIDR0 = (1 << ADC3D);
    ADCSRA |= (1 << ADSC);
}

/* ISR(ADC_vect)
 * -------------
 * Interrupt service routine that processes ADC samples to detect audio
 * presence. Tracks and adjusts DC baseline offset, calculates signal
 * amplitude from baseline, and smooths the amplitude to determine volume.
 * Detects unplugged conditions by checking for extreme ADC values outside the
 * normal operating range (50-973).
 */
ISR(ADC_vect)
{
    static uint16_t dcBaseline = 512; // Average of the DC offset, starts at mid-point (3.3V/2).

    uint16_t sample = ADC;

    // Update the DC baseline
    int16_t baselineDelta = (int16_t)sample - (int16_t)dcBaseline;
    dcBaseline += (baselineDelta >> DC_BASELINE_SHIFT);

    // Calculate the signal deviation form baseline
    uint16_t amplitude;
    if (sample > dcBaseline) {
        amplitude = sample - dcBaseline;
    } else {
        amplitude = dcBaseline - sample;
    }

    // Smooth amplitude value to represent volume
    int16_t volumeDelta = (int16_t)amplitude - (int16_t)finalVolume;
    finalVolume += (volumeDelta >> VOLUME_SHIFT);

    if (audioPresent == false) {
        if (finalVolume > THRESHOLD_HIGH && sample >= 50 && sample <= 973) {
            audioPresent = true;
            // Latch the FIRST onset while armed. A 1 ms beep can end before
            // the main loop polls again; its timestamp must survive that.
            if (startArmed) {
                audioStartTimeMs = get_system_time();
                startPending = true;
                startArmed = false;
            }
            LED_PORT |= (1 << LED_PIN); // Turn LED ON
        }
    } else {
        if (finalVolume < THRESHOLD_LOW) {
            audioPresent = false;
            LED_PORT &= ~(1 << LED_PIN); // Turn LED OFF
        }
    }

    if (sample < 50 || sample > 973) { // Extreme values indicate unplugged
        audioPresent = false;
        LED_PORT &= ~(1 << LED_PIN);
        return; // Skip normal processing
    }
}
