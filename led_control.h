#ifndef LED_CONTROL_H
#define LED_CONTROL_H

#include "game_state.h"
#include "song.h"
#include <stdint.h>

// Function Prototypes
void init_led_matrix_with_beats(GameContext* game);
void update_led_matrix(uint8_t matrix[NUM_ROW_LED_MATRIX][NUM_COL_LED_MATRIX]);
void turn_off_button_leds(void);
void clear_led_matrix(GameContext* game);
void update_button_leds(GameContext* game, GameSequence* sequence);

#endif
