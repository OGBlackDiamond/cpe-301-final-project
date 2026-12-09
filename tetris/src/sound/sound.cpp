#include "sound.h"

#include <avr/interrupt.h>
#include <avr/io.h>

#include "../io/gpio.h"

namespace {

// --------------------------------------------
// Manual register addresses for the ATmega2560
// --------------------------------------------

// Timer1 (16-bit) - music tone
volatile unsigned char* const tccr1a = (volatile unsigned char*) 0x80;
volatile unsigned char* const tccr1b = (volatile unsigned char*) 0x81;
volatile unsigned int*  const tcnt1  = (volatile unsigned int*)  0x84;
volatile unsigned char* const timsk1 = (volatile unsigned char*) 0x6F;
volatile unsigned char* const tifr1  = (volatile unsigned char*) 0x36;

// Timer2 (8-bit) - 1 ms tick that advances the notes
volatile unsigned char* const tccr2a = (volatile unsigned char*) 0xB0;
volatile unsigned char* const tccr2b = (volatile unsigned char*) 0xB1;
volatile unsigned char* const tcnt2  = (volatile unsigned char*) 0xB2;
volatile unsigned char* const ocr2a  = (volatile unsigned char*) 0xB3;
volatile unsigned char* const timsk2 = (volatile unsigned char*) 0x70;
volatile unsigned char* const tifr2  = (volatile unsigned char*) 0x37;

// Timer3 (16-bit) - sound effect tone
volatile unsigned char* const tccr3a = (volatile unsigned char*) 0x90;
volatile unsigned char* const tccr3b = (volatile unsigned char*) 0x91;
volatile unsigned int*  const tcnt3  = (volatile unsigned int*)  0x94;
volatile unsigned char* const timsk3 = (volatile unsigned char*) 0x71;
volatile unsigned char* const tifr3  = (volatile unsigned char*) 0x38;

// Arduino pin 11 plays the music, pin 12 plays sound effects.
const unsigned char MUSIC_PIN = 11;
const unsigned char SFX_PIN   = 12;

constexpr unsigned long CPU_HZ = 16000000UL;
constexpr unsigned int  TONE_PRESCALER = 8;
constexpr unsigned int  ARTICULATION_MS = 12; // gap that separates repeated notes

// ---------------------------------------------------------------------------
// Note frequencies (equal temperament, A4 = 440 Hz)
// ---------------------------------------------------------------------------

constexpr unsigned int G3 = 196;
constexpr unsigned int C4 = 262;
constexpr unsigned int E4 = 330;
constexpr unsigned int G4 = 392;
constexpr unsigned int A4 = 440;
constexpr unsigned int B4 = 494;
constexpr unsigned int C5 = 523;
constexpr unsigned int D5 = 587;
constexpr unsigned int E5 = 659;
constexpr unsigned int F5 = 698;
constexpr unsigned int G5 = 784;
constexpr unsigned int A5 = 880;
constexpr unsigned int C6 = 1047;
constexpr unsigned int D6 = 1175;
constexpr unsigned int E6 = 1319;

constexpr unsigned int QUARTER  = 400;
constexpr unsigned int EIGHTH   = 200;
constexpr unsigned int DOTTED_Q = 600;
constexpr unsigned int REST_MS  = 400;

// ---------------------------------------------------------------------------
// Songs and effects
// ---------------------------------------------------------------------------

// Korobeiniki ("Tetris theme A"), 8 bars, in E minor.
const Note tetrisTheme[] = {
    // bar 1
    {E5, QUARTER}, {B4, EIGHTH}, {C5, EIGHTH}, {D5, QUARTER}, {C5, EIGHTH}, {B4, EIGHTH},
    // bar 2
    {A4, QUARTER}, {A4, EIGHTH}, {C5, EIGHTH}, {E5, QUARTER}, {D5, EIGHTH}, {C5, EIGHTH},
    // bar 3
    {B4, QUARTER}, {B4, EIGHTH}, {C5, EIGHTH}, {D5, QUARTER}, {E5, QUARTER},
    // bar 4
    {C5, QUARTER}, {A4, QUARTER}, {A4, QUARTER}, {0, REST_MS},
    // bar 5
    {D5, DOTTED_Q}, {F5, EIGHTH}, {A5, QUARTER}, {G5, EIGHTH}, {F5, EIGHTH},
    // bar 6
    {E5, DOTTED_Q}, {C5, EIGHTH}, {E5, QUARTER}, {D5, EIGHTH}, {C5, EIGHTH},
    // bar 7
    {B4, QUARTER}, {B4, EIGHTH}, {C5, EIGHTH}, {D5, QUARTER}, {E5, QUARTER},
    // bar 8
    {C5, QUARTER}, {A4, QUARTER}, {A4, QUARTER}, {0, REST_MS},
};

const Note moveSfx[]     = {{C6, 25}};
const Note rotateSfx[]   = {{A5, 20}, {D6, 20}};
const Note dropSfx[]     = {{300, 40}, {200, 60}};
const Note lineClearSfx[] = {{C5, 50}, {E5, 50}, {G5, 50}, {C6, 80}};
const Note tetrisSfx[]   = {{C5, 50}, {E5, 50}, {G5, 50}, {C6, 50}, {G5, 50}, {C6, 80}, {E6, 100}};
const Note gameOverSfx[] = {{G4, 150}, {E4, 150}, {C4, 150}, {G3, 300}};
const Note levelUpSfx[]  = {{C5, 60}, {E5, 60}, {G5, 60}, {C6, 120}};

struct SfxEntry {
    const Note* notes;
    unsigned int length;
};

const SfxEntry sfxTable[] = {
    {moveSfx,      sizeof(moveSfx)      / sizeof(moveSfx[0])},
    {rotateSfx,    sizeof(rotateSfx)    / sizeof(rotateSfx[0])},
    {dropSfx,      sizeof(dropSfx)      / sizeof(dropSfx[0])},
    {lineClearSfx, sizeof(lineClearSfx) / sizeof(lineClearSfx[0])},
    {tetrisSfx,    sizeof(tetrisSfx)    / sizeof(tetrisSfx[0])},
    {gameOverSfx,  sizeof(gameOverSfx)  / sizeof(gameOverSfx[0])},
    {levelUpSfx,   sizeof(levelUpSfx)   / sizeof(levelUpSfx[0])},
};

static_assert(sizeof(sfxTable) / sizeof(sfxTable[0]) == (unsigned int) Sfx::Count,
              "sfxTable must have one entry per Sfx value");

// ---------------------------------------------------------------------------
// Playback state
// ---------------------------------------------------------------------------

struct Voice {
    const Note* volatile notes;
    volatile unsigned int length;
    volatile unsigned int index;
    volatile unsigned int ticks;     // half-period in timer clocks, 0 = silent
    volatile unsigned int remaining; // milliseconds left on the current note
    volatile unsigned int gap;       // remaining value at which the tone is cut
    volatile unsigned char active;
    volatile unsigned char loop;
    volatile unsigned char* tccr;
    volatile unsigned int* tcnt;
    volatile unsigned char* tifr;
    Pin pin;
};

Voice music;
Voice sfxVoice;

// ---------------------------------------------------------------------------
// Interrupt helpers
// ---------------------------------------------------------------------------

unsigned char irqSave() {
    unsigned char sreg = SREG;
    cli();
    return sreg;
}

void irqRestore(unsigned char sreg) {
    SREG = sreg;
}

// ---------------------------------------------------------------------------
// Voice control
// ---------------------------------------------------------------------------

// Number of timer clocks in half of one period.
// With a prescaler of 8 this is 1,000,000 / freq.
unsigned int ticksFor(unsigned int freq) {
    if (freq == 0) {
        return 0;
    }

    unsigned long ticks = CPU_HZ / (2UL * TONE_PRESCALER * freq);

    if (ticks == 0) {
        return 1;
    }
    if (ticks > 65535UL) {
        return 65535;
    }
    return (unsigned int) ticks;
}

void silenceVoice(Voice& v) {
    *v.tccr &= 0xF8;   // clear the clock-select bits, stopping the timer
    *v.tifr = 0x01;    // clear any pending overflow
    digitalWrite(v.pin, false);
}

void startTone(Voice& v) {
    *v.tccr &= 0xF8;
    *v.tifr = 0x01;
    *v.tcnt = (unsigned int) (65536UL - v.ticks);
    *v.tccr |= 0x02;   // prescaler 8, start counting
}

void loadVoice(Voice& v) {
    Note n = v.notes[v.index];

    v.remaining = (n.dur_ms != 0) ? n.dur_ms : 1;
    v.gap = v.loop ? ARTICULATION_MS : 0;
    if (v.gap >= v.remaining) {
        v.gap = 0;
    }

    v.ticks = ticksFor(n.freq);
    if (v.ticks == 0) {
        silenceVoice(v);
    } else {
        startTone(v);
    }
}

void advanceVoice(Voice& v) {
    ++v.index;

    if (v.index >= v.length) {
        if (v.loop) {
            v.index = 0;
        } else {
            v.active = 0;
            v.ticks = 0;
            silenceVoice(v);
            return;
        }
    }

    loadVoice(v);
}

void tickVoice(Voice& v) {
    if (!v.active) {
        return;
    }

    if (v.remaining != 0) {
        --v.remaining;
        if (v.gap != 0 && v.remaining == v.gap) {
            silenceVoice(v); // short gap so repeated notes are distinct
        }
    }

    if (v.remaining == 0) {
        advanceVoice(v);
    }
}

} // namespace

