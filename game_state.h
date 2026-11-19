#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "game_setting.h"
#include "hardware_config.h"
#include <stdint.h>

// Game states
#define MAIN_MENU_STATE 0
#define SONG_SELECTION_STATE 1
#define SONG_DETAILS_STATE 2
#define PLAYING_STATE 3
#define GAME_OVER_STATE 4
#define SETTINGS_STATE 5
#define PAUSED_STATE 6

// Game Context Struct
typedef struct {
    uint8_t state;
    uint32_t currentBeatIndex;
    int32_t score;
    uint16_t combo;
    int32_t lastScore;
    int lastCombo;
    uint32_t gameStartTimeMs; // Scheduled time of sequence beat zero.
    uint16_t timingBpm;
    uint16_t timingBeatCount;
    uint16_t nextNoteIndex[NUM_BUTTONS];
    uint16_t lastNoteIndex[NUM_BUTTONS];
    uint16_t holdEndIndex[NUM_BUTTONS];
    uint8_t ledMatrixBuff[NUM_ROW_LED_MATRIX][NUM_COL_LED_MATRIX];
    uint8_t buttonLedBuff[NUM_COL_LED_MATRIX];
    uint8_t buttonLedState[NUM_COL_LED_MATRIX];
    uint8_t holdState[NUM_COL_LED_MATRIX];
    UserConfig config;
    uint8_t songFinished;
    uint32_t songEndTime;
    uint32_t gracePeriod;
    int8_t lastHitRating;
    uint32_t hitRatingDisplayStart;
    uint8_t gameplayUiStage;
} GameContext;

// Function Prototypes
void init_game_state(GameContext* gameContext);
void init_default_config(UserConfig* config);

#endif
