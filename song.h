#ifndef SONG_H
#define SONG_H

#include "game_setting.h" // For GameSequence
#include <stdbool.h>
#include <stdint.h>

#define NUM_SONGS 3
#define NUM_SONG_SLOTS 4

// Global song variables
extern bool ramSongLoaded;
extern GameSequence currentSong;
extern bool playingFromEEPROM;

// Function Prototypes
const char* get_song_title(int i);
void get_song_metadata(int8_t index, GameSequence* sequence);
uint16_t get_playing_song_bpm(void);
uint16_t get_playing_song_beat_count(void);
uint8_t get_playing_song_beat(uint16_t index);
uint8_t pack_notes_to_byte(const uint8_t notes[NUM_BUTTONS]);
void unpack_byte_to_notes(uint8_t packedByte, uint8_t* notes);

#endif