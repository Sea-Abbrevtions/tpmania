#ifndef MCU_PC_IO_H
#define MCU_PC_IO_H

#include "eeprom.h"
#include "game_setting.h"
#include <avr/interrupt.h>
#include <avr/io.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Configuration macros */
#define maxNameLength 65
#define maxDifficultyLength 7
#define RX_BUFFER_SIZE 256

/**
 * Constants used for communication protocol between PC and device.
 */
extern const char transmissionCompleteCode[];
extern const char readySignal[];
extern const char saveToRamCode;
extern const char saveToNvmCode;
extern const char saveTimingWindowsCode;
extern const char saveToBothCode;
extern const char sendRamSongCode;
extern const char sendNvmSongCode;
extern const char sendTimingWindowsCode;

/* Receive buffer and indices (shared with ISR/implementation) */
extern volatile char rxBuffer[RX_BUFFER_SIZE];
extern volatile uint8_t rxWriteIndex;
extern volatile uint8_t rxReadIndex;

extern volatile bool commsEnabled;

/**
 * UART initialisation and control functions.
 */
void initialise_uart(void);
void uart_redirect_stdout(void);
void enable_comms(void);
void disable_comms(void);

/**
 * IO helper functions.
 */
char uart_read_char(void);
void uart_write_char(char c);
char uart_peek_char(void);
void uart_read_line(char* buffer, int bufferSize);
void uart_flush_rx(void);

/**
 *  High-level PC <-> MCU protocol handlers.
 */
void init_comms(GameSequence* song, TimingConfig* windows, UserConfig* config);
void process_command(GameSequence* song, TimingConfig* windows,
    UserConfig* config);

/**
 * Functions to handle receiving and storing data from UART, and sending data
 * back to the PC.
 */
void load_song_data(GameSequence* song);
uint16_t load_song_data_to_eeprom(void);
void load_sequence_data(GameSequence* song);
void load_sequence_data_to_eeprom(uint16_t beatCount);
void load_timing_windows(TimingConfig* windows);
void send_song_data(GameSequence* song);
void send_eeprom_song_data(void);
void send_timing_windows(TimingConfig* windows);

/**
 * Function to redirect output of printf() to UART stream.
 */
int uart_putchar_stream(char c, FILE* stream);

/**
 * Functions to initialise structs and EEPROM values.
 */
void init_game_sequence(GameSequence* song);
void init_timing_config(TimingConfig* config);
void init_eeprom_sequence(TimingConfig* windows);

#endif /* MCU_PC_IO_H */
