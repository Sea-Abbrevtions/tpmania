#ifndef INPUT_H
#define INPUT_H

#include "hardware_config.h"
#include <stdint.h>

#define DEBOUNCE_TIME_MS 40 // Menu buttons.
#define ARCADE_DEBOUNCE_MS 5
#define BUTTON_EVENT_QUEUE_SIZE 16

typedef struct {
    uint32_t timeMs;
    uint8_t button;
    uint8_t pressed;
} ButtonEvent;

void button_sample_isr(uint32_t now);
void button_capture_start(void);
void button_capture_stop(void);
uint8_t button_event_pop(ButtonEvent* event);
uint8_t button_dropped_presses(void);

// Extern Global Variables
extern const uint8_t buttonPinMap[NUM_BUTTONS];

// Function Prototypes
uint8_t button_held_mask(void);
uint8_t button_pressed(void);
uint8_t menu_button_pressed(void);

#endif
