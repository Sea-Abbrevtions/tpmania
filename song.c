#include <avr/pgmspace.h>
#include "song.h"
#include "eeprom.h"
#include <string.h>

// Global variable definitions
bool ramSongLoaded = false;
GameSequence currentSong;
bool playingFromEEPROM = false;

/* get_song_title()
 * ----------------
 * Function gets the title of a song based on its index in the song list.
 *
 * i: Index of song in song list.
 *
 * Returns; A pointer to a string containing the song title.
 */
const char* get_song_title(int i)
{
    const char* song_titles[NUM_SONG_SLOTS] = { "Song 1", "Song 2", "Song 3",
        "EEPROM Song" };
    const char* ram_titles[NUM_SONG_SLOTS] = { "RAM Song", "Song 2", "Song 3",
        "EEPROM Song" };
    if (ramSongLoaded) {
        return ram_titles[i];
    } else {
        return song_titles[i];
    }
}

/* get_playing_song_bpm()
 * ---------------------
 * Gets BPM from currently playing song (RAM or EEPROM)
 */
uint16_t get_playing_song_bpm(void)
{
    if (playingFromEEPROM) {
        return load_song_bpm_from_eeprom();
    } else {
        return currentSong.bpm;
    }
}

/* get_playing_song_beat_count()
 * -----------------------------
 * Gets beat count from currently playing song (RAM or EEPROM)
 */
uint16_t get_playing_song_beat_count(void)
{
    if (playingFromEEPROM) {
        return load_song_beat_count_from_eeprom();
    } else {
        return currentSong.beatCount;
    }
}

/* get_playing_song_beat()
 * -----------------------
 * Gets a specific beat from currently playing song (RAM or EEPROM)
 */
uint8_t get_playing_song_beat(uint16_t index)
{
    if (playingFromEEPROM) {
        return load_song_beat_from_eeprom(index);
    } else {
        return currentSong.packed_sequence[index];
    }
}

/* pack_notes_to_byte()
 * --------------------
 * Function packs 4 (2 bits each) note values into a single byte.
 * Bit layout: [Note 3][Note 2][Note 1][Note 0]
 *
 * notes: An array of 4 unsigned 8 bit integer.
 *
 * Returns: An 8 bit integer with the 4 notes packed into it.
 */
uint8_t pack_notes_to_byte(const uint8_t notes[NUM_BUTTONS])
{
    uint8_t packedByte = 0;
    packedByte |= (notes[0] & 0x03);
    packedByte |= (notes[1] & 0x03) << 2;
    packedByte |= (notes[2] & 0x03) << 4;
    packedByte |= (notes[3] & 0x03) << 6;
    return packedByte;
}

/* unpack_byte_to_notes()
 * ----------------------
 * Function unpacks a byte of packed note back into an array of four note value.
 *
 * packedByte: 8 bit integer which contains the packed note data.
 * notes: A pointer to an array of 4 unsigned 8 bit integers to be populated
 *          with unpacked note values.
 */
void unpack_byte_to_notes(uint8_t packedByte, uint8_t* notes)
{
    notes[0] = (packedByte >> 0) & 0x03;
    notes[1] = (packedByte >> 2) & 0x03;
    notes[2] = (packedByte >> 4) & 0x03;
    notes[3] = (packedByte >> 6) & 0x03;
}

/* create_song_1()
 * ---------------
 * Function creates a GameSequence struct with hardcoded metadata and note data
 * for a hardcoded song.
 *
 * sequence: A pointer to GameSequence struct to be filled with song data.
 */
void create_song_1(GameSequence* sequence)
{
    sequence->offsetMs = 0;
    strcpy_P(sequence->songName, PSTR("Reallllllllly looooooooooooong"));
    strcpy_P(sequence->artistName, PSTR("Reallllllllly looooooooooooong"));
    strcpy_P(sequence->difficulty, PSTR("Easy"));
    sequence->bpm = 120;
    sequence->beatCount = 16;
    uint8_t notes[16][NUM_BUTTONS] = {
        { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 },
        { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 },
        { 1, 1, 0, 0 }, { 0, 0, 1, 1 }, { 1, 1, 0, 0 }, { 0, 0, 1, 1 },
        { 1, 0, 1, 0 }, { 0, 1, 0, 1 }, { 1, 0, 1, 0 }, { 0, 1, 0, 1 }
    };
    for (int i = 0; i < sequence->beatCount; i++) {
        sequence->packed_sequence[i] = pack_notes_to_byte(notes[i]);
    }
}

