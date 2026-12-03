#include "gpio.h"


volatile unsigned char* ddr_b = (unsigned char*) 0x24;
volatile unsigned char* port_b = (unsigned char*) 0x25;
volatile unsigned char* pin_b = (unsigned char*) 0x23;

volatile unsigned char* ddr_h = (unsigned char*) 0x101;
volatile unsigned char* port_h = (unsigned char*) 0x102;


void pinMode(Pin pin, bool isOutput) {

    volatile unsigned char* ddr;

    switch (pin.reg) {
        case B:
            ddr = ddr_b;
            break;
        case H:
            ddr = ddr_h;
            break;
    }

    if (isOutput) {
        *ddr |= pin.pinMask;
    } else {
        *ddr &= ~pin.pinMask;
    }
}

bool digitalRead(Pin pin) {

    uint8_t mask = *pin_b & pin.pinMask;

    // if any bit is set, the input pin is set
    return mask != 0;

}

void digitalWrite(Pin pin, bool isHigh) {

    volatile unsigned char* port;

    switch (pin.reg) {
        case B:
            port = port_b;
            break;
        case H:
            port = port_h;
            break;
    }

    if (isHigh) {
        *port |= pin.pinMask;
    } else {
        *port &= ~pin.pinMask;
    }
}
