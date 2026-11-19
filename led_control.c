#include "led_control.h"
#include "gameplay.h"
#include "hardware_config.h"
#include "led.h"
#include "system_time.h"
#include <avr/io.h>
#include <string.h>

/* update_led_matrix()
 * -------------------
 * Function updates the LED matrix with current game state.
 *
 * matrix: A 2D array which represents the state of the LED matrix.
 */
void update_led_matrix(uint8_t matrix[NUM_ROW_LED_MATRIX][NUM_COL_LED_MATRIX])
{
    clear_all();
    for (uint8_t col = 0; col < NUM_COL_LED_MATRIX; col++) {
        for (uint8_t row = 0; row < NUM_ROW_LED_MATRIX; row++) {
            uint16_t ledIndex = col * NUM_ROW_LED_MATRIX + row;
            uint8_t noteVal = matrix[row][col];
            uint8_t r = 0;
            uint8_t g = 0;
            uint8_t b = 0;
            if (noteVal == 1) { // Tap note
                if (col == 0) {
                    r = 255; // Red column
                } else if (col == 1) {
                    g = 255; // Green column
                } else if (col == 2) {
                    b = 255; // Blue column
                } else if (col == 3) {
                    r = 255;
                    g = 255; // Yellow column
                }
            } else if (noteVal == 2) { // Hold note
                r = 255;
                g = 255;
                b = 255; // White for hold note
            }
            set_pixel(ledIndex, r, g, b);
        }
    }
    show();
}

/* init_led_matrix_with_beats()
 * ----------------------------
 * Function populates the entire LED matrix with the first 16 beats from the
 * song sequence at the start of the game.
 *
 * game: A pointer to the GameContext struct.
 */
void init_led_matrix_with_beats(GameContext* game)
{
    uint16_t beatCount = get_playing_song_beat_count();

    uint16_t beatsToLoad;
    if (beatCount < NUM_ROW_LED_MATRIX) {
        beatsToLoad = beatCount;
    } else {
        beatsToLoad = NUM_ROW_LED_MATRIX;
    }

    // Clear the buffer to ensure a clean slate
    memset(game->ledMatrixBuff, 0, sizeof(game->ledMatrixBuff));

    // Load beats so that beat 0 is at the bottom
    for (uint16_t i = 0; i < beatsToLoad; i++) {
        uint8_t unpackedNotes[NUM_BUTTONS];
        uint8_t packedBeat = get_playing_song_beat(i);
        unpack_byte_to_notes(packedBeat, unpackedNotes);

        // Calculate the correct row index from the bottom up
        int rowIndex = HIT_ZONE_ROW - i;
        if (rowIndex >= 0) {
            memcpy(game->ledMatrixBuff[rowIndex], unpackedNotes, NUM_COL_LED_MATRIX);
        }
    }

    update_led_matrix(game->ledMatrixBuff);
}

/* turn_off_button_leds()
 * ----------------------
 * Function turns off the 4 LEDs within the arcade buttons.
 */
void turn_off_button_leds(void)
{
    R_BUTTON_LED_PORT &= ~(1 << R_BUTTON_LED_PIN);
    G_BUTTON_LED_PORT &= ~(1 << G_BUTTON_LED_PIN);
    B_BUTTON_LED_PORT &= ~(1 << B_BUTTON_LED_PIN);
    Y_BUTTON_LED_PORT &= ~(1 << Y_BUTTON_LED_PIN);
}

/* calculate_song_display_info()
 * ----------------
 * Function clears the LED matrix and buttons LEDs.
 *
 */
void clear_led_matrix(GameContext* game)
{
    memset(game->ledMatrixBuff, 0, sizeof(game->ledMatrixBuff));
    memset(game->buttonLedBuff, 0,
        sizeof(game->buttonLedBuff)); // Also clear button LEDs
    update_led_matrix(game->ledMatrixBuff);
    turn_off_button_leds(); // Turn off physical button LEDs
}

/* update_button_leds()
 * --------------------
 * Function controls the LED within the arcade buttons.
 *
 * game: A pointer to GameContext struct which contians the state of notes.
 * sequence: A pointer to GameSequence struct.
 */
void update_button_leds(GameContext* game, GameSequence* sequence)
{
    (void)sequence;
    uint32_t timeNow = get_system_time();
    for (int i = 0; i < NUM_BUTTONS; i++) {
        bool shouldLight = arcade_led_on(game, i, timeNow);

        // Set the appropriate LED
        switch (i) {
        case 0: // Red
            if (shouldLight) {
                R_BUTTON_LED_PORT |= (1 << R_BUTTON_LED_PIN);
            } else {
                R_BUTTON_LED_PORT &= ~(1 << R_BUTTON_LED_PIN);
            }
            break;
        case 1: // Green
            if (shouldLight) {
                G_BUTTON_LED_PORT |= (1 << G_BUTTON_LED_PIN);
            } else {
                G_BUTTON_LED_PORT &= ~(1 << G_BUTTON_LED_PIN);
            }
            break;
        case 2: // Blue
            if (shouldLight) {
                B_BUTTON_LED_PORT |= (1 << B_BUTTON_LED_PIN);
            } else {
                B_BUTTON_LED_PORT &= ~(1 << B_BUTTON_LED_PIN);
            }
            break;
        case 3: // Yellow
            if (shouldLight) {
                Y_BUTTON_LED_PORT |= (1 << Y_BUTTON_LED_PIN);
            } else {
                Y_BUTTON_LED_PORT &= ~(1 << Y_BUTTON_LED_PIN);
            }
            break;
        }
    }
}