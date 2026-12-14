// Standalone hardware test. Compile with the tetris directory on the include
// path; see the instructions printed in the accompanying response.
#include <avr/interrupt.h>
#include <stdlib.h>

// Compile the project modules as part of this separate sketch, without
// changing the normal tetris sketch or game entry points.
#include "src/io/gpio.cpp"
#include "src/io/player_input.cpp"
#include "src/sound/sound.cpp"
// serial.cpp uses these register names for its own pointer members.
#undef UCSR0A
#undef UCSR0B
#undef UCSR0C
#undef UBRR0
#undef UDR0
#include "src/serial/serial.cpp"
#include "src/display_driver/display_driver.cpp"

class Serial testSerial;

void message(const char* text) {
    // The project's serial API does not modify the string.
    testSerial.print(const_cast<char*>(text));
}

void waitForKey() {
    while (!testSerial.available()) {}
    testSerial.getChar();
    // Discard any line ending sent along with the key.
    delay(100);
    while (testSerial.available()) testSerial.getChar();
}

unsigned char diagnosticDrivers = 4;

// Send the same register command to every driver in the diagnostic chain.
void displayCommand(unsigned char address, unsigned char value) {
    digitalWrite(pin(46), false);
    for (unsigned char i = 0; i < diagnosticDrivers; ++i) {
        shiftByte(pin(48), pin(44), address);
        shiftByte(pin(48), pin(44), value);
    }
    digitalWrite(pin(46), true);
}

void fillDisplay(unsigned char value) {
    for (unsigned char row = 1; row <= 8; ++row) {
        displayCommand(row, value);
    }
}

void runDisplayDiagnostic() {
    message("DIAGNOSTIC: send 4 for 16x16 alone, or 5 for an 8x8 after it.\r\n");
    for (;;) {
        if (testSerial.available()) {
            const char choice = testSerial.getChar();
            if (choice == '4' || choice == '5') {
                diagnosticDrivers = choice - '0';
                break;
            }
        }
    }
    delay(100);
    while (testSerial.available()) testSerial.getChar();
    message(diagnosticDrivers == 5 ? "Testing five drivers.\r\n"
                                   : "Testing four drivers.\r\n");

    pinMode(pin(48), true);
    pinMode(pin(44), true);
    pinMode(pin(46), true);
    digitalWrite(pin(44), false);
    digitalWrite(pin(46), true);

    message("DIAGNOSTIC: test mode OFF, shutdown, configure and clear.\r\n");
    displayCommand(0x0F, 0x00); // test mode off
    displayCommand(0x0C, 0x00); // shutdown
    displayCommand(0x09, 0x00); // no digit decoding
    displayCommand(0x0A, 0x00); // minimum brightness
    displayCommand(0x0B, 0x07); // scan all eight rows
    fillDisplay(0x00);
    displayCommand(0x0C, 0x01); // normal operation
    message("DIAGNOSTIC: all pixels should be OFF for 5 seconds.\r\n");
    delay(5000);

    message("DIAGNOSTIC: all pixels should be ON, dim, for 5 seconds.\r\n");
    fillDisplay(0xFF);
    delay(5000);

    message("DIAGNOSTIC: all pixels should be OFF for 5 seconds.\r\n");
    fillDisplay(0x00);
    delay(5000);

    message("DIAGNOSTIC: shutdown; all pixels should remain OFF for 5 seconds.\r\n");
    displayCommand(0x0C, 0x00);
    delay(5000);
    message("Diagnostic complete. The diagonal test expects only the 16x16.\r\n");
    message("To test it alone, power off, disconnect the extra 8x8, and restart.\r\n");
    message("Or send a key to continue with the current wiring.\r\n");
    waitForKey();
}

void setup() {
    testSerial.begin(9600);
    delay(500);
    message("\r\nMODULE TEST (9600 baud)\r\n");
    message("Serial TX works if you can read this. Send a character to test RX.\r\n");
    while (!testSerial.available()) {}
    char received[] = {static_cast<char>(testSerial.getChar()), '\0'};
    message("Received: ");
    testSerial.print(received);
    message("\r\nSend a key to start the display diagnostic.\r\n");
    delay(100);
    while (testSerial.available()) testSerial.getChar();
    waitForKey();

    runDisplayDiagnostic();
    message("DISPLAY: diagonal and opposite corners for 5 seconds.\r\n");
    DisplayDriver display(16, 16);
    display.clearBuffer();
    for (int i = 0; i < 16; ++i) display.setPixel(i, i, true);
    display.setPixel(0, 15, true);
    display.setPixel(15, 0, true);
    display.renderDisplay();
    delay(5000);
    display.clearScreen();
    message("Display cleared. Send a key to test sound.\r\n");
    waitForKey();

    // PlayerInput::begin requires global interrupts disabled.
    cli();
    PlayerInput::begin();
    soundInit(); // Enables global interrupts.
    message("SOUND: music buzzer on pin 11 for 4 seconds.\r\n");
    startMusic();
    delay(4000);
    stopMusic();
    message("SOUND: seven effects on pin 12, one per second.\r\n");
    for (unsigned char i = 0; i < static_cast<unsigned char>(Sfx::Count); ++i) {
        playSfx(static_cast<Sfx>(i));
        delay(1200);
    }
    message("Send a key to test the buttons and potentiometer.\r\n");
    waitForKey();

    // Discard button events that may have occurred during earlier tests.
    for (unsigned char i = 0; i < 3; ++i) PlayerInput::consumePress(i);
    message("INPUT: press buttons 0, 1, 2 and turn the A0 knob.\r\n");
    message("Potentiometer values print every half second. Send q to finish.\r\n");
}

void loop() {
    for (unsigned char i = 0; i < 3; ++i) {
        if (PlayerInput::consumePress(i)) {
            char label[] = {'0', '\r', '\n', '\0'};
            label[0] += i;
            message("Button ");
            testSerial.print(label);
        }
    }

    static unsigned long lastSample = 0;
    if (millis() - lastSample >= 500) {
        lastSample = millis();
        char value[6];
        itoa(PlayerInput::samplePotentiometer(), value, 10);
        message("Pot: ");
        testSerial.print(value);
        message("\r\n");
    }

    if (testSerial.available() && testSerial.getChar() == 'q') {
        message("Input test finished. Reset the board to run again.\r\n");
        for (;;) {}
    }
}
