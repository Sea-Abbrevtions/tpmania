#include "eeprom.h"
#include "game_setting.h"
#include "game_state.h"
#include "scoring.h"
#include "hardware_config.h"
#include <avr/eeprom.h>
#include <stddef.h>
#include <string.h>
#include <util/delay.h>

/**
 * save_setting_to_eeprom():
 * ------------------------
 * @config: Pointer to user configuration data.
 *
 * Writes the user configuration to EEPROM and sets a magic number
 * to indicate valid stored data.
 */
void save_setting_to_eeprom(const UserConfig* config)
{
    eeprom_write_block((const void*)config, EEPROM_USER_SETTING_ADDR,
        sizeof(UserConfig));
    eeprom_write_byte(EEPROM_SETTINGS_MAGIC_ADDR, EEPROM_SETTINGS_MAGIC_NUM);
}

/**
 * load_setting_from_eeprom():
 * ---------------------------
 * @config: Pointer to struct where the loaded data will be stored.
 *
 * Loads user configuration from EEPROM if the magic number is valid.
 *
 * Returns: 1 if valid data was loaded, otherwise 0.
 */
uint8_t load_setting_from_eeprom(UserConfig* config)
{
    uint8_t magicNum = eeprom_read_byte(EEPROM_SETTINGS_MAGIC_ADDR);
    if (magicNum == EEPROM_SETTINGS_MAGIC_NUM) {
        eeprom_read_block((void*)config, EEPROM_USER_SETTING_ADDR,
            sizeof(UserConfig));
        if (timing_config_valid(&config->timing)) return 1;
    }
    init_default_config(config);
    return 0;
}

/**
 * save_sequence_to_eeprom():
 * --------------------------
 * @sequence: Pointer to game sequence data.
 *
 * Writes the game sequence struct to EEPROM and sets a magic number
 * to indicate valid stored data.
 */
void save_sequence_to_eeprom(const GameSequence* sequence)
{
    eeprom_write_block((const void*)sequence, EEPROM_GAME_SEQUENCE_ADDR,
        sizeof(GameSequence));
    eeprom_write_byte(EEPROM_SEQUENCE_MAGIC_ADDR, EEPROM_SEQUENCE_MAGIC_NUM);
}

/**
 * load_sequence_from_eeprom():
 * ----------------------------
 * @sequence: Pointer to struct where the loaded sequence will be stored.
 *
 * Loads game sequence data from EEPROM if the magic number is valid.
 *
 * Returns: 1 if valid data was loaded, otherwise 0.
 */
uint8_t load_sequence_from_eeprom(GameSequence* sequence)
{
    uint8_t magicNum = eeprom_read_byte(EEPROM_SEQUENCE_MAGIC_ADDR);
    if (magicNum == EEPROM_SEQUENCE_MAGIC_NUM) {
        eeprom_read_block((void*)sequence, EEPROM_GAME_SEQUENCE_ADDR,
            sizeof(GameSequence));
        return 1;
    }
    return 0;
}

/**
 * clear_song_eeprom_region():
 * ---------------------------
 * Clears the EEPROM region used for storing song data and invalidates
 * the stored sequence by resetting the magic number.
 */
void clear_song_eeprom_region(void)
{
    eeprom_update_byte(EEPROM_SEQUENCE_MAGIC_ADDR, 0xFF);
    for (uint16_t i = 0; i < sizeof(GameSequence); i++) {
        eeprom_update_byte((uint8_t*)(EEPROM_GAME_SEQUENCE_ADDR + i), 0xFF);
    }
}

/**
 * save_song_name_to_eeprom():
 * ---------------------------
 * @name: Pointer to a null-terminated string containing the song name.
 *
 * Writes the song name field of the GameSequence struct to EEPROM.
 */
void save_song_name_to_eeprom(const char* name)
{
    eeprom_update_block((const void*)name,
        (uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, songName),
        MAX_SONG_NAME_LEN);
}

/**
 * save_song_artist_to_eeprom():
 * -----------------------------
 * @artist: Pointer to a null-terminated string containing the artist name.
 *
 * Writes the artist name field of the GameSequence struct to EEPROM.
 */
void save_song_artist_to_eeprom(const char* artist)
{
    eeprom_update_block((const void*)artist,
        (uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, artistName),
        MAX_ARTIST_NAME_LEN);
}

/**
 * save_song_bpm_to_eeprom():
 * --------------------------
 * @bpm: Beats per minute value to store.
 *
 * Writes the BPM field of the GameSequence struct to EEPROM.
 */
void save_song_bpm_to_eeprom(uint16_t bpm)
{
    eeprom_update_word((uint16_t*)((uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, bpm)),
        bpm);
}

/**
 * save_song_difficulty_to_eeprom():
 * ---------------------------------
 * @diff: Pointer to difficulty string.
 *
 * Writes the difficulty field of the GameSequence struct to EEPROM.
 */
