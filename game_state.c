#include "game_state.h"
#include "eeprom.h"
#include "scoring.h"
#include <string.h>

/* init_game_state()
 * -----------------
 * Function resets the gameContext struct to its initial state.
 *
 * gameContext: A pointer to the GameContext struct
 */
void init_game_state(GameContext* gameContext)
{
    gameContext->state = MAIN_MENU_STATE;
    gameContext->currentBeatIndex = 0;
    gameContext->score = 0;
    gameContext->combo = 0;
    gameContext->lastScore = -1;
    gameContext->lastCombo = -1;
    gameContext->gameStartTimeMs = 0;
    gameContext->timingBpm = 0;
    gameContext->timingBeatCount = 0;
    memset(gameContext->nextNoteIndex, 0xff, sizeof(gameContext->nextNoteIndex));
    memset(gameContext->lastNoteIndex, 0xff, sizeof(gameContext->lastNoteIndex));
    memset(gameContext->holdEndIndex, 0xff, sizeof(gameContext->holdEndIndex));
    memset(gameContext->ledMatrixBuff, 0, sizeof(gameContext->ledMatrixBuff));
    memset(gameContext->buttonLedBuff, 0, sizeof(gameContext->buttonLedBuff));
    memset(gameContext->buttonLedState, 0, sizeof(gameContext->buttonLedState));
    memset(gameContext->holdState, 0, sizeof(gameContext->holdState));

    // uint8_t settingLoadSuccess =
    load_setting_from_eeprom(&gameContext->config);
    /*
    if (!settingLoadSuccess) {
        init_default_config(&gameContext->config);
        save_setting_to_eeprom(&gameContext->config);
    }
     */
    gameContext->songFinished = 0;
    gameContext->songEndTime = 0;
    gameContext->gracePeriod = 300;
    gameContext->lastHitRating = -1;
    gameContext->hitRatingDisplayStart = 0;
    gameContext->gameplayUiStage = 0;
}

/* init_default_config()
 * ---------------------
 * Function sets the default timing window values for hit detection. These
 * values are used if the user hasn't set any values from the GUI.
 */
void init_default_config(UserConfig* config)
{
    config->timing.perfectWindow = 200;
    config->timing.goodWindow = 300;
    config->timing.okWindow = 400;
    config->timing.poorWindow = 500;
    config->volume = 50;
}
