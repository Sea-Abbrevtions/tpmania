#include "mcu-pc-io.h"
#include "scoring.h"
#include <avr/pgmspace.h>
#include "eeprom.h"
#include "game_setting.h"
#include "hardware_config.h"
#include "song.h"
#include <avr/eeprom.h>
#include <avr/interrupt.h>
#include <avr/io.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <util/delay.h>

const char transmissionCompleteCode[] = "X\n";
const char readySignal[] = "RDY\n";
const char saveToRamCode = 'S';
const char saveToNvmCode = 'E';
const char saveTimingWindowsCode = 'T';
const char saveToBothCode = 'B';
const char sendRamSongCode = 'R';
const char sendNvmSongCode = 'N';
const char sendTimingWindowsCode = 'W';

extern bool ramSongLoaded;
volatile bool commsEnabled = false;
volatile char rxBuffer[RX_BUFFER_SIZE];
volatile uint8_t rxWriteIndex = 0; // Stores index of next character to write
volatile uint8_t rxReadIndex = 0; // Stores index of next character to read

// Stream object to redirect printf() output to UART.
static FILE uart_output = FDEV_SETUP_STREAM(uart_putchar_stream, NULL, _FDEV_SETUP_WRITE);

/* init_comms()
 * ------------
 * Initializes UART communication, redirects stdout to UART,
 * sets up EEPROM sequence and timing configuration,
 * and loads user settings from EEPROM.
 *
 * song: Pointer to GameSequence struct to initialize.
 * windows: Pointer to TimingConfig struct to initialize.
 * config: Pointer to UserConfig struct to load/save settings.
 */
void init_comms(GameSequence* song, TimingConfig* windows, UserConfig* config)
{
    initialise_uart();
    uart_redirect_stdout();
    commsEnabled = true;
    // Never inspect the uninitialised caller's windows or erase song metadata.
    load_setting_from_eeprom(config);
    *windows = config->timing;
    init_game_sequence(song);
    init_timing_config(windows);
    config->timing = *windows;
    save_setting_to_eeprom(config);
}

/* process_command()
 * -----------------
 * Reads a command character from UART and executes the corresponding action.
 *
 * song: Pointer to GameSequence struct for song data operations.
 * windows: Pointer to TimingConfig struct for timing window operations.
 * config: Pointer to UserConfig struct for saving/loading settings.
 */
void process_command(GameSequence* song, TimingConfig* windows,
    UserConfig* config)
{
    if (!commsEnabled) {
        return;
    }

    char c = uart_read_char();

    if (c == 0) { // Nothing has been received -> do nothing.
        return;
    }

    if (c == '\r' || c == '\n') {
        return;
    }

    if (c == saveToRamCode) { // Save song to RAM.
        load_song_data(song);
        load_sequence_data(song);
        ramSongLoaded = true;
    } else if (c == saveTimingWindowsCode) { // Save timing windows.
        load_timing_windows(windows);
        config->timing = *windows;
        save_setting_to_eeprom(config);
    } else if (c == saveToNvmCode) { // Save song to EEPROM.
        uint16_t beatCount = load_song_data_to_eeprom();
        load_sequence_data_to_eeprom(beatCount);
        uart_flush_rx();
    } else if (c == saveToBothCode) { // Save song into both EEPROM and RAM.
        load_song_data(song);
        load_sequence_data(song);
        save_sequence_to_eeprom(song);
        ramSongLoaded = true;
    } else if (c == sendRamSongCode) { // Send song in RAM back to PC.
        send_song_data(song);
    } else if (c == sendNvmSongCode) { // Send song in EEPROM back to PC.
        send_eeprom_song_data();
    } else if (c == sendTimingWindowsCode) { // Send timing windows back to PC.
        send_timing_windows(windows);
    }
}

/* initialise_uart()
 * -----------------
 * Configures UART baud rate, clears hardware and software buffers,
 * and enables RX/TX and RX interrupt.
 */
