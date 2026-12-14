#pragma once

#include "gpio.h"

class PlayerInput {
public:
    // Buttons 0, 1 and 2 use pins 2, 3 and 18 respectively. Connect each
    // button between its pin and ground; the internal pull-ups are enabled.
    // The potentiometer wiper connects to A0.
    // Call with interrupts disabled during setup; the caller enables them.
    static void begin();

    // Return and clear a pending press. Multiple presses before a call
    // coalesce into one event. button must be 0, 1 or 2.
    static bool consumePress(uint8_t button);

    // Take a blocking 10-bit ADC sample (0-1023). Call from foreground code.
    static unsigned int samplePotentiometer();

    // Return false if the ADC is disabled or does not finish within 10 ms.
    // Requires the Arduino timebase and interrupts to be running.
    static bool trySamplePotentiometer(unsigned int& value);

private:
    static volatile uint8_t pendingPresses;

    // Called by the interrupt handlers.
    friend void playerInputButton0();
    friend void playerInputButton1();
    friend void playerInputButton2();
};
