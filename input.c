#include "input.h"
#include "system_time.h"
#include <avr/io.h>
#include <avr/interrupt.h>

const uint8_t buttonPinMap[NUM_BUTTONS] = { R_BUTTON_PIN, G_BUTTON_PIN, B_BUTTON_PIN, Y_BUTTON_PIN };

static volatile uint8_t stableMask;
static uint8_t rawMask;
static uint32_t changedAt[NUM_BUTTONS];
static volatile ButtonEvent events[BUTTON_EVENT_QUEUE_SIZE];
static volatile uint8_t readIndex, writeIndex, captureEnabled;
static volatile uint8_t droppedPresses;

static uint8_t read_arcade_pins(void)
{
    uint8_t pins = BUTTON_PIN_IN, mask = 0;
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        if (!(pins & (1 << buttonPinMap[i]))) mask |= 1 << i;
    }
    return mask;
}

/* Called at 1 kHz, independently of OLED/matrix rendering. Each lane debounces
 * separately. The event time is the start of the stable edge, not +5 ms. */
void button_sample_isr(uint32_t now)
{
    uint8_t raw = read_arcade_pins();
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        uint8_t bit = 1 << i;
        if ((raw ^ rawMask) & bit) changedAt[i] = now;
        if (((raw ^ stableMask) & bit) && (uint32_t)(now - changedAt[i]) >= ARCADE_DEBOUNCE_MS) {
            stableMask ^= bit;
            if (captureEnabled) {
                uint8_t next = (writeIndex + 1) % BUTTON_EVENT_QUEUE_SIZE;
                if (next != readIndex) {
                    events[writeIndex].timeMs = changedAt[i];
                    events[writeIndex].button = i;
                    events[writeIndex].pressed = !!(raw & bit);
                    writeIndex = next;
                } else if ((raw & bit) && droppedPresses != UINT8_MAX) {
                    // Saturating overload accounting: never silently award
                    // a lost/repeated edge to a different scheduled note.
                    droppedPresses++;
                }
            }
        }
    }
    rawMask = raw;
}

void button_capture_start(void)
{
    uint8_t saved = SREG;
    cli();
    readIndex = writeIndex = 0;
    droppedPresses = 0;
    stableMask = rawMask = read_arcade_pins();
    captureEnabled = 1;
    SREG = saved;
}

void button_capture_stop(void)
{
    uint8_t saved = SREG;
    cli();
    captureEnabled = 0;
    readIndex = writeIndex = 0;
    SREG = saved;
}

uint8_t button_event_pop(ButtonEvent* event)
{
    uint8_t saved = SREG;
    cli();
    if (readIndex == writeIndex) {
        SREG = saved;
        return 0;
    }
    event->timeMs = events[readIndex].timeMs;
    event->button = events[readIndex].button;
    event->pressed = events[readIndex].pressed;
    readIndex = (readIndex + 1) % BUTTON_EVENT_QUEUE_SIZE;
    SREG = saved;
    return 1;
}

uint8_t button_held_mask(void)
{
    return stableMask;
}

uint8_t button_dropped_presses(void)
{
    uint8_t saved = SREG;
    cli();
    uint8_t count = droppedPresses;
    droppedPresses = 0;
    SREG = saved;
    return count;
}

uint8_t button_pressed(void)
{
    static uint8_t previous;
    uint8_t held = button_held_mask();
    uint8_t pressed = held & ~previous;
    previous = held;
    return pressed;
}

/* menu_button_pressed()
 * ---------------------
 * Function detects button presses for the menu navigation buttons (Up, Down,
 * Select, Back) after debouncing.
 *
 * Returns: A bitmask of newly pressed buttons. (Bit 0: Up, Bit 1: Down,
 *          Bit 3: Select, Bit 4: Back)
 */
uint8_t menu_button_pressed(void)
{
    static uint8_t lastStableState = 0;
    static uint8_t lastRawState = 0;
    static uint32_t lastChangeTime = 0;
    uint8_t currentRawState = 0;
    uint32_t now = get_system_time();

    // Read current menu button states (active high))
    if ((MENU_BUTTON_PIN & (1 << UP_BUTTON_PIN))) {
        currentRawState |= (1 << 0);
    }
    if ((MENU_BUTTON_PIN & (1 << DOWN_BUTTON_PIN))) {
        currentRawState |= (1 << 1);
    }
    if ((MENU_BUTTON_PIN & (1 << SELECT_BUTTON_PIN))) {
        currentRawState |= (1 << 2);
    }
    if ((MENU_BUTTON_PIN & (1 << BACK_BUTTON_PIN))) {
        currentRawState |= (1 << 3);
    }

    // Reset debounce timer on state change
    if (currentRawState != lastRawState) {
        lastChangeTime = now;
    }

    // Detect new presses after debounce period
    if ((now - lastChangeTime) > DEBOUNCE_TIME_MS) {
        if (currentRawState != lastStableState) {
            uint8_t pressed = currentRawState & ~lastStableState;
            lastStableState = currentRawState;
            // lastChangeTime = now;
            return pressed;
        }
    }
    lastRawState = currentRawState;
    return 0;
}