void initialise_uart(void)
{
    UBRR0 = 51; // Set baud rate to 9600 @ 8MHz.

    // Flush hardware receive buffer.
    uint8_t dummy;
    while (UCSR0A & (1 << RXC0)) {
        dummy = UDR0;
    }

    // Clear buffer state.
    rxReadIndex = 0;
    rxWriteIndex = 0;
    memset((void*)rxBuffer, 0, RX_BUFFER_SIZE);

    // Enable TX/RX and RX interrupts.
    UCSR0B = (1 << RXEN0) | (1 << TXEN0) | (1 << RXCIE0);

    sei(); // Enable interrupts.
}

/* disable_comms()
 * ----------------
 * Disables UART communications and associated interrupts and clears RX buffer.
 */
void disable_comms(void)
{
    commsEnabled = false;

    // Disable global interrupts to ensure that interrupt doesn't trigger during
    // disabling process.
    cli();
    // Disable RX, TX, and RX interrupts.
    UCSR0B &= ~((1 << RXEN0) | (1 << TXEN0) | (1 << RXCIE0));
    rxReadIndex = 0;
    rxWriteIndex = 0;
    sei(); // Re-enable global interrupts.
}

/* enable_comms()
 * ---------------
 * Clears UART hardware errors, flushes buffers, and re-enables UART
 * communication and interrupts.
 */
void enable_comms(void)
{
    // Clear any hardware errors first.
    uint8_t dummy;
    uint8_t status = UCSR0A;
    if (status & ((1 << FE0) | (1 << DOR0) | (1 << UPE0))) {
        dummy = UDR0; // Clear error by reading
    }

    // Reset the RX buffer.
    cli();
    rxReadIndex = 0;
    rxWriteIndex = 0;
    memset((void*)rxBuffer, 0, RX_BUFFER_SIZE);
    sei();

    // Flush hardware receive buffer.
    while (UCSR0A & (1 << RXC0)) {
        dummy = UDR0;
    }

    // Now enable communications.
    UCSR0B |= (1 << RXEN0) | (1 << TXEN0) | (1 << RXCIE0);
    commsEnabled = true;

    // Small delay to stabilize.
    _delay_ms(10);
}

/* uart_read_char()
 * ----------------
 * Reads a single character from the UART RX buffer.
 *
 * Returns: Character read, or 0 if buffer is empty.
 */
char uart_read_char(void)
{
    uint8_t writeIdx;

    cli();
    writeIdx = rxWriteIndex;
    sei();

    if (writeIdx == rxReadIndex) { // No character received.
        return 0;
    } else {
        char data = rxBuffer[rxReadIndex]; // Copy character received.
        rxReadIndex = (rxReadIndex + 1) % RX_BUFFER_SIZE; // Increment read index.
        return data;
    }
}

/* uart_write_char()
 * -----------------
 * Writes a single character to UART.
 *
 * c: Character to write.
 */
void uart_write_char(char c)
{
    while (!(UCSR0A & (1 << UDRE0)))
        ; // Wait until empty transmit buffer.
    UDR0 = c;
}

/* uart_peek_char()
 * ----------------
 * Returns the next character in the RX buffer without removing it.
 *
 * Returns: Character from RX buffer, or 0 if buffer is empty.
 */
char uart_peek_char(void)
{
    if (rxWriteIndex == rxReadIndex)
        return 0;
    return rxBuffer[rxReadIndex];
}

/* uart_read_line()
 * ----------------
 * Reads a line of text from UART into a buffer, handling ANSI escape sequences.
 *
 * buffer: Pointer to char array to store the line.
 * bufferSize: Size of the buffer in bytes.
 */
