#ifndef MENU_H
#define MENU_H

#include "game_state.h"
#include <stdint.h>

// Function Prototypes
void clear_led_matrix(GameContext* game);
void init_led_matrix_with_beats(GameContext* game);
void handle_pc_communication(GameContext* game);
void handle_main_menu_state(GameContext* game, uint8_t menuPress, uint8_t* mainMenuSelection);
void handle_settings_state(GameContext* game, uint8_t menuPress, uint8_t* mainMenuSelection);
void handle_song_selection_state(GameContext* game, uint8_t menuPress,
    uint8_t* mainMenuSelection, int8_t* selectedSongIndex, int8_t* viewingSongIndex);
void handle_song_details_state(GameContext* game, uint8_t menuPress,
    int8_t selectedSongIndex, uint32_t* msPerBeat,
    uint32_t* nextBeatTime, uint8_t* gameStarted,
    uint8_t* beatLedOn, int8_t* viewingSongIndex,
    uint32_t* currentBeatTime);

#endif