#ifndef EEPROM_H
#define EEPROM_H

#include "game_setting.h"
#include <avr/io.h>
#include <stdint.h>

/**
 * EEPROM magic numbers and addresses.
 * These constants are used to validate stored data and ensure that data to be
 * written or read is correctly alligned with known EEPROM regions.
 */
#define EEPROM_SETTINGS_MAGIC_NUM 0x47 // 'G' for Game Settings
#define EEPROM_SEQUENCE_MAGIC_NUM 0x53 // 'S' for Sequence
#define EEPROM_SETTINGS_MAGIC_ADDR ((void*)16)
#define EEPROM_USER_SETTING_ADDR ((void*)20)
#define EEPROM_SEQUENCE_MAGIC_ADDR ((void*)300)
#define EEPROM_GAME_SEQUENCE_ADDR ((void*)304)

/**
 * save_setting_to_eeprom()
 * Writes the provided user configuration to EEPROM and marks it with the
 * settings magic number. Overwrites any previous configuration.
 *
 * config: Pointer to a UserConfig struct containing the settings to store.
 */
void save_setting_to_eeprom(const UserConfig* config);

/**
 * load_setting_from_eeprom()
 * Attempts to read a user configuration from EEPROM. Validity is checked
 * using the stored settings magic number.
 *
 * config: Pointer to a UserConfig struct to populate.
 *
 * Returns: 1 if valid settings were loaded, 0 if no valid data is present.
 */
uint8_t load_setting_from_eeprom(UserConfig* config);

/**
 * save_sequence_to_eeprom()
 * Writes a game sequence to EEPROM and marks it with the sequence magic
 * number for future validation.
 *
 * sequence: Pointer to a GameSequence struct containing sequence data.
 */
void save_sequence_to_eeprom(const GameSequence* sequence);

/**
 * load_sequence_from_eeprom()
 * Loads a game sequence from EEPROM if the sequence magic number matches.
 *
 * sequence: Pointer to a GameSequence structure to populate.
 *
 * Returns: 1 if a valid sequence was loaded, 0 otherwise.
 */
uint8_t load_sequence_from_eeprom(GameSequence* sequence);

/**
 * clear_song_eeprom_region()
 * --------------------------
 * Clears the EEPROM region allocated for storing song metadata and beat data.
 * This does not affect user settings or other EEPROM regions.
 */
void clear_song_eeprom_region(void);

/**
 * The following functions handle writing individual song metadata and beat
 * data to their corresponding EEPROM addresses.
 */
void save_song_name_to_eeprom(const char* name);
void save_song_artist_to_eeprom(const char* artist);
void save_song_bpm_to_eeprom(uint16_t bpm);
void save_song_difficulty_to_eeprom(const char* diff);
void save_song_offset_to_eeprom(uint16_t offset);
void save_song_beat_count_to_eeprom(uint16_t beats);
void save_song_beat_to_eeprom(uint16_t index, uint8_t beat);
void save_song_length_to_eeprom(const char* len);

/**
 * The following functions handle reading individual song metadata and beat
 * data from their corresponding EEPROM addresses.
 */
void load_song_name_from_eeprom(char* name);
void load_song_artist_from_eeprom(char* artist);
uint16_t load_song_bpm_from_eeprom(void);
void load_song_difficulty_from_eeprom(char* diff);
uint16_t load_song_offset_from_eeprom(void);
uint16_t load_song_beat_count_from_eeprom(void);
void load_song_length_from_eeprom(char* len);
uint8_t load_song_beat_from_eeprom(uint16_t index);

#endif