void uart_read_line(char* buffer, int bufferSize)
{
    int i = 0;
    uint8_t started = 0;
    uint32_t idleCount = 0;
    const uint32_t IDLE_TIMEOUT = 200000;

    while (1) {
        char c = uart_read_char();

        if (c == 0) {
            if (++idleCount > IDLE_TIMEOUT) {
                break; // Timeout to avoid infinite loop.
            }
            continue;
        }

        idleCount = 0; // Reset timeout.

        // Handle ESC/ANSI sequences.
        if ((unsigned char)c == 0x1B) {
            char n = uart_read_char();
            if (n == '[') {
                // Skip rest of sequence.
                while (1) {
                    char t = uart_read_char();
                    if (t == 0)
                        continue;
                    if ((t >= '@' && t <= '~') || t == '\r' || t == '\n')
                        break;
                }
                continue; // Skip storing escape content.
            }
            continue; // Skip single ESC.
        }

        // Ignore leading CR/LF before content starts.
        if (!started && (c == '\r' || c == '\n'))
            continue;

        // Check for end of line.
        if (c == '\r' || c == '\n') {
            if (c == '\r' && uart_peek_char() == '\n')
                (void)uart_read_char();
            break;
        }

        // Accept only printable ASCII.
        if ((unsigned char)c < 0x20 || (unsigned char)c > 0x7E)
            continue;

        started = 1;
        if (i < bufferSize - 1)
            buffer[i++] = c;
        else
            break; // Stop if buffer is full.
    }

    buffer[i] = '\0';
}

/* uart_flush_rx()
 * ----------------
 * Clears any pending data in the RX buffer.
 */
void uart_flush_rx(void)
{
    cli();
    rxReadIndex = rxWriteIndex; // Drop anything pending.
    sei();
}

/* load_song_data()
 * ----------------
 * Reads song metadata and beat information from UART and stores into
 * GameSequence struct.
 *
 * song: Pointer to GameSequence struct to populate.
 */
void load_song_data(GameSequence* song)
{
    char bpm[6];
    char offset[8];
    char beats[6];

    // Send RDY signal to indicate device is ready to receive data
    printf_P(PSTR("RDY\n"));
    while (!(UCSR0A & (1 << UDRE0)))
        ;
    while (!(UCSR0A & (1 << TXC0)))
        ;
    _delay_ms(5);
    // Read and store data from UART.
    uart_read_line(song->songName, sizeof(song->songName));
    uart_read_line(song->artistName, sizeof(song->artistName));
    uart_read_line(bpm, sizeof(bpm));
    uart_read_line(song->difficulty, sizeof(song->difficulty));
    uart_read_line(offset, sizeof(offset));
    uart_read_line(beats, sizeof(beats));
    uart_read_line(song->songLength, sizeof(song->songLength));

    song->bpm = (uint16_t)atoi(bpm);
    song->offsetMs = (uint16_t)atoi(offset);
    song->beatCount = (uint16_t)atoi(beats);
}

/* load_timing_windows()
 * ---------------------
 * Reads timing window values from UART and stores into TimingConfig struct.
 *
 * windows: Pointer to TimingConfig struct to populate.
 */
void load_timing_windows(TimingConfig* windows)
{
    char line[8];
    uint16_t values[4];
    uint8_t valid = 1;
    printf_P(PSTR("%s"), readySignal);
    for (uint8_t i = 0; i < 4; i++) {
        uart_read_line(line, sizeof(line));
        uint16_t value = 0;
        if (!line[0]) valid = 0;
        for (uint8_t j = 0; line[j]; j++) {
            if (j >= 3 || line[j] < '0' || line[j] > '9' || value > 500) {
                valid = 0;
                break;
            }
            value = value * 10 + line[j] - '0';
        }
        values[i] = value;
    }
    TimingConfig candidate = { values[0], values[1], values[2], values[3] };
    if (valid && timing_config_valid(&candidate)) *windows = candidate;
    else printf_P(PSTR("ERR:TIMING\n"));
    printf_P(PSTR("%s"), transmissionCompleteCode);
    while (!(UCSR0A & (1 << UDRE0))) ;
    while (!(UCSR0A & (1 << TXC0))) ;
}

/* load_song_data_to_eeprom()
 * ---------------------------
 * Reads song metadata from UART and writes to EEPROM.
 *
 * Returns: Number of beats in the song.
 */
