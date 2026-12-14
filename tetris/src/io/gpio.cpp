#include "gpio.h"

namespace {

// bit mask for bit n
constexpr uint8_t bitMask(uint8_t n) {
    return (uint8_t) (1u << n);
}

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
const Pin pinMap[PIN_COUNT] = {
    { Register::E, bitMask(0) }, // 0  USART0_RX
    { Register::E, bitMask(1) }, // 1  USART0_TX
    { Register::E, bitMask(4) }, // 2
    { Register::E, bitMask(5) }, // 3
    { Register::G, bitMask(5) }, // 4
    { Register::E, bitMask(3) }, // 5
    { Register::H, bitMask(3) }, // 6
    { Register::H, bitMask(4) }, // 7
    { Register::H, bitMask(5) }, // 8
    { Register::H, bitMask(6) }, // 9
    { Register::B, bitMask(4) }, // 10
    { Register::B, bitMask(5) }, // 11
    { Register::B, bitMask(6) }, // 12
    { Register::B, bitMask(7) }, // 13 LED_BUILTIN
    { Register::J, bitMask(1) }, // 14 USART3_TX
    { Register::J, bitMask(0) }, // 15 USART3_RX
    { Register::H, bitMask(1) }, // 16 USART2_TX
    { Register::H, bitMask(0) }, // 17 USART2_RX
    { Register::D, bitMask(3) }, // 18 USART1_TX
    { Register::D, bitMask(2) }, // 19 USART1_RX
    { Register::D, bitMask(1) }, // 20 SDA
    { Register::D, bitMask(0) }, // 21 SCL
    { Register::A, bitMask(0) }, // 22
    { Register::A, bitMask(1) }, // 23
    { Register::A, bitMask(2) }, // 24
    { Register::A, bitMask(3) }, // 25
    { Register::A, bitMask(4) }, // 26
    { Register::A, bitMask(5) }, // 27
    { Register::A, bitMask(6) }, // 28
    { Register::A, bitMask(7) }, // 29
    { Register::C, bitMask(7) }, // 30
    { Register::C, bitMask(6) }, // 31
    { Register::C, bitMask(5) }, // 32
    { Register::C, bitMask(4) }, // 33
    { Register::C, bitMask(3) }, // 34
    { Register::C, bitMask(2) }, // 35
    { Register::C, bitMask(1) }, // 36
    { Register::C, bitMask(0) }, // 37
    { Register::D, bitMask(7) }, // 38
    { Register::G, bitMask(2) }, // 39
    { Register::G, bitMask(1) }, // 40
    { Register::G, bitMask(0) }, // 41
    { Register::L, bitMask(7) }, // 42
    { Register::L, bitMask(6) }, // 43
    { Register::L, bitMask(5) }, // 44
    { Register::L, bitMask(4) }, // 45
    { Register::L, bitMask(3) }, // 46
    { Register::L, bitMask(2) }, // 47
    { Register::L, bitMask(1) }, // 48
    { Register::L, bitMask(0) }, // 49
    { Register::B, bitMask(3) }, // 50 MISO
    { Register::B, bitMask(2) }, // 51 MOSI
    { Register::B, bitMask(1) }, // 52 SCK
    { Register::B, bitMask(0) }, // 53 SS
    { Register::F, bitMask(0) }, // 54 A0
    { Register::F, bitMask(1) }, // 55 A1
    { Register::F, bitMask(2) }, // 56 A2
    { Register::F, bitMask(3) }, // 57 A3
    { Register::F, bitMask(4) }, // 58 A4
    { Register::F, bitMask(5) }, // 59 A5
    { Register::F, bitMask(6) }, // 60 A6
    { Register::F, bitMask(7) }, // 61 A7
    { Register::K, bitMask(0) }, // 62 A8
    { Register::K, bitMask(1) }, // 63 A9
    { Register::K, bitMask(2) }, // 64 A10
    { Register::K, bitMask(3) }, // 65 A11
    { Register::K, bitMask(4) }, // 66 A12
    { Register::K, bitMask(5) }, // 67 A13
    { Register::K, bitMask(6) }, // 68 A14
    { Register::K, bitMask(7) }, // 69 A15
};

} // namespace

Pin pin(uint8_t number) {

    // out-of-range numbers would read past the end of the table
    if (number >= PIN_COUNT) {
        number = 0;
    }

    return pinMap[number];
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

void digitalToggle(Pin pin) {

    *ports[(uint8_t) pin.reg].port ^= pin.mask;
}

void shiftByte(Pin data, Pin clock, uint8_t value) {
    for (int bit = 7; bit >= 0; --bit) {
        digitalWrite(data, (value & (1u << bit)) != 0);
        digitalWrite(clock, true);
        digitalWrite(clock, false);
    }
}
