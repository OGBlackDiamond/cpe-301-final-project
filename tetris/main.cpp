#include "main.h"

#include "src/debug.h"
#include <avr/interrupt.h>

#include "src/game/game.h"
#include "src/display_driver/display_driver.h"
#include "src/io/player_input.h"
#include "src/sound/sound.h"

namespace {

const unsigned long GravityIntervalMs = 600;
const unsigned long PotIntervalMs = 30;
const unsigned long DebounceIntervalMs = 25;
const unsigned long StartupDurationMs = 500;
const unsigned int PotMaximum = 683;
enum class SystemState { Startup, Waiting, Playing, GameOver, Error };
SystemState state = SystemState::Startup;
Game game;
DisplayDriver* display;
unsigned long lastGravity;
unsigned long lastPot;
unsigned long startupAt;

struct ButtonDebouncer {
    enum State { Released, PressCandidate, Pressed, ReleaseCandidate };
    State state;
    unsigned long since;

    bool update(unsigned char button, bool fallingEdge, unsigned long now) {
        const unsigned char pins[] = {2, 3, 18};
        const bool down = !digitalRead(pin(pins[button]));
        switch (state) {
            case Released:
                if (fallingEdge && down) {
                    state = PressCandidate;
                    since = now;
                }
                break;
            case PressCandidate:
                if (!down) {
                    state = Released;
                } else if (now - since >= DebounceIntervalMs) {
                    state = Pressed;
                    return true;
                }
                break;
            case Pressed:
                if (!down) {
                    state = ReleaseCandidate;
                    since = now;
                }
                break;
            case ReleaseCandidate:
                if (down) {
                    state = Pressed;
                } else if (now - since >= DebounceIntervalMs) {
                    state = Released;
                }
                break;
        }
        return false;
    }
};

ButtonDebouncer buttons[3] = {};

void setScreenPixel(int x, int y, bool on) {
    display->setPixel(Game::ScreenHeight - 1 - y, x, on);
}

void drawGame() {
    for (int y = 0; y < Game::ScreenHeight; ++y) {
        for (int x = 0; x < Game::ScreenWidth; ++x) {
            // Rotate the logical screen 90 degrees clockwise.
            setScreenPixel(x, y, game.pixel(x, y));
        }
    }
    display->renderDisplay();
}

void drawStatus(bool error) {
    display->clearBuffer();
    for (int y = 0; y < Game::ScreenHeight; ++y) {
        for (int x = 0; x < Game::ScreenWidth; ++x) {
            // X for an ADC fault; otherwise a play symbol for the ready screen.
            const bool on = error ? (x == y || x + y == 15)
                                  : (x >= 4 && x <= 11 &&
                                     y >= 4 + (x - 4) / 2 &&
                                     y <= 11 - (x - 4) / 2);
            setScreenPixel(x, y, on);
        }
    }
    display->renderDisplay();
}

void startGame(unsigned long now) {
    game.reset(micros());
    lastGravity = now;
    lastPot = now - PotIntervalMs;
    state = SystemState::Playing;
    startMusic();
    drawGame();
}

void enterError() {
    state = SystemState::Error;
    stopMusic();
    drawStatus(true);
}

void handleLock() {
    const uint8_t cleared = game.lastLinesCleared();
    if (cleared != 0) {
        Serial.print("Lines cleared: ");
        Serial.print(cleared);
        Serial.print("; score: ");
        Serial.println(game.score());
    }
    if (game.isGameOver()) {
        stopMusic();
        playSfx(Sfx::GameOver);
    } else if (cleared == 4) {
        playSfx(Sfx::Tetris);
    } else if (cleared != 0) {
        playSfx(Sfx::LineClear);
    } else {
        playSfx(Sfx::Drop);
    }
}

}

void startMain() {
    Serial.begin(9600);
    DPRINTLN("Starting Tetris");

    // Display initialization needs to happen after Arduino hardware startup.
    static DisplayDriver screen(16, 16);
    display = &screen;

    cli();
    PlayerInput::begin();
    soundInit(); // Initializes the sound timers and enables interrupts.
    state = SystemState::Startup;
    startupAt = millis();
    lastPot = startupAt - PotIntervalMs;
    drawStatus(false);
    playSfx(Sfx::LevelUp); // Short startup tune.
}

void updateMain() {
    const unsigned long now = millis();
    bool dirty = false;

    // Consume all three flags even at game over so stale presses aren't replayed.
    const bool rotatePressed = buttons[0].update(0, PlayerInput::consumePress(0), now);
    const bool holdPressed = buttons[1].update(1, PlayerInput::consumePress(1), now);
    const bool dropPressed = buttons[2].update(2, PlayerInput::consumePress(2), now);

    if (state == SystemState::Startup) {
        if (now - startupAt >= StartupDurationMs) state = SystemState::Waiting;
        return;
    }

    if (state == SystemState::Error) {
        // Power cycle to reinitialize after a fault.
        return;
    }

    if (state == SystemState::Waiting) {
        if (now - lastPot >= PotIntervalMs) {
            lastPot = now;
            unsigned int sample;
            if (!PlayerInput::trySamplePotentiometer(sample)) {
                enterError();
                return;
            }
        }
        if (rotatePressed) startGame(now);
        return;
    }

    if (state == SystemState::GameOver) {
        if (rotatePressed) startGame(now);
        return;
    }

    if (state == SystemState::Playing) {
        if (now - lastPot >= PotIntervalMs) {
            lastPot = now;
            // Map the measured 0..683 range to board columns 0..9.
            // moveTo stops at walls
            // and other pieces, including where a shape is wider than one cell.
            unsigned int pot;
            if (!PlayerInput::trySamplePotentiometer(pot)) {
                enterError();
                return;
            }
            if (pot > PotMaximum) pot = PotMaximum;
            const int target = (static_cast<unsigned long>(pot) * Game::BoardWidth) / (PotMaximum + 1UL);
            if (game.moveTo(target)) dirty = true;
        }

        if (rotatePressed && game.rotate()) {
            playSfx(Sfx::Rotate);
            dirty = true;
        }
        if (holdPressed && game.hold()) {
            Serial.println("Piece held");
            if (game.isGameOver()) {
                stopMusic();
                playSfx(Sfx::GameOver);
            }
            lastGravity = now;
            dirty = true;
        }
        if (dropPressed && !game.isGameOver()) {
            game.hardDrop();
            handleLock();
            lastGravity = now;
            dirty = true;
        } else if (!game.isGameOver() && now - lastGravity >= GravityIntervalMs) {
            const bool moved = game.step();
            lastGravity = now;
            if (!moved) handleLock();
            dirty = true;
        }
    }

    if (game.isGameOver()) state = SystemState::GameOver;
    if (dirty) drawGame();
}