uint16_t load_song_data_to_eeprom(void)
{
    // Temporary storage for all fields.
    char songName[MAX_SONG_NAME_LEN];
    char artistName[MAX_ARTIST_NAME_LEN];
    char bpmStr[6];
    char difficulty[MAX_DIFFICULTY_LEN];
    char offsetStr[8];
    char beatCountStr[6];
    char songLengthStr[SONG_LENGTH_STRING_LEN];

    // Send ready signal to indicate that device is ready to receive data.
    printf_P(PSTR("%s"), readySignal);
    while (!(UCSR0A & (1 << UDRE0)))
        ;
    while (!(UCSR0A & (1 << TXC0)))
        ;
    _delay_ms(5);

    // Read all data with interrupts enabled.
    uart_read_line(songName, sizeof(songName));
    uart_read_line(artistName, sizeof(artistName));
    uart_read_line(bpmStr, sizeof(bpmStr));
    uart_read_line(difficulty, sizeof(difficulty));
    uart_read_line(offsetStr, sizeof(offsetStr));
    uart_read_line(beatCountStr, sizeof(beatCountStr));
    uart_read_line(songLengthStr, sizeof(songLengthStr));

    // Parse values.
    uint16_t bpm = (uint16_t)atoi(bpmStr);
    uint16_t offset = (uint16_t)atoi(offsetStr);
    uint16_t beatCount = (uint16_t)atoi(beatCountStr);

    // Now write to EEPROM.
    save_song_name_to_eeprom(songName);
    eeprom_busy_wait();

    save_song_artist_to_eeprom(artistName);
    eeprom_busy_wait();

    save_song_bpm_to_eeprom(bpm);
    eeprom_busy_wait();

    save_song_difficulty_to_eeprom(difficulty);
    eeprom_busy_wait();

    save_song_offset_to_eeprom(offset);
    eeprom_busy_wait();

    save_song_beat_count_to_eeprom(beatCount);
    eeprom_busy_wait();

    save_song_length_to_eeprom(songLengthStr);
    eeprom_busy_wait();

    return beatCount;
}

/* load_sequence_data_to_eeprom()
 * --------------------------------
 * Reads packed note sequences from UART and writes them to EEPROM.
 *
 * beatCount: Number of beats to read and store.
 */
void load_sequence_data_to_eeprom(uint16_t beatCount)
{
    char line[5];
    uint8_t notes[4];

    _delay_ms(10);

    // Handle invalid number of beats.
    if (beatCount == 0 || beatCount > MAX_BEATS) {
        while (!(UCSR0A & (1 << UDRE0)))
            ;
        while (!(UCSR0A & (1 << TXC0)))
            ;
        _delay_ms(5);
        // Indicate that transmission is complete.
        printf_P(PSTR("%s"), transmissionCompleteCode);
        while (!(UCSR0A & (1 << UDRE0)))
            ;
        while (!(UCSR0A & (1 << TXC0)))
            ;
        return;
    }

    uint16_t errorCount = 0;

    for (int i = 0; i < beatCount; i++) {
        printf_P(PSTR("%s"), readySignal);

        while (!(UCSR0A & (1 << UDRE0)))
            ; // Wait for empty transmit buffer.
        while (!(UCSR0A & (1 << TXC0)))
            ; // Wait for transmission complete.
        _delay_ms(2); // Brief delay for GUI to process.

        uart_read_line(line, sizeof(line)); // Read beat from UART.

        if (strlen(line) != 4) { // Invalid beat.
            printf_P(PSTR("ERR:BADLINE:%d:LEN:%d\n"), i, strlen(line));
            errorCount++;
            continue;
        }

        for (int j = 0; j < 4; j++) {
            notes[j] = (uint8_t)(line[j] - '0'); // Separate line into numbers.
        }
        uint8_t packedBeat = pack_notes_to_byte(notes);

        save_song_beat_to_eeprom(i, packedBeat);
    }

    if (errorCount == 0) { // No errors -> successful.
        _delay_ms(10);
        eeprom_update_byte((uint8_t*)EEPROM_SEQUENCE_MAGIC_ADDR,
            EEPROM_SEQUENCE_MAGIC_NUM);
    }

    while (!(UCSR0A & (1 << UDRE0)))
        ;
    while (!(UCSR0A & (1 << TXC0)))
        ;
    _delay_ms(5);

    // Indicate to PC that transmission is complete.
    printf_P(PSTR("%s"), transmissionCompleteCode);

    while (!(UCSR0A & (1 << UDRE0)))
        ;
    while (!(UCSR0A & (1 << TXC0)))
        ;
}

