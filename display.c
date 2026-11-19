#include "display.h"
#include "eeprom.h"
#include "lcd.h"
#include "scoring.h"
#include "system_time.h"
#include <avr/pgmspace.h>
#include <stdio.h>
#include <string.h>

const char* ratingText[] = { "Miss", "Poor", "Ok", "Good!", "Perfect!" };

/* calculate_song_display_info()
 * -----------------------------
 * Function handles the display information for song selection menu and test
 * wrapping for long song titles and artist names onto next line.
 *
 * info: A pointer to an array of SongDisplayInfo structs to be filled with
 * calculated layout for each song.
 */
void calculate_song_display_info(SongDisplayInfo* info)
{
    uint8_t currentRow = 1; // Start after "Select a song:" header

    for (int i = 0; i < NUM_SONG_SLOTS; i++) {
        info[i].startRow = currentRow;
        const char* title = get_song_title(i);

        if (strlen(title) <= 18) { // Fits on one line (20 chars - 2 for "> ")
            info[i].numRows = 1;
        } else {
            info[i].numRows = 2; // Need two lines
        }

        currentRow += info[i].numRows;
    }
}

/* update_song_selection_highlight()
 * ---------------------------------
 * Function updates the visual selection indicator "> " on song selection menu.
 * It removes the indicator from previously selected item and adds it to the
 * newly selected item.
 *
 * selectedIndex: Index of song that's currently selected.
 * previousIndex: Index of song that was previously selected.
 */
void update_song_selection_highlight(int8_t selectedIndex,
    int8_t previousIndex)
{
    SongDisplayInfo displayInfo[NUM_SONG_SLOTS];
    calculate_song_display_info(displayInfo);

    // Clear old selection
    if (previousIndex >= 0) {
        lcd_gotoxy(0, displayInfo[previousIndex].startRow);
        lcd_puts_p(PSTR("  ")); // Remove "> " indicator
    }

    // Set new selection
    lcd_gotoxy(0, displayInfo[selectedIndex].startRow);
    lcd_puts_p(PSTR("> ")); // Add "> " indicator
}

/* draw_eeprom_song_details()
 * --------------------------
 * Function displays EEPROM song details directly without loading into RAM
 */
void draw_eeprom_song_details(void)
{
    lcd_clrscr();
    char buffer[MAX_SONG_NAME_LEN]; // Reuse buffer for each field

    // Display song name
    lcd_gotoxy(0, 0);
    lcd_puts_p(PSTR("Song: "));
    load_song_name_from_eeprom(buffer);
    if (strlen(buffer) <= 14) {
        lcd_puts(buffer);
    } else {
        char firstLine[15];
        strncpy(firstLine, buffer, 14);
        firstLine[14] = '\0';
        lcd_puts(firstLine);
        lcd_gotoxy(0, 1);
        lcd_puts(buffer + 14);
    }

    // Display artist
    uint8_t artistRow;
    if (strlen(buffer) > 14) {
        artistRow = 2;
    } else {
        artistRow = 1;
    }
    lcd_gotoxy(0, artistRow);
    lcd_puts_p(PSTR("Artist: "));
    load_song_artist_from_eeprom(buffer);
    if (strlen(buffer) <= 12) {
        lcd_puts(buffer);
    } else {
        char firstLine[13];
        strncpy(firstLine, buffer, 12);
        firstLine[12] = '\0';
        lcd_puts(firstLine);
        lcd_gotoxy(0, artistRow + 1);
        lcd_puts(buffer + 12);
    }

    uint8_t nextRow = artistRow + 1;
    if (strlen(buffer) > 12) {
        nextRow++;
    }

    // Display BPM, length, difficulty
    uint16_t bpm = load_song_bpm_from_eeprom();
    uint16_t beatCount = load_song_beat_count_from_eeprom();
    char lengthStr[SONG_LENGTH_STRING_LEN];
    load_song_length_from_eeprom(lengthStr);
    /*uint32_t totalMs = (uint32_t)beatCount * 60000 / bpm;
    uint16_t totalSecs = (totalMs + 500) / 1000;
    uint8_t min = totalSecs / 60;
    uint8_t sec = totalSecs % 60;*/

    snprintf_P(buffer, sizeof(buffer), PSTR("BPM: %u"), bpm);
    lcd_gotoxy(0, nextRow);
    lcd_puts(buffer);
    snprintf_P(buffer, sizeof(buffer), PSTR("Len: %s"), lengthStr);
    lcd_gotoxy(0, nextRow + 1);
    lcd_puts(buffer);

    load_song_difficulty_from_eeprom(buffer);
    char diffBuffer[32];
    snprintf_P(diffBuffer, sizeof(diffBuffer), PSTR("Difficulty: %s"), buffer);
    lcd_gotoxy(0, nextRow + 2);
    lcd_puts(diffBuffer);

    lcd_gotoxy(0, 7);
    lcd_puts_p(PSTR("Press <B> to go back"));
}

