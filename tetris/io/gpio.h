#pragma once

#include "Arduino.h"

enum Register {
    B,
    H
};

struct Pin {
    Register reg;
    uint8_t pinMask;
};


void pinMode(Pin pin, bool isOutput=true);

bool digitalRead(Pin pin);

void digitalWrite(Pin pin, bool isHigh=false);
