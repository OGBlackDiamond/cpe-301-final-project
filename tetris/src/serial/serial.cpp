#include "serial.h"

volatile unsigned char *myUCSR0A = (unsigned char *)0x00C0;
volatile unsigned char *myUCSR0B = (unsigned char *)0x00C1;
volatile unsigned char *myUCSR0C = (unsigned char *)0x00C2;
volatile unsigned int *myUBRR0 = (unsigned int *)0x00C4;
volatile unsigned char *myUDR0 = (unsigned char *)0x00C6;

void U0Init(unsigned long U0baud) {

    unsigned long FCPU = 16000000;
    unsigned int tbaud;
    tbaud = (FCPU / 16 / U0baud - 1);
    // Same as (FCPU / (16 * U0baud)) - 1;
    *myUCSR0A = 0x20;
    *myUCSR0B = 0x18;
    *myUCSR0C = 0x06;
    *myUBRR0 = tbaud;
}

unsigned char kbhit() { return *myUCSR0A & RDA; }

unsigned char getChar() { return *myUDR0; }

void putChar(unsigned char U0pdata) {
    while (!(*myUCSR0A & TBE));
    *myUDR0 = U0pdata;
}


void print(char* message) {

    // standard string terminator loop
    for (int i = 0; message[i] != '\0'; ++i) {
        putChar(message[i]);
    }

}
