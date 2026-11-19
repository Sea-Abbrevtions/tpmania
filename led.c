#define F_CPU 8000000UL
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

#define ROWS      16
#define COLS      4
#define NUM_LEDS  (ROWS * COLS)

#define WS_PORT   PORTD
#define WS_DDR    DDRD
#define WS_PIN    6          

#define T1H 700
#define T1L 600
#define T0H 350
#define T0L 800
#define NS_PER_SEC     1000000000L
#define NS_PER_CYCLE   (NS_PER_SEC / F_CPU)
#define NS_TO_CYCLES(n) ((n) / NS_PER_CYCLE)

// --- CORRECTED: Minimal Interrupt Disabling ---
static inline void ws_send_bit(uint8_t bitVal) {
    // Disable interrupts for the absolute minimum time required.
    uint8_t s = SREG;
    cli();

    if (bitVal) { // 1 bit
        asm volatile(
            "sbi %[port], %[bit] \n\t"
            ".rept %[onCycles] \n\t" "nop \n\t" ".endr \n\t"
            "cbi %[port], %[bit] \n\t"
            ".rept %[offCycles] \n\t" "nop \n\t" ".endr \n\t"
            :: [port] "I" (_SFR_IO_ADDR(WS_PORT)), [bit] "I" (WS_PIN),
               [onCycles] "I" (NS_TO_CYCLES(T1H) - 2),
               [offCycles] "I" (NS_TO_CYCLES(T1L) - 2)
        );
    } else { // 0 bit
        asm volatile(
            "sbi %[port], %[bit] \n\t"
            ".rept %[onCycles] \n\t" "nop \n\t" ".endr \n\t"
            "cbi %[port], %[bit] \n\t"
            ".rept %[offCycles] \n\t" "nop \n\t" ".endr \n\t"
            :: [port] "I" (_SFR_IO_ADDR(WS_PORT)), [bit] "I" (WS_PIN),
               [onCycles] "I" (NS_TO_CYCLES(T0H) - 2),
               [offCycles] "I" (NS_TO_CYCLES(T0L) - 2)
        );
    }

    // Re-enable interrupts immediately.
    SREG = s;
}

static inline void ws_send_byte(uint8_t byte) {
    for (uint8_t i = 0; i < 8; i++) {
        ws_send_bit((byte & 0x80) != 0);
        byte <<= 1;
    }
}

// --- CORRECTED: No longer needs to disable interrupts here. ---
static inline void ws_send(const uint8_t *data, uint16_t len_bytes) {
    while (len_bytes--) ws_send_byte(*data++);
    _delay_us(80); // Latch delay
}

static uint8_t leds[NUM_LEDS * 3];
static uint8_t BRIGHT = 32;

static inline uint8_t scale(uint8_t x) {
    return (uint16_t)x * BRIGHT / 255;
}

uint16_t index_linear(uint8_t row, uint8_t col) {
    return (uint16_t)col * ROWS + row;
}

void set_pixel(uint16_t i, uint8_t r, uint8_t g, uint8_t b) {
    if (i >= NUM_LEDS) return;
    leds[3*i + 0] = scale(g);
    leds[3*i + 1] = scale(r);
    leds[3*i + 2] = scale(b);
}

void clear_all(void) {
    memset(leds, 0, sizeof(leds));
}

void show(void) {
    ws_send(leds, sizeof(leds));
}

void fill_row(uint8_t row, uint8_t r, uint8_t g, uint8_t b) {
    if (row >= ROWS) return;
    for (uint8_t c=0; c<COLS; c++) {
        uint16_t i = index_linear(row, c);
        set_pixel(i, r, g, b);
    }
}

void fill_all(uint8_t r, uint8_t g, uint8_t b) {
    for (uint16_t i=0; i<NUM_LEDS; i++) set_pixel(i, r, g, b);
}
