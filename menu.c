#include "menu.h"
#include "audio_detection.h"
#include "display.h"
#include "eeprom.h"
#include "gameplay.h"
#include "lcd.h"
#include "mcu-pc-io.h"
#include "song.h"
#include "system_time.h"
#include <avr/pgmspace.h>
#include <string.h>

/* handle_pc_communication()
 * -------------------------
 * Function handles communication from the GUI via UART. It reads a single
 * character command to trigger actions like loading a song into RAM ('S'),
 * updating timing windows ('T'), or saving a song to EEPROM ('E').
 *
 * game: A pointer to the GameContext struct, to be updated with settings
 *       received from the GUI.
 */
void handle_pc_communication(GameContext* game)
{
    char c = uart_read_char();
    if (c == 0) {
        return;
    }
    if (c == 'S') {
        // uart_flush_rx();
        //  Load song to RAM;
        memset(&currentSong, 0, sizeof(currentSong));
        load_song_data(&currentSong);
        load_sequence_data(&currentSong);
        ramSongLoaded = true;
    } else if (c == 'T') {
        // Load timing windows
        TimingConfig windows = game->config.timing;
        load_timing_windows(&windows);
        game->config.timing = windows;
        save_setting_to_eeprom(&game->config);
    } else if (c == 'E') {
        // uart_flush_rx();
        //  Save to EEPROM
        memset(&currentSong, 0, sizeof(currentSong));
        load_song_data(&currentSong);
        load_sequence_data(&currentSong);
        save_sequence_to_eeprom(&currentSong);
        ramSongLoaded = false;
    } else if (c == 'B') {
        // uart_flush_rx();
        memset(&currentSong, 0, sizeof(currentSong));
        load_song_data(&currentSong);
        load_sequence_data(&currentSong);
        ramSongLoaded = true;
        save_sequence_to_eeprom(&currentSong);
    } else if (c == 'L') {
        // Send data to PC
        char key = 0;
        while (key == 0) {
            key = uart_read_char();
        }
        // process_sending_to_pc(&currentSong, &game->config, key);
    }
}

/* handle_main_menu_state()
 * ------------------------
 * Function handles the navigation and selection logic for the main menu state.
 * It also listens to commands form the GUI.
 *
 * game: A pointer to GameContext struct.
 * menuPress: A bitmask of pressed menu buttons.
 * mainMenuSelection: A pointer to the variable tracking the currently
 *                    highlighted menu item.
 */
void handle_main_menu_state(GameContext* game, uint8_t menuPress,
    uint8_t* mainMenuSelection)
{
    bool selectionChanged = false;
    uint8_t numMenuItems = 2;
    // handle_pc_communication(game);
    // Process GUI commands
    process_command(&currentSong, &(game->config).timing, &(game->config));
    if (menuPress & (1 << 0)) { // Up
        if (*mainMenuSelection == 0) {
            *mainMenuSelection = numMenuItems - 1; // Wrap to bottom
        } else {
            (*mainMenuSelection)--;
        }
        selectionChanged = true;
    }
    if (menuPress & (1 << 1)) { // Down
        *mainMenuSelection = (*mainMenuSelection + 1) % numMenuItems;
        selectionChanged = true;
    }
    // Only redraw menu if selection changed
    if (selectionChanged) {
        draw_main_menu(*mainMenuSelection);
    }
    if (menuPress & (1 << 2)) { // Select
        if (*mainMenuSelection == 0) { // Start Game
            game->state = SONG_SELECTION_STATE;
            // draw_song_selection_menu(0); // Start with first song selected
        } else if (*mainMenuSelection == 1) { // Settings
            game->state = SETTINGS_STATE;
            draw_timing_settings_page(&game->config);
        }
    }
}

/* handle_settings_state()
 * -----------------------
 * Function handles the logic for settings screen.
 *
 * game: A pointer to GameContext struct.
 * menuPress: A bitmask of pressed menu buttons.
 * mainMenuSelection: A pointer to the variable tracking the previously
 *                    highlighted menu item.
 */
void handle_settings_state(GameContext* game, uint8_t menuPress,
    uint8_t* mainMenuSelection)
{
    if (menuPress & (1 << 3)) { // Back
        game->state = MAIN_MENU_STATE;
        draw_main_menu_header();
        draw_main_menu(*mainMenuSelection);
    }
}

/* handle_song_selection_state()
 * -----------------------------
 * Function handles the logic for song selection screen.
 *
 * game: A pointer to GameContext struct.
 * menuPress: A bitmask of pressed menu buttons.
 * mainMenuSelection: A pointer to the variable tracking the previously
 *                    highlighted menu item.
 * selectedSongIndex: A pointer to the variable tracking the currently
 *                    highlighted song.
 */