/* load_sequence_data()
 * --------------------
 * Reads note sequences from UART and stores in GameSequence struct.
 *
 * song: Pointer to GameSequence struct to populate.
 */
void load_sequence_data(GameSequence* song)
{
    char line[5];
    uint8_t notes[4];

    for (int i = 0; i < song->beatCount; i++) {
        uart_read_line(line, 5); // Read a single beat from UART.
        for (int j = 0; j < 4; j++) {
            notes[j] = (uint8_t)(line[j] - '0'); // Separate into numbers.
        }
        // Now we have unpacked version of a beat.
        song->packed_sequence[i] = pack_notes_to_byte(notes); // Pack beat.
    }
    // Indicate to PC that transmission is complete.
    printf_P(PSTR("%s"), transmissionCompleteCode);
    while (!(UCSR0A & (1 << UDRE0)))
        ;
    while (!(UCSR0A & (1 << TXC0)))
        ;
}

/* uart_putchar_stream()
 * ---------------------
 * Function for redirecting printf() output to UART.
 *
 * c: Character to transmit.
 * stream: Stream object.
 *
 * Returns: Always 0.
 */
int uart_putchar_stream(char c, FILE* stream)
{
    if (c == '\n') {
        uart_write_char('\r');
    }
    uart_write_char(c);
    return 0;
}

/* uart_redirect_stdout()
 * ----------------------
 * Redirects printf() output to UART stream.
 */
void uart_redirect_stdout(void)
{
    stdout = &uart_output;
}

/* ISR(USART_RX_vect)
 * ------------------
 * UART RX interrupt service routine.
 * Reads received character and stores it in the RX buffer if no errors
 * occurred.
 */
ISR(USART_RX_vect)
{
    uint8_t status = UCSR0A;
    char data = UDR0;

    // Check for frame, data overrun, and parity errors.
    if (status & ((1 << FE0) | (1 << DOR0) | (1 << UPE0))) {
        return; // Discard corrupted data
    }

    // Store character received in buffer and increment write index.
    uint8_t nextWrite = (rxWriteIndex + 1) % RX_BUFFER_SIZE;
    if (nextWrite != rxReadIndex) {
        rxBuffer[rxWriteIndex] = data;
        rxWriteIndex = nextWrite;
    }
}

/* send_song_data()
 * ----------------
 * Sends song metadata and beat sequence from RAM to UART.
 *
 * song: Pointer to GameSequence struct to send.
 */
void send_song_data(GameSequence* song)
{
    printf_P(PSTR("Name: %s\n"), song->songName);
    printf_P(PSTR("Artist: %s\n"), song->artistName);
    printf_P(PSTR("BPM: %u\n"), song->bpm);
    printf_P(PSTR("Offset: %u\n"), song->offsetMs);
    printf_P(PSTR("Difficulty: %s\n"), song->difficulty);
    printf_P(PSTR("---\n"));
    uint8_t notes[4];
    for (int i = 0; i < song->beatCount; i++) {
        unpack_byte_to_notes(song->packed_sequence[i], notes);
        printf_P(PSTR("%d%d%d%d\n"), notes[0], notes[1], notes[2], notes[3]);
    }
    // Indicate to PC that transmission is complete.
    printf_P(PSTR("%s"), transmissionCompleteCode);
    while (!(UCSR0A & (1 << UDRE0)))
        ;
    while (!(UCSR0A & (1 << TXC0)))
        ;
}

