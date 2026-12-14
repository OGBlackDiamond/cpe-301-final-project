#include "display_driver.h"
#include "../io/gpio.h"

const uint8_t digits[10][3] = {
        {0b00011111, 0b00010001, 0b00011111}, {0b00000000, 0b00000000, 0b00011111},
        {0b00011101, 0b00010101, 0b00010111}, {0b00010101, 0b00010101, 0b00011111},
        {0b00000111, 0b00000100, 0b00011111}, {0b00010111, 0b00010101, 0b00011101},
        {0b00011111, 0b00010101, 0b00011101}, {0b00000001, 0b00000001, 0b00011111},
        {0b00011111, 0b00010101, 0b00011111}, {0b00010111, 0b00010101, 0b00011111}};

DisplayDriver::DisplayDriver(uint8_t resolutionX, uint8_t resolutionY) {
    if (resolutionX != resolutionY || resolutionX % 0x08 != 0x00 ||
            resolutionY % 0x08 != 0x00) {
        Serial.println("invalid arguments");
    }
    resX = resolutionX;
    resY = resolutionY;

    buffer = new bool *[resX];

    for (int i = 0; i < resolutionX; i++) {
        buffer[i] = new bool[resY];
    }

    // Set all pins to output mode
    pinMode(pin(data), true);
    pinMode(pin(cs), true);
    pinMode(pin(clock), true);

    digitalWrite(pin(cs), false);

    // Shut down
    sendData(0x0C, 0x00);
    // Decode mode
    sendData(0x09, 0x00);
    // Set brightness to 1/16
    sendData(0x0A, 0x00);
    // Disable test mode
    sendData(0x0F, 0x00);
    // Scan limit 7
    sendData(0x0B, 0x07);
    // Power on display
    sendData(0x0C, 0x01);

    // Clear screen
    clearScreen();
}

void DisplayDriver::sendData(uint8_t address, uint8_t din) {
    digitalWrite(pin(clock), false);
    digitalWrite(pin(cs), false);
    // Each chained MAX7219 needs its own address/data pair before CS rises.
    for (int i = 0; i < (resX / 8) * (resY / 8); ++i) {
        shiftByte(pin(data), pin(clock), address);
        shiftByte(pin(data), pin(clock), din);
    }
    digitalWrite(pin(cs), true);
}

// sends data, but doesn't interact with the CS pin
// this should be used for daisy-chaining
void DisplayDriver::sendDataLow(uint8_t address, uint8_t din) {
    shiftByte(pin(data), pin(clock), address);
    shiftByte(pin(data), pin(clock), din);
}

// clears all displays
void DisplayDriver::clearScreen() {
    clearBuffer();
    renderDisplay();
}

void DisplayDriver::clearBuffer() {
    for (int i = 0; i < resX; i++) {
        for (int j = 0; j < resY; j++) {
            buffer[i][j] = false;
        }
    }
}

void DisplayDriver::setPixel(int x, int y, bool state) {
    if (x >= resX || x < 0 || y >= resY || y < 0)
        return;
    buffer[x][y] = state;
}

void DisplayDriver::testDisplay() { sendData(0x0F, 0x01); }

// converts the first 8 boolean values in an array to a byte
uint8_t DisplayDriver::boolsToByte(const bool *bits) {
    uint8_t byte = 0;
    for (int i = 0; i < 8; i++) {
        if (bits[i]) {
            byte |= 1 << (7 - i);
        }
    }
    return byte;
}

// renders whatever content is currently in the buffer
void DisplayDriver::renderDisplay() {

    // loops through half of the columns in the buffer
    for (int i = 0; i < resY / 2; i++) {
        bool bytes[(resX + resY) / 8][8];
        int segSwitch = 0;
        // loops through all rows
        for (int j = 0; j < resX; j++) {
            if (j >= resX / 2) {
                segSwitch = 1;
            }
            bytes[1 - segSwitch][7 - (j - (8 * segSwitch))] = buffer[j][i];
            bytes[3 - segSwitch][7 - (j - (8 * segSwitch))] = buffer[j][i + 8];
        }

        digitalWrite(pin(cs), false);
        // sends all buffer data to all displays through the daisy chain at once
        for (bool *byte : bytes) {
            sendDataLow(i + 1, boolsToByte(byte));
        }
        digitalWrite(pin(cs), true);

        // memory safety :)

        // Kinda cursed but I wanted an easy way to turn this on and off
        if (false) {
            for (int i = 0; i < resX; i++) {
                for (int j = 0; j < resY; j++) {
                    if (buffer[i][j]) {
                        Serial.write("O");
                    } else {
                        Serial.write(" ");
                    }
                }
                Serial.write("\n");
            }
            Serial.println();
        }
    }
}
