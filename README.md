# CPE-301 Final Project: Tetris

### Author: Caden Feller - Group Number: 1

## About
This is an implementation of Tetris on the Arduino for my embedded systems final project. It does not use any libraries, including `Arduino.h`. The hardware interfaces were written to adapt a version of Tetris I made several years ago, see [Tetris](https://github.com/OGBlackDiamond/Tetris). Several improvements were also made. For more details, see the report.

[![Watch the video](https://img.youtube.com/vi/T2-nXWPwrmM/hqdefault.jpg)](https://www.youtube.com/shorts/T2-nXWPwrmM)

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