/* send_eeprom_song_data()
 * -----------------------
 * Sends song metadata and beat sequence from EEPROM to UART.
 */
void send_eeprom_song_data(void)
{
    char buffer[MAX_SONG_NAME_LEN];
    uint16_t num;
    uint8_t notes[4];
    uint16_t beatCount = load_song_beat_count_from_eeprom();

    load_song_name_from_eeprom(buffer);
    buffer[MAX_SONG_NAME_LEN - 1] = '\0';
    printf_P(PSTR("Name: %s\n"), buffer);
    _delay_ms(2);

    load_song_artist_from_eeprom(buffer);
    buffer[MAX_ARTIST_NAME_LEN - 1] = '\0';
    printf_P(PSTR("Artist: %s\n"), buffer);
    _delay_ms(2);

    num = load_song_bpm_from_eeprom();
    printf_P(PSTR("BPM: %u\n"), num);
    _delay_ms(2);

    num = load_song_offset_from_eeprom();
    printf_P(PSTR("Offset: %u\n"), num);
    _delay_ms(2);

    load_song_difficulty_from_eeprom(buffer);
    buffer[MAX_DIFFICULTY_LEN - 1] = '\0';
    printf_P(PSTR("Difficulty: %s\n"), buffer);
    _delay_ms(2);

    printf_P(PSTR("---\n"));
    _delay_ms(10); // Longer delay before beat data.

    for (int i = 0; i < beatCount; i++) {
        uint8_t beat = load_song_beat_from_eeprom(i);
        unpack_byte_to_notes(beat, notes);

        uart_write_char('0' + notes[0]);
        uart_write_char('0' + notes[1]);
        uart_write_char('0' + notes[2]);
        uart_write_char('0' + notes[3]);
        uart_write_char('\n');
    }

    // Indicate to device that transmission is complete.
    _delay_ms(10);
    uart_write_char('X');
    uart_write_char('\n');
}

/* send_timing_windows()
 * ---------------------
 * Sends timing window configuration to UART.
 *
 * windows: Pointer to TimingConfig struct to send.
 */
void send_timing_windows(TimingConfig* windows)
{
    printf_P(PSTR("%u\n"), windows->perfectWindow);
    printf_P(PSTR("%u\n"), windows->goodWindow);
    printf_P(PSTR("%u\n"), windows->okWindow);
    printf_P(PSTR("%u\n"), windows->poorWindow);
    printf_P(PSTR("%s"), transmissionCompleteCode);
}

/* init_game_sequence()
 * --------------------
 * Initializes a GameSequence struct by zeroing its memory.
 *
 * song: Pointer to GameSequence struct to initialize.
 */
void init_game_sequence(GameSequence* song)
{
    memset(song, 0, sizeof(GameSequence));
}

/* init_timing_config()
 * --------------------
 * Initializes a TimingConfig struct with default values if any field is zero.
 *
 * config: Pointer to TimingConfig struct to initialize.
 */
void init_timing_config(TimingConfig* config)
{
    if (!timing_config_valid(config)) {
        config->perfectWindow = 200;
        config->goodWindow = 300;
        config->okWindow = 400;
        config->poorWindow = 500;
    }
}

/* init_eeprom_sequence()
 * ----------------------
 * Initializes EEPROM song data if timing windows are uninitialized.
 *
 * windows: Pointer to TimingConfig struct used to check initialization.
 */
void init_eeprom_sequence(TimingConfig* windows)
{
    char str[1];
    str[0] = '\0';
    char diff[10];

    if (windows->perfectWindow == 0) {
        save_song_name_to_eeprom(str);
        save_song_artist_to_eeprom(str);
        save_song_bpm_to_eeprom(0);
        save_song_difficulty_to_eeprom(str);
        save_song_offset_to_eeprom(0);
        save_song_beat_count_to_eeprom(0);
    }
}
