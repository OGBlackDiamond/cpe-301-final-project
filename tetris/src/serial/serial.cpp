#include "serial.h"

#define RDA 0x80
#define TBE 0x20

volatile unsigned char* const Serial::UCSR0A = (unsigned char *)0x00C0;
volatile unsigned char* const Serial::UCSR0B = (unsigned char *)0x00C1;
volatile unsigned char* const Serial::UCSR0C = (unsigned char *)0x00C2;
volatile unsigned int* const Serial::UBRR0 = (unsigned int *)0x00C4;
volatile unsigned char* const Serial::UDR0 = (unsigned char *)0x00C6;

void Serial::begin(unsigned long U0baud) {

    unsigned long FCPU = 16000000;
    unsigned int tbaud;
    tbaud = (FCPU / 16 / U0baud - 1);
    // Same as (FCPU / (16 * U0baud)) - 1;
    *UCSR0A = 0x00; // this may need to be 0x20
    *UCSR0B = 0x18;
    *UCSR0C = 0x06;
    *UBRR0 = tbaud;
}

unsigned char Serial::available() { return *UCSR0A & RDA; }

unsigned char Serial::getChar() { return *UDR0; }

void Serial::putChar(unsigned char U0pdata) {
    while (!(*UCSR0A & TBE));
    *UDR0 = U0pdata;
}


void Serial::print(char* message) {

    // standard string terminator loop
    for (int i = 0; message[i] != '\0'; ++i) {
        putChar(message[i]);
    }

}