void handle_song_selection_state(GameContext* game, uint8_t menuPress,
    uint8_t* mainMenuSelection,
    int8_t* selectedSongIndex,
    int8_t* viewingSongIndex)
{
    static int8_t lastSelectedIndex = -1;
    static uint8_t lastState = 255; // Track when we enter this state

    // Reset tracking when state is first entered
    if (game->state == SONG_SELECTION_STATE && lastState != SONG_SELECTION_STATE) {
        lastSelectedIndex = *selectedSongIndex;
        draw_song_selection_menu(*selectedSongIndex);
        lastState = SONG_SELECTION_STATE;
    }

    bool selectionChanged = false;

    if (menuPress & (1 << 0)) { // Up button
        (*selectedSongIndex)--;
        if (*selectedSongIndex < 0) {
            *selectedSongIndex = NUM_SONG_SLOTS - 1; // Wrap to bottom
        }
        selectionChanged = true;
    }
    if (menuPress & (1 << 1)) { // Down button
        (*selectedSongIndex)++;
        if (*selectedSongIndex >= NUM_SONG_SLOTS) {
            *selectedSongIndex = 0; // Wrap to top
        }
        selectionChanged = true;
    }

    if (selectionChanged) {
        update_song_selection_highlight(*selectedSongIndex, lastSelectedIndex);
        lastSelectedIndex = *selectedSongIndex;
    }

    if (menuPress & (1 << 3)) { // Back button
        lastState = MAIN_MENU_STATE;
        game->state = MAIN_MENU_STATE;
        draw_main_menu_header();
        draw_main_menu(*mainMenuSelection);
        // Clear LED matrix when leaving song selection
        clear_led_matrix(game);
    }

    if (menuPress & (1 << 2)) { // Select button
        lastState = SONG_DETAILS_STATE;
        *viewingSongIndex = *selectedSongIndex;

        if (*selectedSongIndex == 3) { // EEPROM song
            // Draw details directly from EEPROM without touching currentSong
            playingFromEEPROM = true;
            draw_eeprom_song_details();
        } else {
            // RAM or hardcoded song
            playingFromEEPROM = false;
            get_song_metadata(*selectedSongIndex, &currentSong);
            draw_song_details(&currentSong);
        }

        // Display LED preview for the selected song
        init_led_matrix_with_beats(game);

        audio_arm_start();
        game->state = SONG_DETAILS_STATE;
    }
}

/* handle_song_details_state()
 * ---------------------------
 * Function handles the logic for song details state with support for both
 * starting the game with the push button or audio detection.
 *
 * game: A pointer to GameContext struct.
 * menuPress: A bitmask of pressed menu buttons.
 * mainMenuSelection: A pointer to the variable tracking the previously
 *                    highlighted menu item.
 * msPerBeat: A pointer which stores the song's beat duration.
 * nextBeatTime: A pointer to the variable which stores the time of next beat.
 * gameStarted: A pointer to the flag which indicated if the game has started.
 * beatLedOn: A pointer to a flag tracing the state of the beat LED.
 */
void handle_song_details_state(GameContext* game, uint8_t menuPress,
    int8_t selectedSongIndex, uint32_t* msPerBeat,
    uint32_t* nextBeatTime, uint8_t* gameStarted,
    uint8_t* beatLedOn, int8_t* viewingSongIndex, uint32_t* currentBeatTime)
{
    static uint8_t lastGameState = 255; // Tracker for state entry

    if (lastGameState != SONG_DETAILS_STATE) {
        lastGameState = SONG_DETAILS_STATE;
    }

    // Detect Select button press
    bool manualStart = (menuPress & (1 << 2));

    uint32_t triggerTime = get_system_time();
    bool audioStart = audio_take_start(&triggerTime);
    if (manualStart) triggerTime = get_system_time();

    // Start game on either button press or audio trigger
    if (manualStart || audioStart) {
        audio_cancel_start();
        if (selectedSongIndex == 3) {
            playingFromEEPROM = true;
            uint16_t bpm = load_song_bpm_from_eeprom();
            if (bpm > 0) {
                uint16_t offset = load_song_offset_from_eeprom();
                init_game_state(game);
                *msPerBeat = 60000 / bpm;
                uint32_t startTime = triggerTime + offset;
                *nextBeatTime = startTime;
                *currentBeatTime = startTime;
                *gameStarted = 0;
                *beatLedOn = 0;
                prepare_gameplay(game, startTime);

                game->state = PLAYING_STATE;

                lastGameState = PLAYING_STATE;
            }
        } else {
            playingFromEEPROM = false;
            get_song_metadata(selectedSongIndex, &currentSong);
            if (currentSong.bpm > 0) {
                init_game_state(game);
                *msPerBeat = 60000 / currentSong.bpm;
                //*nextBeatTime = get_system_time();
                uint32_t startTime = triggerTime + currentSong.offsetMs;
                *nextBeatTime = startTime;
                *currentBeatTime = startTime;
                *gameStarted = 0;
                *beatLedOn = 0;
                prepare_gameplay(game, startTime);

                game->state = PLAYING_STATE;

                lastGameState = PLAYING_STATE;
            }
        }
    }

    if (menuPress & (1 << 3)) { // Back button
        audio_cancel_start();
        game->state = SONG_SELECTION_STATE;

        lastGameState = SONG_SELECTION_STATE;

        // Clear LED matrix when going back
        clear_led_matrix(game);
        // Reset the playing source flag
        playingFromEEPROM = false;
    }
}
