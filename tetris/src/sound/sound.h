#pragma once

/*
 * Two passive buzzers:
 *   - pin 11 (PB5) plays the background music
 *   - pin 12 (PB6) plays one-shot sound effects
 *
 * The music and the effects use separate timers, so an effect can play over
 * the music without interrupting it.
 */

// one note of a song or sound effect
// freq is in Hz - a frequency of 0 is a rest
// dur_ms is how long the note lasts, in milliseconds
struct Note {
    unsigned int freq;
    unsigned int dur_ms;
};

// every sound effect the game can request
enum class Sfx : unsigned char {
    Move,
    Rotate,
    Drop,
    LineClear,
    Tetris,
    GameOver,
    LevelUp,
    Count
};

void soundInit();

void startMusic();

void stopMusic();

void playSfx(Sfx effect);
