#include "gameplay.h"
#include "display.h"
#include "input.h"
#include "lcd.h"
#include "led_control.h"
#include "scoring.h"
#include "song.h"
#include "system_time.h"
#include <avr/pgmspace.h>
#include <stdio.h>
#include <string.h>

#define NO_NOTE UINT16_MAX

static uint8_t note_at(const GameContext* game, uint16_t beat, uint8_t lane)
{
    if (beat >= game->timingBeatCount) return 0;
    return (get_playing_song_beat(beat) >> (2 * lane)) & 3;
}

static uint16_t find_note(const GameContext* game, uint8_t lane, uint16_t from)
{
    while (from < game->timingBeatCount) {
        if (note_at(game, from, lane)) return from;
        from++;
    }
    return NO_NOTE;
}

/* A run of two '2' rows lasts two beat intervals, as in the spec example.
 * Release is at the boundary AFTER the run, also when it ends the sequence. */
static uint16_t after_note(const GameContext* game, uint8_t lane, uint16_t beat)
{
    if (note_at(game, beat, lane) != 2) return beat + 1;
    do { beat++; } while (note_at(game, beat, lane) == 2);
    return beat;
}

void prepare_gameplay(GameContext* game, uint32_t firstBeatTime)
{
    game->gameStartTimeMs = firstBeatTime;
    game->timingBpm = get_playing_song_bpm();
    game->timingBeatCount = get_playing_song_beat_count();
    if (game->timingBeatCount > MAX_BEATS) game->timingBeatCount = MAX_BEATS;
    game->currentBeatIndex = 0;
    for (uint8_t lane = 0; lane < NUM_BUTTONS; lane++) {
        game->nextNoteIndex[lane] = find_note(game, lane, 0);
        game->lastNoteIndex[lane] = NO_NOTE;
        game->holdEndIndex[lane] = NO_NOTE;
        game->holdState[lane] = HOLD_STATE_NONE;
    }
    button_capture_start();
    init_led_matrix_with_beats(game);
}

/* Visual scrolling never consumes a scoring event or declares a miss. */
void advance_note_highway(GameContext* game, const GameSequence* sequence)
{
    (void)sequence;
    memcpy(game->buttonLedBuff, game->ledMatrixBuff[HIT_ZONE_ROW], NUM_BUTTONS);
    memcpy(game->buttonLedState, game->buttonLedBuff, NUM_BUTTONS);
    for (uint8_t row = HIT_ZONE_ROW; row > 0; row--) {
        memcpy(game->ledMatrixBuff[row], game->ledMatrixBuff[row - 1], NUM_BUTTONS);
    }
    uint16_t incoming = game->currentBeatIndex + NUM_ROW_LED_MATRIX;
    for (uint8_t lane = 0; lane < NUM_BUTTONS; lane++) {
        game->ledMatrixBuff[0][lane] = note_at(game, incoming, lane);
    }
    game->currentBeatIndex++;
}

static void consume_note(GameContext* game, uint8_t lane, uint8_t rating, uint32_t now)
{
    uint16_t note = game->nextNoteIndex[lane];
    uint16_t after = after_note(game, lane, note);
    apply_hit_rating(game, rating, now);
    game->lastNoteIndex[lane] = note;
    if (note_at(game, note, lane) == 2) {
        game->holdEndIndex[lane] = after;
        game->holdState[lane] = rating == MISS_HIT ? HOLD_STATE_FAILED : HOLD_STATE_ACTIVE;
    }
    game->nextNoteIndex[lane] = find_note(game, lane, after);
}

static void expire_notes(GameContext* game, uint32_t now)
{
    uint16_t halfPoor = game->config.timing.poorWindow / 2;
    for (uint8_t lane = 0; lane < NUM_BUTTONS; lane++) {
        while (1) {
            uint16_t end = game->holdEndIndex[lane];
            if (end != NO_NOTE && (int32_t)(now - beat_time_ms(game, end)) > halfPoor) {
                apply_hit_rating(game, MISS_HIT, now);
                game->holdEndIndex[lane] = NO_NOTE;
                game->holdState[lane] = HOLD_STATE_NONE;
            }
            uint16_t note = game->nextNoteIndex[lane];
            if (note == NO_NOTE || (int32_t)(now - beat_time_ms(game, note)) <= halfPoor) break;
            consume_note(game, lane, MISS_HIT, now);
        }
    }
}