/* draw_main_menu()
 * ----------------
 * Functions draws the main menu with selection indicator "> ".
 *
 * selectedItem: The index of menu item to highlight.
 */
void draw_main_menu(uint8_t selectedItem)
{
    lcd_gotoxy(0, 2);
    if (selectedItem == 0) {
        lcd_puts_p(PSTR("> Start Game!"));
    } else {
        lcd_puts_p(PSTR("  Start Game!"));
    }
    lcd_gotoxy(0, 3);
    if (selectedItem == 1) {
        lcd_puts_p(PSTR("> Settings"));
    } else {
        lcd_puts_p(PSTR("  Settings"));
    }
}

/* draw_timing_settings_page()
 * ---------------------------
 * Function display the set timing window values on the OLED display.
 *
 * config: A pointer to the UserConfig struct containing the timing window
 *          settings.
 */
void draw_timing_settings_page(UserConfig* config)
{
    lcd_clrscr();
    char buffer[20];
    lcd_gotoxy(0, 0);
    lcd_puts_p(PSTR("Timing Windows:"));
    snprintf_P(buffer, sizeof(buffer), PSTR("Perfect!: %ums"),
        config->timing.perfectWindow);
    lcd_gotoxy(0, 1);
    lcd_puts(buffer);
    snprintf_P(buffer, sizeof(buffer), PSTR("Good!: %ums"), config->timing.goodWindow);
    lcd_gotoxy(0, 2);
    lcd_puts(buffer);
    snprintf_P(buffer, sizeof(buffer), PSTR("OK: %ums"), config->timing.okWindow);
    lcd_gotoxy(0, 3);
    lcd_puts(buffer);
    snprintf_P(buffer, sizeof(buffer), PSTR("Poor: %ums"), config->timing.poorWindow);
    lcd_gotoxy(0, 4);
    lcd_puts(buffer);
    snprintf_P(buffer, sizeof(buffer), PSTR("Miss: +%ums"), config->timing.poorWindow);
    lcd_gotoxy(0, 5);
    lcd_puts(buffer);
    lcd_gotoxy(0, 6);
    lcd_puts_p(PSTR("Press <B> to go back"));
}

/* draw_song_details()
 * ------------------
 * Function displays song details with text wrapping for long song titles and
 * artist names.
 *
 * sequence: A pointer to GameSequence struct which contains the song data.
 */
void draw_song_details(GameSequence* sequence)
{
    lcd_clrscr();
    char buffer[32];

    // Display song name with wrapping
    lcd_gotoxy(0, 0);
    lcd_puts_p(PSTR("Song: "));

    if (strlen(sequence->songName) <= 14) {
        // Fits on same line
        lcd_puts(sequence->songName);
    } else {
        // Need to wrap to next line
        char firstLine[15];
        strncpy(firstLine, sequence->songName, 14);
        firstLine[14] = '\0';
        lcd_puts(firstLine);

        // Continue on next line
        lcd_gotoxy(0, 1);
        lcd_puts(sequence->songName + 14);
    }

    // Display artist name with wrapping
    uint8_t artistRow;
    if (strlen(sequence->songName) > 14) {
        artistRow = 2;
    } else {
        artistRow = 1;
    }
    lcd_gotoxy(0, artistRow);
    lcd_puts_p(PSTR("Artist: "));

    if (strlen(sequence->artistName) <= 12) {
        // Fits on same line
        lcd_puts(sequence->artistName);
    } else {
        // Wrap to next line
        char firstLine[13];
        strncpy(firstLine, sequence->artistName, 12);
        firstLine[12] = '\0';
        lcd_puts(firstLine);

        // Continue on next line
        lcd_gotoxy(0, artistRow + 1);
        lcd_puts(sequence->artistName + 12);
    }

    // Calculate starting row for remaining info
    uint8_t nextRow = artistRow + 1;
    if (strlen(sequence->artistName) > 12) {
        nextRow++;
    }

    char lengthStr[SONG_LENGTH_STRING_LEN];
    load_song_length_from_eeprom(lengthStr);
    snprintf_P(buffer, sizeof(buffer), PSTR("BPM: %u"), sequence->bpm);
    lcd_gotoxy(0, nextRow);
    lcd_puts(buffer);
    snprintf_P(buffer, sizeof(buffer), PSTR("Len: %s"), sequence->songLength);
    lcd_gotoxy(0, nextRow + 1);
    lcd_puts(buffer);

    snprintf_P(buffer, sizeof(buffer), PSTR("Difficulty: %s"), sequence->difficulty);
    lcd_gotoxy(0, nextRow + 2);
    lcd_puts(buffer);

    // Back instruction on last available row
    lcd_gotoxy(0, 7);
    lcd_puts_p(PSTR("Press <B> to go back"));
}

