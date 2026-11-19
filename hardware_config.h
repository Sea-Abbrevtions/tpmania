#ifndef HARDWARE_CONFIG_H
#define HARDWARE_CONFIG_H

#define F_CPU 8000000UL

// Arcade Button Pins
#define BUTTON_PORT PORTD
#define BUTTON_DDR DDRD
#define BUTTON_PIN_IN PIND
#define R_BUTTON_PIN PD2
#define G_BUTTON_PIN PD3
#define B_BUTTON_PIN PD4
#define Y_BUTTON_PIN PD5

// Menu Button Pins
#define MENU_BUTTON_PORT PORTB
#define MENU_BUTTON_DDR DDRB
#define MENU_BUTTON_PIN PINB
#define UP_BUTTON_PIN PB0
#define DOWN_BUTTON_PIN PB1
#define SELECT_BUTTON_PIN PB2
#define BACK_BUTTON_PIN PB3

// Arcade Button LED Pins
#define R_BUTTON_LED_DDR DDRB
#define R_BUTTON_LED_PORT PORTB
#define R_BUTTON_LED_PIN PB6
#define G_BUTTON_LED_DDR DDRB
#define G_BUTTON_LED_PORT PORTB
#define G_BUTTON_LED_PIN PB7
#define B_BUTTON_LED_DDR DDRB
#define B_BUTTON_LED_PORT PORTB
#define B_BUTTON_LED_PIN PB5
#define Y_BUTTON_LED_DDR DDRB
#define Y_BUTTON_LED_PORT PORTB
#define Y_BUTTON_LED_PIN PB4

// Beat LED Pin
#define BEAT_LED_DDR DDRD
#define BEAT_LED_PORT PORTD
#define BEAT_LED_PIN PD7

// Hardware Dimensions
#define NUM_ROW_LED_MATRIX 16
#define NUM_COL_LED_MATRIX 4
#define NUM_BUTTONS 4
#define HIT_ZONE_ROW (NUM_ROW_LED_MATRIX - 1)

#endif