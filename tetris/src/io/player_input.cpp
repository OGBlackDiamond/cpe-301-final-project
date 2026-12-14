#include <avr/io.h>
#include <avr/interrupt.h>
#include <Arduino.h>

#include "player_input.h"

volatile uint8_t PlayerInput::pendingPresses = 0;

void PlayerInput::begin() {
    pinMode(pin(2), false);
    pinMode(pin(3), false);
    pinMode(pin(18), false);
    digitalWrite(pin(2), true);
    digitalWrite(pin(3), true);
    digitalWrite(pin(18), true);

    // Mega pins 2, 3 and 18 correspond to INT4, INT5 and INT3.
    // Mask these interrupts while configuring falling-edge detection.
    EIMSK &= ~(_BV(INT4) | _BV(INT5) | _BV(INT3));
    EICRA = (EICRA & ~(_BV(ISC31) | _BV(ISC30))) | _BV(ISC31);
    EICRB = (EICRB & ~(_BV(ISC41) | _BV(ISC40) |
                        _BV(ISC51) | _BV(ISC50))) |
            _BV(ISC41) | _BV(ISC51);
    pendingPresses = 0;
    EIFR = _BV(INTF4) | _BV(INTF5) | _BV(INTF3);
    EIMSK |= _BV(INT4) | _BV(INT5) | _BV(INT3);

    // ADC0 (A0), AVCC reference, right-adjusted result, prescaler 128.
    pinMode(pin(54), false);
    digitalWrite(pin(54), false);
    DIDR0 |= _BV(ADC0D);
    ADMUX = _BV(REFS0);
    ADCSRB &= ~(_BV(MUX5) | _BV(ADTS2) | _BV(ADTS1) | _BV(ADTS0));
    ADCSRA = _BV(ADEN) | _BV(ADPS2) | _BV(ADPS1) | _BV(ADPS0);
}

bool PlayerInput::consumePress(uint8_t button) {
    if (button >= 3) {
        return false;
    }

    const uint8_t mask = 1u << button;
    const uint8_t previousStatus = SREG;
    cli();
    const bool pressed = (pendingPresses & mask) != 0;
    pendingPresses &= ~mask;
    SREG = previousStatus;
    return pressed;
}

unsigned int PlayerInput::samplePotentiometer() {
    unsigned int value = 0;
    trySamplePotentiometer(value);
    return value;
}

bool PlayerInput::trySamplePotentiometer(unsigned int& value) {
    if (!(ADCSRA & _BV(ADEN))) return false;
    const unsigned long start = millis();
    ADCSRA |= _BV(ADSC);
    while (ADCSRA & _BV(ADSC)) {
        if (millis() - start >= 10) {
            ADCSRA &= ~_BV(ADEN);
            return false;
        }
    }
    // Read the low byte first to latch the high byte.
    const uint8_t low = ADCL;
    const uint8_t high = ADCH;
    value = (static_cast<unsigned int>(high) << 8) | low;
    return true;
}

void playerInputButton0() { PlayerInput::pendingPresses |= 1u << 0; }
void playerInputButton1() { PlayerInput::pendingPresses |= 1u << 1; }
void playerInputButton2() { PlayerInput::pendingPresses |= 1u << 2; }

ISR(INT4_vect) { playerInputButton0(); }
ISR(INT5_vect) { playerInputButton1(); }
ISR(INT3_vect) { playerInputButton2(); }
