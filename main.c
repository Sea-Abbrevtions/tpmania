#include <avr/interrupt.h>
#include <avr/io.h>

#include "audio_detection.h"
#include "display.h"
#include "gameplay.h"
#include "hardware_config.h"
#include "input.h"
#include "lcd.h"
#include "led.h"
#include "led_control.h"
#include "mcu-pc-io.h"
#include "menu.h"
#include "song.h"
#include "system_time.h"

/* hardware_init()
 * ---------------
 * Function initializes hardware peripherals.
 */
void hardware_init(void)
{
    lcd_init(LCD_DISP_ON);
    WS_DDR |= (1 << WS_PIN);
    BEAT_LED_DDR |= (1 << BEAT_LED_PIN);
    BEAT_LED_PORT &= ~(1 << BEAT_LED_PIN);
    for (int i = 0; i < NUM_BUTTONS; i++) {
        BUTTON_DDR &= ~(1 << buttonPinMap[i]);
        BUTTON_PORT |= (1 << buttonPinMap[i]);
    }
    MENU_BUTTON_DDR &= ~((1 << UP_BUTTON_PIN) | (1 << DOWN_BUTTON_PIN) | (1 << SELECT_BUTTON_PIN) | (1 << BACK_BUTTON_PIN));
    R_BUTTON_LED_DDR |= (1 << R_BUTTON_LED_PIN);
    G_BUTTON_LED_DDR |= (1 << G_BUTTON_LED_PIN);
    B_BUTTON_LED_DDR |= (1 << B_BUTTON_LED_PIN);
    Y_BUTTON_LED_DDR |= (1 << Y_BUTTON_LED_PIN);
}

int main(void)
{
    // Initialize all peripherals
    hardware_init();
    initialise_uart();
    uart_redirect_stdout();
    system_time_init();
    audio_adc_init();

    // Initialize game state and variables
    static GameContext game;
    TimingConfig windows;
    UserConfig config;

    clear_led_matrix(&game);
    turn_off_button_leds();
    init_game_state(&game);
    init_comms(&currentSong, &windows, &config);
    game.state = MAIN_MENU_STATE;
    game.config = config;
    uint8_t mainMenuSelection = 0;
    draw_main_menu_header();
    draw_main_menu(mainMenuSelection);

    // Initialize game timing variable
    uint32_t msPerBeat;
    uint32_t nextBeatTime = 0;
    uint32_t currentBeatTime = 0;
    uint8_t gameStarted = 0;
    uint8_t beatLedOn = 0;
    int8_t selectedSongIndex = 0;
    static int8_t viewingSongIndex = -1;

    static uint8_t lastState = 255;

    sei(); // Enable global interrupts

    while (1) {
        uint32_t timeNow = get_system_time();
        uint8_t menuPress = menu_button_pressed();

        // Process current state
        switch (game.state) {
        case MAIN_MENU_STATE:

            handle_main_menu_state(&game, menuPress, &mainMenuSelection);
            break;

        case SETTINGS_STATE:
            handle_settings_state(&game, menuPress, &mainMenuSelection);
            break;

        case SONG_SELECTION_STATE:
            handle_song_selection_state(&game, menuPress, &mainMenuSelection,
                &selectedSongIndex, &viewingSongIndex);
            break;
        case SONG_DETAILS_STATE:
            handle_song_details_state(&game, menuPress, selectedSongIndex, &msPerBeat,
                &nextBeatTime, &gameStarted, &beatLedOn, &viewingSongIndex, &currentBeatTime);
            break;

        case PLAYING_STATE:
            handle_playing_state(&game, timeNow, &nextBeatTime, &currentBeatTime,
                msPerBeat, &gameStarted, &beatLedOn);
            break;

        case GAME_OVER_STATE:
            handle_game_over_state(&game, menuPress, &mainMenuSelection);
            break;
        }
        if (ramSongLoaded) {
            if (lastState != game.state) {
                // State has changed
                if (game.state == MAIN_MENU_STATE) {
                    enable_comms();
                } else {
                    disable_comms();
                }
                lastState = game.state;
            }
        }
    }
}