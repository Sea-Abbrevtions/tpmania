#ifndef DISPLAY_H
#define DISPLAY_H

#include "game_state.h"
#include "song.h"
#include <stdint.h>

#define HIT_RATING_DISPLAY_MS 500

// Structs
typedef struct {
    uint8_t startRow;
    uint8_t numRows;
} SongDisplayInfo;

// Extern Global Variables
extern const char* ratingText[];

// Function Prototypes
void calculate_song_display_info(SongDisplayInfo* info);
void update_song_selection_highlight(int8_t selectedIndex, int8_t previousIndex);
void draw_eeprom_song_details(void);
void draw_main_menu(uint8_t selectedItem);
void draw_timing_settings_page(UserConfig* config);
void draw_song_details(GameSequence* sequence);
void draw_song_selection_menu(int8_t selectedIndex);
void draw_main_menu_header(void);
void update_display(GameContext* game);
void update_hit_rating_display(GameContext* game);

#endif