/* create_song_2()
 * ---------------
 * Function creates a GameSequence struct with hardcoded metadata and note data
 * for a hardcoded song.
 *
 * sequence: A pointer to GameSequence struct to be filled with song data.
 */
void create_song_2(GameSequence* sequence)
{
    sequence->offsetMs = 0;
    strcpy_P(sequence->songName, PSTR("Hold Test"));
    strcpy_P(sequence->artistName, PSTR("Team 7"));
    strcpy_P(sequence->difficulty, PSTR("Hard"));
    sequence->bpm = 120;
    sequence->beatCount = 20;
    uint8_t notes[20][NUM_BUTTONS] = {
        { 0, 0, 0, 0 }, { 1, 0, 0, 0 }, { 1, 0, 0, 0 },
        { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
        { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 2, 0, 0 },
        { 0, 2, 0, 0 }, { 0, 2, 0, 0 }, { 0, 2, 0, 0 },
        { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
        { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
        { 0, 0, 0, 0 }, { 0, 0, 0, 1 } /*{2,0,0,0}, {2,0,0,0}, {2,0,0,0}, {0,0,0,0},
                                       {0,2,0,0}, {0,2,0,0}, {0,2,0,0}, {0,2,0,0},
                                       {0,0,2,0}, {0,0,2,0}, {0,0,2,0}, {0,0,0,0},
                                       {0,0,0,2}, {0,0,0,2}, {0,0,0,2}, {0,0,0,0}*/
    };
    for (int i = 0; i < sequence->beatCount; i++) {
        sequence->packed_sequence[i] = pack_notes_to_byte(notes[i]);
    }
}

/* create_song_3()
 * ---------------
 * Function creates a GameSequence struct with hardcoded metadata and note data
 * for a hardcoded song.
 *
 * sequence: A pointer to GameSequence struct to be filled with song data.
 */
void create_song_3(GameSequence* sequence)
{
    sequence->offsetMs = 0;
    strcpy_P(sequence->songName, PSTR("Song 3"));
    strcpy_P(sequence->artistName, PSTR("Team 7"));
    strcpy_P(sequence->difficulty, PSTR("meadium"));
    sequence->bpm = 180;
    sequence->beatCount = 16;
    uint8_t notes[16][NUM_BUTTONS] = {
        { 1, 0, 1, 0 }, { 0, 1, 0, 0 }, { 1, 0, 1, 0 }, { 0, 1, 0, 0 },
        { 1, 0, 1, 0 }, { 0, 1, 0, 0 }, { 1, 0, 1, 0 }, { 0, 1, 0, 0 },
        { 0, 1, 0, 1 }, { 1, 0, 0, 0 }, { 0, 1, 0, 1 }, { 1, 0, 0, 0 },
        { 0, 1, 0, 1 }, { 1, 0, 0, 0 }, { 0, 1, 0, 1 }, { 1, 0, 0, 0 }
    };
    for (int i = 0; i < sequence->beatCount; i++) {
        sequence->packed_sequence[i] = pack_notes_to_byte(notes[i]);
    }
}

/* get_song_metadata()
 * -------------------
 * Function loads song metadata for a given song index. It can load from
 * hardcoded songs, song loaded into RAM or from EEPROM.
 *
 * index: The index of song to load.
 * sequence: A pointer to GameSequence struct to be filled with song data.
 */
void get_song_metadata(int8_t index, GameSequence* sequence)
{
    if (index < 3) {
        // Checks if RAM song should be used for slot index 0.
        if (index == 0 && ramSongLoaded) {
            memcpy(sequence, &currentSong, sizeof(GameSequence));
        } else {
            // Load hardcoded test songs.
            switch (index) {
            case 0:
                create_song_1(sequence);
                break;
            case 1:
                create_song_2(sequence);
                break;
            case 2:
                create_song_3(sequence);
                break;
            }
        }
    } else {
        // load_sequence_from_eeprom(sequence);
        load_song_name_from_eeprom(sequence->songName);
        load_song_artist_from_eeprom(sequence->artistName);
        sequence->bpm = load_song_bpm_from_eeprom();
        load_song_difficulty_from_eeprom(sequence->difficulty);
        sequence->offsetMs = load_song_offset_from_eeprom();
        sequence->beatCount = load_song_beat_count_from_eeprom();
    }
}