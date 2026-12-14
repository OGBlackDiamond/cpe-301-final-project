# CPE-301 Final Project: Tetris

### Author: Caden Feller - Group Number: 1

## About
This is an implementation of Tetris on the Arduino for my embedded systems final project. It does not use any libraries, including `Arduino.h`. The hardware interfaces were written to adapt a version of Tetris I made several years ago, see [Tetris](https://github.com/OGBlackDiamond/Tetris). Several improvements were also made. For more details, see the report.

P.S. The space in the bottom left is a score counter, it's a binary counter.

[![Watch the video](https://img.youtube.com/vi/T2-nXWPwrmM/hqdefault.jpg)](https://www.youtube.com/watch?v=NeOcWZmVUV0)

## Pin Assignments

| Peripheral | Signal | Arduino Pin | Notes |
|---|---|---|---|
| Potentiometer | Wiper | A0 (54) | Analog input, 10-bit ADC |
| Button (rotate) | Switch | 2 | Internal pull-up, active low, INT4 |
| Button (hold) | Switch | 3 | Internal pull-up, active low, INT5 |
| Button (hard drop) | Switch | 18 | Internal pull-up, active low, INT3 |
| 16x16 LED matrix | DIN | 48 | Data into the first MAX7219 |
| 16x16 LED matrix | CLK | 44 | Shift clock |
| 16x16 LED matrix | CS / LOAD | 46 | Latches a frame into the chain |
| Music buzzer | Tone | 11 | Driven by Timer1 |
| Sound effect buzzer | Tone | 12 | Driven by Timer3 |
| Serial (debug) | TX / RX | 1 / 0 | USB serial monitor at 9600 baud |
| Power | 5V / GND | 5V / GND | From the Mega's rails to the breadboards |

## Dependencies
* `arduino-cli`

## Building

### Arduino-CLI
The makefile includes several helpful tools to build the project with the Arduino CLI.
`make` points to the `deploy` target by default.

Targets:
* `build` - compiles the project
* `upload` - uploads the built project to the target device
* `deploy` - compiles and uploads the project, then opens the serial monitor
* `monitor` - opens the serial monitor to listen for debugging messages over the serial interface