static void judge_press(GameContext* game, uint8_t lane, uint32_t now)
{
    if (game->holdEndIndex[lane] != NO_NOTE) {
        uint16_t next = game->nextNoteIndex[lane];
        if (game->holdState[lane] == HOLD_STATE_FAILED && next != NO_NOTE &&
            judge_timing(timing_distance(now, beat_time_ms(game, next)), &game->config.timing) != MISS_HIT) {
            // An unstarted hold cannot block the next playable note. Its
            // release is also a miss, and is settled exactly once here.
            apply_hit_rating(game, MISS_HIT, now);
            game->holdEndIndex[lane] = NO_NOTE;
            game->holdState[lane] = HOLD_STATE_NONE;
        } else {
            apply_hit_rating(game, MISS_HIT, now);
            return;
        }
    }
    uint16_t note = game->nextNoteIndex[lane];
    /* Overlapping windows on ONE lane belong to the nearest scheduled start.
     * Ties belong to the earlier note. Already judged notes retain ownership,
     * so a second press cannot be donated to the next overlapping window. */
    while (note != NO_NOTE) {
        uint16_t next = find_note(game, lane, after_note(game, lane, note));
        uint32_t distance = timing_distance(now, beat_time_ms(game, note));
        if (next == NO_NOTE || timing_distance(now, beat_time_ms(game, next)) >= distance ||
            judge_timing(timing_distance(now, beat_time_ms(game, next)), &game->config.timing) == MISS_HIT) break;
        consume_note(game, lane, MISS_HIT, now);
        if (game->holdEndIndex[lane] != NO_NOTE) {
            // The skipped hold also forfeits its release; this press still
            // belongs to the closer upcoming start.
            apply_hit_rating(game, MISS_HIT, now);
            game->holdEndIndex[lane] = NO_NOTE;
            game->holdState[lane] = HOLD_STATE_NONE;
        }
        note = game->nextNoteIndex[lane];
    }
    if (note == NO_NOTE) {
        apply_hit_rating(game, MISS_HIT, now);
        return;
    }
    uint32_t distance = timing_distance(now, beat_time_ms(game, note));
    uint16_t previous = game->lastNoteIndex[lane];
    if (previous != NO_NOTE && timing_distance(now, beat_time_ms(game, previous)) <= distance) {
        apply_hit_rating(game, MISS_HIT, now);
        return;
    }
    uint8_t rating = judge_timing(distance, &game->config.timing);
    if (rating == MISS_HIT) apply_hit_rating(game, MISS_HIT, now);
    else consume_note(game, lane, rating, now);
}

void process_button_input(GameContext* game, GameSequence* sequence)
{
    (void)sequence;
    if (game->songFinished) return;
    ButtonEvent event;
    while (button_event_pop(&event)) {
        expire_notes(game, event.timeMs);
        if (event.pressed) {
            judge_press(game, event.button, event.timeMs);
        } else if (game->holdEndIndex[event.button] != NO_NOTE) {
            uint8_t lane = event.button;
            uint8_t rating = game->holdState[lane] == HOLD_STATE_ACTIVE ?
                judge_timing(timing_distance(event.timeMs, beat_time_ms(game, game->holdEndIndex[lane])), &game->config.timing) : MISS_HIT;
            apply_hit_rating(game, rating, event.timeMs);
            game->holdEndIndex[lane] = NO_NOTE;
            game->holdState[lane] = HOLD_STATE_NONE;
        }
    }
    uint8_t lostPresses = button_dropped_presses();
    while (lostPresses--) apply_hit_rating(game, MISS_HIT, get_system_time());
    // Do not expire a boundary press while its 5 ms debounce is pending.
    expire_notes(game, get_system_time() - ARCADE_DEBOUNCE_MS);
}

static int32_t approximate_beat(const GameContext* game, uint32_t now)
{
    int32_t elapsed = (int32_t)(now - game->gameStartTimeMs);
    return elapsed < 0 ? -1 : (int32_t)((uint32_t)elapsed * game->timingBpm / 60000UL);
}

uint8_t arcade_led_on(const GameContext* game, uint8_t lane, uint32_t now)
{
    if (!game->timingBpm || game->songFinished) return 0;
    int32_t current = approximate_beat(game, now);
    int32_t halfOk = game->config.timing.okWindow / 2;
    for (int32_t beat = current - 1; beat <= current + 1; beat++) {
        if (beat < 0 || beat >= game->timingBeatCount) continue;
        uint8_t note = note_at(game, beat, lane);
        if (note == 1 && timing_distance(now, beat_time_ms(game, beat)) <= (uint32_t)halfOk) return 1;
        if (note == 2 && (int32_t)(now - beat_time_ms(game, beat)) >= -halfOk &&
            (int32_t)(now - beat_time_ms(game, beat + 1)) <= halfOk) return 1;
    }
    return 0;
}

