#ifndef AUDIO_DETECTION_H
#define AUDIO_DETECTION_H

// #include "game_logic.h"
#include "hardware_config.h"
#include <stdbool.h>
#include <stdint.h>

// Function Prototypes
extern const uint8_t buttonPinMap[NUM_BUTTONS];
extern volatile uint16_t finalVolume;
extern volatile bool audioPresent;
void audio_adc_init(void);
void audio_arm_start(void);
void audio_cancel_start(void);
bool audio_take_start(uint32_t* timeMs);

#endif
