# TPMania

Embedded rhythm-game firmware in C for the ATmega328P microcontroller at 8 MHz.

## Source files

The repository contains 35 original C source and header files from the current TPMania firmware project. They implement gameplay, scoring, song data, display and LED control, audio synchronization, input handling, EEPROM storage, serial communication, menus, and the system clock.

## Building and running

Use an AVR GCC toolchain targeting ATmega328P with `F_CPU=8000000UL`. The firmware requires the matching TPMania hardware and an AVR programmer. Check `hardware_config.h` and the source files against the board wiring before programming.

The original author notices and third-party license notices are retained.