uint8_t beat_led_on(const GameContext* game, uint32_t now)
{
    if (!game->timingBpm || game->songFinished) return 0;
    int32_t current = approximate_beat(game, now);
    for (int32_t beat = current - 1; beat <= current + 1; beat++) {
        if (beat >= 0 && beat <= game->timingBeatCount && timing_distance(now, beat_time_ms(game, beat)) <= 50) return 1;
    }
    return 0;
}

void handle_playing_state(GameContext* game, uint32_t timeNow,
    uint32_t* nextBeatTime, uint32_t* currentBeatTime,
    uint32_t msPerBeat, uint8_t* gameStarted, uint8_t* beatLedOn)
{
    (void)msPerBeat;
    timeNow = get_system_time();
    process_button_input(game, &currentSong);
    uint8_t matrixChanged = 0;
    while (game->currentBeatIndex < game->timingBeatCount &&
        (int32_t)(timeNow - beat_time_ms(game, game->currentBeatIndex)) >= 0) {
        *currentBeatTime = beat_time_ms(game, game->currentBeatIndex);
        advance_note_highway(game, &currentSong);
        *gameStarted = 1;
        matrixChanged = 1;
    }
    *nextBeatTime = beat_time_ms(game, game->currentBeatIndex);
    if (!game->songFinished && (int32_t)(timeNow - beat_time_ms(game, game->timingBeatCount)) >= 0) {
        uint8_t pending = 0;
        for (uint8_t lane = 0; lane < NUM_BUTTONS; lane++) {
            if (game->nextNoteIndex[lane] != NO_NOTE || game->holdEndIndex[lane] != NO_NOTE) pending = 1;
        }
        if (!pending) {
            game->songFinished = 1;
            game->songEndTime = timeNow;
            button_capture_stop();
        }
    }
    *beatLedOn = beat_led_on(game, timeNow);
    if (*beatLedOn) BEAT_LED_PORT |= 1 << BEAT_LED_PIN;
    else BEAT_LED_PORT &= ~(1 << BEAT_LED_PIN);
    update_button_leds(game, &currentSong);
    if (matrixChanged) update_led_matrix(game->ledMatrixBuff);
    // Start the beat/input work before doing OLED I/O. Clear one text row per
    // pass instead of blocking the first beat on a whole-display clear.
    if (game->gameplayUiStage < 4) {
        lcd_gotoxy(0, game->gameplayUiStage);
        switch (game->gameplayUiStage++) {
        case 0: lcd_puts_p(PSTR("Score:              ")); break;
        case 1: lcd_puts_p(PSTR("Combo:              ")); break;
        default: lcd_puts_p(PSTR("                    ")); break;
        }
    } else {
        update_display(game);
        update_hit_rating_display(game);
    }
    if (game->songFinished && (uint32_t)(timeNow - game->songEndTime) > 1000) game->state = GAME_OVER_STATE;
}

/* handle_game_over_state()
 * ------------------------
 * Function handles the logic for game over state. It displays the final score
 * and combo count.
 *
 * game: A pointer to GameContext struct.
 * menuPress: A bitmask of pressed menu buttons.
 * mainMenuSelection: A pointer to the variable tracking the previously
 *                    highlighted menu item.
 */
void handle_game_over_state(GameContext* game, uint8_t menuPress,
    uint8_t* mainMenuSelection)
{
    static bool gameOverScreenDrawn = false;
    if (!gameOverScreenDrawn) {
        clear_led_matrix(game);
        turn_off_button_leds();
        BEAT_LED_PORT &= ~(1 << BEAT_LED_PIN);
        lcd_clrscr();
        lcd_gotoxy(0, 0);
        lcd_puts_p(PSTR("Game Over!"));
        char buffer[32];
        lcd_gotoxy(0, 1);
        snprintf_P(buffer, sizeof(buffer), PSTR("Score: %ld"), (long)game->score);
        lcd_puts(buffer);
        lcd_gotoxy(0, 2);
        snprintf_P(buffer, sizeof(buffer), PSTR("Combo: %d"), game->combo);
        lcd_puts(buffer);
        lcd_gotoxy(0, 3);
        lcd_puts_p(PSTR("Press <S> for menu"));
        gameOverScreenDrawn = true;
    }
    // Return to main menu
    if (menuPress & (1 << 2)) { // Select button
        game->state = MAIN_MENU_STATE;
        draw_main_menu_header();
        draw_main_menu(*mainMenuSelection);
        gameOverScreenDrawn = false;
    }
}
