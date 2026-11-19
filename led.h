#ifndef LED_H
#define LED_H

#include <avr/io.h>
#include <util/delay.h>
#include <avr/interrupt.h>

#define F_CPU 8000000UL

#define WS_PORT   PORTD
#define WS_DDR    DDRD
#define WS_PIN    6

#define ROWS      4
#define COLS      16
#define NUM_LEDS  (ROWS*COLS)

#define NUM_ROW_LED_MATRIX 16
#define NUM_COL_LED_MATRIX 4
#define NUM_BUTTONS 4
#define T1H 700
#define T1L 600
#define T0H 350
#define T0L 800
#define NS_PER_SEC     1000000000L
#define NS_PER_CYCLE   (NS_PER_SEC / F_CPU)
#define NS_TO_CYCLES(n) ((n) / NS_PER_CYCLE)

extern uint8_t BRIGHT;
void set_pixel(uint16_t i, uint8_t r, uint8_t g, uint8_t b);
void clear_all(void);
void show(void);
void fill_row(uint8_t row, uint8_t r, uint8_t g, uint8_t b);
void fill_all(uint8_t r, uint8_t g, uint8_t b);

#endif // LED_H
