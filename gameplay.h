#ifndef GAMEPLAY_H
#define GAMEPLAY_H

#include "game_state.h"
#include <stdint.h>

// Hold States
#define HOLD_STATE_NONE 0
#define HOLD_STATE_ACTIVE 1
#define HOLD_STATE_FAILED 2

// Function Prototypes
void prepare_gameplay(GameContext* game, uint32_t firstBeatTime);
uint8_t arcade_led_on(const GameContext* game, uint8_t lane, uint32_t now);
uint8_t beat_led_on(const GameContext* game, uint32_t now);
void advance_note_highway(GameContext* game, const GameSequence* sequence);
void process_button_input(GameContext* game, GameSequence* sequence);

void handle_playing_state(GameContext* game, uint32_t timeNow,
    uint32_t* nextBeatTime, uint32_t* currentBeatTime,
    uint32_t msPerBeat, uint8_t* gameStarted,
    uint8_t* beatLedOn);

void handle_game_over_state(GameContext* game, uint8_t menuPress,
    uint8_t* mainMenuSelection);

#endif