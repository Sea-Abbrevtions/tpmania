#ifndef GAME_SETTING_H
#define GAME_SETTING_H

#include <stdint.h>

#define NUM_BUTTONS 4
#define MAX_BEATS 300
#define MAX_SONG_NAME_LEN 64
#define MAX_ARTIST_NAME_LEN 64
#define MAX_DIFFICULTY_LEN 10
#define SONG_LENGTH_STRING_LEN 6

// Type definitions
typedef struct {
    uint8_t notes[NUM_BUTTONS];
} Beat;

typedef struct {
    char songName[MAX_SONG_NAME_LEN];
    char artistName[MAX_ARTIST_NAME_LEN];
    char difficulty[MAX_DIFFICULTY_LEN];
    uint16_t bpm;
    uint16_t offsetMs;
    uint16_t beatCount;
    char songLength[SONG_LENGTH_STRING_LEN];
    uint8_t packed_sequence[MAX_BEATS];
    // Beat sequence[MAX_BEATS];
} GameSequence;

typedef struct {
    uint16_t perfectWindow;
    uint16_t goodWindow;
    uint16_t okWindow;
    uint16_t poorWindow;
} TimingConfig;

typedef struct {
    TimingConfig timing;
    uint8_t volume;
} UserConfig;

#endif /* GAME_SETTING_H */
