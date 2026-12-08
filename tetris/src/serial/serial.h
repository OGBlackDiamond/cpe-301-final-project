#pragma once

class Serial {
public:
    void begin(unsigned long U0baud);
    unsigned char available();

    unsigned char getChar();

    void print(char* message);

private:

    static volatile unsigned char* const UCSR0A;
    static volatile unsigned char* const UCSR0B;
    static volatile unsigned char* const UCSR0C;
    static volatile unsigned int* const UBRR0;
    static volatile unsigned char* const UDR0;

    void putChar(unsigned char U0pdata);

};