/* draw_song_selection_menu()
 * --------------------------
 * Function draws the song selection menu with all available songs.
 *
 * selectedIndex: he index of song to highlight with the "> " .
 */
void draw_song_selection_menu(int8_t selectedIndex)
{
    lcd_clrscr();
    lcd_gotoxy(0, 0);
    lcd_puts_p(PSTR("Select a song:"));

    SongDisplayInfo displayInfo[NUM_SONG_SLOTS];
    calculate_song_display_info(displayInfo);

    for (int8_t i = 0; i < NUM_SONG_SLOTS; i++) {
        const char* title = get_song_title(i);
        uint8_t startRow = displayInfo[i].startRow;

        // First line with selection indicator
        lcd_gotoxy(0, startRow);
        if (i == selectedIndex) {
            lcd_puts_p(PSTR("> "));
        } else {
            lcd_puts_p(PSTR("  "));
        }

        if (strlen(title) <= 18) {
            // Fits on one line
            lcd_puts(title);
        } else {
            // Need to wrap - first line
            char firstLine[19];
            strncpy(firstLine, title, 18);
            firstLine[18] = '\0';
            lcd_puts(firstLine);

            // Second line (continuation)
            lcd_gotoxy(0, startRow + 1);
            lcd_puts_p(PSTR("  ")); // Indent continuation line
            lcd_puts(title + 18);
        }
    }
}

/* draw_main_menu_header()
 * -----------------------
 * Function draws the main menu header on the OLED display.
 */
void draw_main_menu_header()
{
    lcd_clrscr();
    lcd_gotoxy(0, 0);
    lcd_puts_p(PSTR("Team 7 - tpmania"));
    lcd_gotoxy(0, 1);
    lcd_puts_p(PSTR("Press <S> to select"));
}

/* update_display()
 * ----------------
 * Function updates the score and combo display only when value changes.
 *
 * game: A pointer to GameContext which contains the latest score and combo
 *      counter value
 */
void update_display(GameContext* game)
{
    char buffer[16];
    if (game->score != game->lastScore) {
        lcd_gotoxy(7, 0); // Position cursor after "Score: "
        snprintf_P(buffer, sizeof(buffer), PSTR("%-7ld"), (long)game->score);
        lcd_puts(buffer);
        game->lastScore = game->score;
    }
    if (game->combo != game->lastCombo) {
        lcd_gotoxy(7, 1); // Position cursor after "Combo: "
        snprintf_P(buffer, sizeof(buffer), PSTR("%-5d"), game->combo);
        lcd_puts(buffer);
        game->lastCombo = game->combo;
    }
}

/* update_hit_rating_display()
 * ---------------------------
 * Function displayes the hit rating text on the OLED display temporarily after
 * each hit.
 *
 * game: A pointer to the GameContext which contains the last hit rating.
 */
void update_hit_rating_display(GameContext* game)
{
    static int8_t lastDisplayRating = -1;
    static uint32_t lastDisplayedHitTime;
    uint32_t now = get_system_time();
    // Check if rating should be displayed
    bool shouldDisplayRating = (game->lastHitRating >= 0) && ((now - game->hitRatingDisplayStart) < HIT_RATING_DISPLAY_MS);
    if (shouldDisplayRating) {
        // Show new rating only if has changed
        if (lastDisplayRating != game->lastHitRating || lastDisplayedHitTime != game->hitRatingDisplayStart) {
            lcd_gotoxy(0, 2);
            lcd_puts_p(PSTR("                ")); // To clear screen
            lcd_gotoxy(0, 2);
            lcd_puts(ratingText[game->lastHitRating]);
            lastDisplayRating = game->lastHitRating;
            lastDisplayedHitTime = game->hitRatingDisplayStart;
        }
    } else {
        // Clear rating display after timeout
        if (lastDisplayRating != -1) {
            lcd_gotoxy(0, 2);
            lcd_puts_p(PSTR("                ")); // To clear screen
            lastDisplayRating = -1;
        }
    }
}
