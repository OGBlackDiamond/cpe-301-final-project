#include "gpio.h"

#include <avr/pgmspace.h>

namespace {

// Manual register addresses for the ATmega2560 (datasheet "Register Summary").
// Ports A-G sit in the low I/O space (0x20-0x34); H, J, K and L are in the
// extended I/O space (0x100-0x10B).
struct PortRegisters {
    volatile uint8_t* pin;
    volatile uint8_t* ddr;
    volatile uint8_t* port;
};

const PortRegisters ports[] = {
    /* A */ { (volatile uint8_t*) 0x20, (volatile uint8_t*) 0x21, (volatile uint8_t*) 0x22 },
    /* B */ { (volatile uint8_t*) 0x23, (volatile uint8_t*) 0x24, (volatile uint8_t*) 0x25 },
    /* C */ { (volatile uint8_t*) 0x26, (volatile uint8_t*) 0x27, (volatile uint8_t*) 0x28 },
    /* D */ { (volatile uint8_t*) 0x29, (volatile uint8_t*) 0x2A, (volatile uint8_t*) 0x2B },
    /* E */ { (volatile uint8_t*) 0x2C, (volatile uint8_t*) 0x2D, (volatile uint8_t*) 0x2E },
    /* F */ { (volatile uint8_t*) 0x2F, (volatile uint8_t*) 0x30, (volatile uint8_t*) 0x31 },
    /* G */ { (volatile uint8_t*) 0x32, (volatile uint8_t*) 0x33, (volatile uint8_t*) 0x34 },
    /* H */ { (volatile uint8_t*) 0x100, (volatile uint8_t*) 0x101, (volatile uint8_t*) 0x102 },
    /* J */ { (volatile uint8_t*) 0x103, (volatile uint8_t*) 0x104, (volatile uint8_t*) 0x105 },
    /* K */ { (volatile uint8_t*) 0x106, (volatile uint8_t*) 0x107, (volatile uint8_t*) 0x108 },
    /* L */ { (volatile uint8_t*) 0x109, (volatile uint8_t*) 0x10A, (volatile uint8_t*) 0x10B },
};

constexpr uint8_t PIN_COUNT = 70;

// Arduino pin number -> port and bit, matching the Mega core's pin mapping.
const Pin pinMap[PIN_COUNT] PROGMEM = {
    { Register::E, _BV(0) }, // 0  USART0_RX
    { Register::E, _BV(1) }, // 1  USART0_TX
    { Register::E, _BV(4) }, // 2
    { Register::E, _BV(5) }, // 3
    { Register::G, _BV(5) }, // 4
    { Register::E, _BV(3) }, // 5
    { Register::H, _BV(3) }, // 6
    { Register::H, _BV(4) }, // 7
    { Register::H, _BV(5) }, // 8
    { Register::H, _BV(6) }, // 9
    { Register::B, _BV(4) }, // 10
    { Register::B, _BV(5) }, // 11
    { Register::B, _BV(6) }, // 12
    { Register::B, _BV(7) }, // 13 LED_BUILTIN
    { Register::J, _BV(1) }, // 14 USART3_TX
    { Register::J, _BV(0) }, // 15 USART3_RX
    { Register::H, _BV(1) }, // 16 USART2_TX
    { Register::H, _BV(0) }, // 17 USART2_RX
    { Register::D, _BV(3) }, // 18 USART1_TX
    { Register::D, _BV(2) }, // 19 USART1_RX
    { Register::D, _BV(1) }, // 20 SDA
    { Register::D, _BV(0) }, // 21 SCL
    { Register::A, _BV(0) }, // 22
    { Register::A, _BV(1) }, // 23
    { Register::A, _BV(2) }, // 24
    { Register::A, _BV(3) }, // 25
    { Register::A, _BV(4) }, // 26
    { Register::A, _BV(5) }, // 27
    { Register::A, _BV(6) }, // 28
    { Register::A, _BV(7) }, // 29
    { Register::C, _BV(7) }, // 30
    { Register::C, _BV(6) }, // 31
    { Register::C, _BV(5) }, // 32
    { Register::C, _BV(4) }, // 33
    { Register::C, _BV(3) }, // 34
    { Register::C, _BV(2) }, // 35
    { Register::C, _BV(1) }, // 36
    { Register::C, _BV(0) }, // 37
    { Register::D, _BV(7) }, // 38
    { Register::G, _BV(2) }, // 39
    { Register::G, _BV(1) }, // 40
    { Register::G, _BV(0) }, // 41
    { Register::L, _BV(7) }, // 42
    { Register::L, _BV(6) }, // 43
    { Register::L, _BV(5) }, // 44
    { Register::L, _BV(4) }, // 45
    { Register::L, _BV(3) }, // 46
    { Register::L, _BV(2) }, // 47
    { Register::L, _BV(1) }, // 48
    { Register::L, _BV(0) }, // 49
    { Register::B, _BV(3) }, // 50 MISO
    { Register::B, _BV(2) }, // 51 MOSI
    { Register::B, _BV(1) }, // 52 SCK
    { Register::B, _BV(0) }, // 53 SS
    { Register::F, _BV(0) }, // 54 A0
    { Register::F, _BV(1) }, // 55 A1
    { Register::F, _BV(2) }, // 56 A2
    { Register::F, _BV(3) }, // 57 A3
    { Register::F, _BV(4) }, // 58 A4
    { Register::F, _BV(5) }, // 59 A5
    { Register::F, _BV(6) }, // 60 A6
    { Register::F, _BV(7) }, // 61 A7
    { Register::K, _BV(0) }, // 62 A8
    { Register::K, _BV(1) }, // 63 A9
    { Register::K, _BV(2) }, // 64 A10
    { Register::K, _BV(3) }, // 65 A11
    { Register::K, _BV(4) }, // 66 A12
    { Register::K, _BV(5) }, // 67 A13
    { Register::K, _BV(6) }, // 68 A14
    { Register::K, _BV(7) }, // 69 A15
};

} // namespace

Pin pin(uint8_t number) {

    // out-of-range numbers would read past the end of the table
    if (number >= PIN_COUNT) {
        number = 0;
    }

    Pin result;
    memcpy_P(&result, &pinMap[number], sizeof(Pin));

    return result;
}

void pinMode(Pin pin, bool isOutput) {

    volatile uint8_t* ddr = ports[(uint8_t) pin.reg].ddr;

    if (isOutput) {
        *ddr |= pin.mask;
    } else {
        *ddr &= ~pin.mask;
    }
}

bool digitalRead(Pin pin) {

    uint8_t mask = *ports[(uint8_t) pin.reg].pin & pin.mask;

    // if any bit is set, the input pin is set
    return mask != 0;

}

void digitalWrite(Pin pin, bool isHigh) {

    volatile uint8_t* port = ports[(uint8_t) pin.reg].port;

    if (isHigh) {
        *port |= pin.mask;
    } else {
        *port &= ~pin.mask;
    }
}