// ---------------------------------------------------------------------------
// Interrupt handlers
// ---------------------------------------------------------------------------

// Timer2 compare match: one tick every millisecond.
ISR(TIMER2_COMPA_vect) {
    tickVoice(music);
    tickVoice(sfxVoice);
}

// Timer1 overflow: half of the music note's period has elapsed.
ISR(TIMER1_OVF_vect) {
    unsigned int ticks = music.ticks;

    if (ticks == 0) {
        *tccr1b &= 0xF8;
        return;
    }

    *tccr1b &= 0xF8;
    *tcnt1 = (unsigned int) (65536UL - ticks);
    *tccr1b |= 0x02;
    digitalToggle(music.pin);
}

// Timer3 overflow: half of the sound effect note's period has elapsed.
ISR(TIMER3_OVF_vect) {
    unsigned int ticks = sfxVoice.ticks;

    if (ticks == 0) {
        *tccr3b &= 0xF8;
        return;
    }

    *tccr3b &= 0xF8;
    *tcnt3 = (unsigned int) (65536UL - ticks);
    *tccr3b |= 0x02;
    digitalToggle(sfxVoice.pin);
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void soundInit() {
    // Both buzzer pins are outputs, driven low.
    Pin musicPin = pin(MUSIC_PIN);
    Pin sfxPin = pin(SFX_PIN);

    pinMode(musicPin, true);
    pinMode(sfxPin, true);
    digitalWrite(musicPin, false);
    digitalWrite(sfxPin, false);

    // Tone timers: normal mode, stopped, overflow interrupt enabled.
    *tccr1a = 0x00;
    *tccr1b = 0x00;
    *tifr1  = 0x01;
    *timsk1 = 0x01;

    *tccr3a = 0x00;
    *tccr3b = 0x00;
    *tifr3  = 0x01;
    *timsk3 = 0x01;

    // Timer2: CTC, prescaler 64. 16 MHz / 64 / 250 = 1 kHz, so one compare
    // match per millisecond.
    *tccr2a = 0x02;
    *tcnt2  = 0;
    *ocr2a  = 249;
    *tifr2  = 0x02;
    *timsk2 = 0x02;
    *tccr2b = 0x04; // start the clock

    // Wire each voice to its timer and pin.
    music.active = 0;
    music.ticks = 0;
    music.loop = 0;
    music.tccr = tccr1b;
    music.tcnt = tcnt1;
    music.tifr = tifr1;
    music.pin = musicPin;

    sfxVoice.active = 0;
    sfxVoice.ticks = 0;
    sfxVoice.loop = 0;
    sfxVoice.tccr = tccr3b;
    sfxVoice.tcnt = tcnt3;
    sfxVoice.tifr = tifr3;
    sfxVoice.pin = sfxPin;

    sei();
}

void startMusic() {
    unsigned char sreg = irqSave();

    music.notes = tetrisTheme;
    music.length = sizeof(tetrisTheme) / sizeof(tetrisTheme[0]);
    music.index = 0;
    music.loop = 1;
    music.active = 1;
    loadVoice(music);

    irqRestore(sreg);
}

void stopMusic() {
    unsigned char sreg = irqSave();

    music.active = 0;
    music.ticks = 0;
    silenceVoice(music);

    irqRestore(sreg);
}

void playSfx(Sfx effect) {
    unsigned char which = (unsigned char) effect;
    if (which >= (unsigned char) Sfx::Count) {
        return;
    }

    unsigned char sreg = irqSave();

    sfxVoice.notes = sfxTable[which].notes;
    sfxVoice.length = sfxTable[which].length;
    sfxVoice.index = 0;
    sfxVoice.loop = 0;
    sfxVoice.active = 1;
    loadVoice(sfxVoice);

    irqRestore(sreg);
}
