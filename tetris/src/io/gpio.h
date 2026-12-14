#pragma once

#define uint8_t unsigned char

// The ATmega2560 exposes ports A-G, H, J, K and L (there is no port I).
// The values are only used to index the register table in gpio.cpp.
enum class Register : uint8_t {
    A, B, C, D, E, F, G, H, J, K, L
};

struct Pin {
    Register reg;
    uint8_t mask;
};

// Look up an Arduino pin number (0-69) and return its port and bit mask.
// Pins 54-69 are the analog inputs A0-A15, which work as digital pins too.
Pin pin(uint8_t number);

void pinMode(Pin pin, bool isOutput=true);

bool digitalRead(Pin pin);

void digitalWrite(Pin pin, bool isHigh=false);

void digitalToggle(Pin pin);

// Shift one byte out most-significant bit first.
void shiftByte(Pin data, Pin clock, uint8_t value);