void save_song_difficulty_to_eeprom(const char* diff)
{
    eeprom_update_block((const void*)diff,
        (uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, difficulty),
        MAX_DIFFICULTY_LEN);
}

/**
 * save_song_offset_to_eeprom():
 * -----------------------------
 * @offset: Offset in milliseconds.
 *
 * Writes the timing offset field of the GameSequence struct to EEPROM.
 */
void save_song_offset_to_eeprom(uint16_t offset)
{
    eeprom_update_word((uint16_t*)((uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, offsetMs)),
        offset);
}

/**
 * save_song_beat_count_to_eeprom():
 * ---------------------------------
 * @beats: Number of beats to store.
 *
 * Writes the beat count field of the GameSequence struct to EEPROM.
 */
void save_song_beat_count_to_eeprom(uint16_t beats)
{
    eeprom_update_word((uint16_t*)((uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, beatCount)),
        beats);
}

/**
 * save_song_beat_to_eeprom():
 * ---------------------------
 * @index: Beat index to update.
 * @beat: Beat value to store.
 *
 * Writes a single beat value to the packed beat sequence in EEPROM if
 * the index is within bounds.
 */
void save_song_beat_to_eeprom(uint16_t index, uint8_t beat)
{
    if (index >= MAX_BEATS) {
        return;
    }
    eeprom_update_byte((uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, packed_sequence) + index,
        beat);
}

/**
 * load_song_name_from_eeprom():
 * -----------------------------
 * @name: Destination buffer for the song name.
 *
 * Loads the song name field from EEPROM into the provided buffer.
 */
void load_song_name_from_eeprom(char* name)
{
    eeprom_read_block((void*)name,
        (uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, songName),
        MAX_SONG_NAME_LEN);
}

/**
 * load_song_artist_from_eeprom():
 * -------------------------------
 * @artist: Destination buffer for the artist name.
 *
 * Loads the artist name field from EEPROM into the provided buffer.
 */
void load_song_artist_from_eeprom(char* artist)
{
    eeprom_read_block((void*)artist,
        (uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, artistName),
        MAX_ARTIST_NAME_LEN);
}

/**
 * load_song_bpm_from_eeprom():
 * ----------------------------
 * Reads and returns the BPM field from the GameSequence struct in EEPROM.
 *
 * Returns: Stored BPM value.
 */
uint16_t load_song_bpm_from_eeprom(void)
{
    return eeprom_read_word((uint16_t*)((uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, bpm)));
}

/**
 * load_song_difficulty_from_eeprom():
 * -----------------------------------
 * @diff: Destination buffer for the difficulty.
 *
 * Loads the difficulty field from EEPROM into the provided buffer.
 */
void load_song_difficulty_from_eeprom(char* diff)
{
    eeprom_read_block((void*)diff,
        (uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, difficulty),
        MAX_DIFFICULTY_LEN);
}

/**
 * load_song_offset_from_eeprom():
 * -------------------------------
 * Reads and returns the timing offset field from EEPROM.
 *
 * Returns: Stored offset in milliseconds.
 */
uint16_t load_song_offset_from_eeprom(void)
{
    return eeprom_read_word((uint16_t*)((uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, offsetMs)));
}

/**
 * load_song_beat_count_from_eeprom():
 * -----------------------------------
 * Reads and returns the beat count field from EEPROM.
 *
 * Returns: Stored beat count.
 */
uint16_t load_song_beat_count_from_eeprom(void)
{
    return eeprom_read_word((uint16_t*)((uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, beatCount)));
}

/**
 * load_song_length_from_eeprom():
 * -------------------------------
 * @len: Destination buffer for the song length string.
 *
 * Loads the song length string field from the GameSequence struct in EEPROM
 * into the provided buffer.
 */
void load_song_length_from_eeprom(char* len)
{
    eeprom_read_block((void*)len,
        (uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, songLength),
        SONG_LENGTH_STRING_LEN);
}

/**
 * save_song_length_to_eeprom():
 * -----------------------------
 * @len: Pointer to a null-terminated string containing the song length.
 *
 * Writes the song length string field of the GameSequence struct to EEPROM.
 */
void save_song_length_to_eeprom(const char* len)
{
    eeprom_update_block((const void*)len,
        (uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, songLength),
        SONG_LENGTH_STRING_LEN);
}

/**
 * load_song_beat_from_eeprom():
 * -----------------------------
 * @index: Beat index to read.
 *
 * Reads and returns a single beat value from the packed sequence in EEPROM.
 *
 * Returns: Beat value, or 0xFF if index is out of range.
 */
uint8_t load_song_beat_from_eeprom(uint16_t index)
{
    if (index >= MAX_BEATS) {
        return 0xFF;
    }

    return eeprom_read_byte((uint8_t*)EEPROM_GAME_SEQUENCE_ADDR + offsetof(GameSequence, packed_sequence) + index);
}