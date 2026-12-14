#pragma once

#include <stdint.h>

// Board coordinates start at the top left. The game does not own a display,
// input device, or clock; the caller decides when to move, drop, and draw.
class Game {
public:
    static const int BoardWidth = 10;
    static const int BoardHeight = 16;
    static const int ScreenWidth = 16;
    static const int ScreenHeight = 16;
    static const uint32_t MaxScore = 0x3FFFFFFFUL; // 30 displayed bits

    enum class Piece : uint8_t { I, O, T, S, Z, J, L, None };

    // A nonzero seed makes the sequence reproducible. Zero selects a default.
    explicit Game(uint32_t seed = 1);
    void reset(uint32_t seed = 1);

    // Movement and rotation return false if blocked or the game is over.
    bool move(int dx);
    // Moves toward a desired left edge, stopping at the first obstruction.
    bool moveTo(int x);
    bool rotate(bool clockwise = true);
    // Advance one row; if blocked, lock the piece and spawn the next one.
    // Returns true if the active piece moved down, false if it locked or ended.
    bool step();
    // Lock immediately. Returns the distance traveled.
    int hardDrop();
    // One hold per piece; an empty hold consumes the next piece.
    bool hold();

    bool isGameOver() const;
    uint32_t score() const;
    // Number of rows cleared by the most recent lock; zero after reset.
    uint8_t lastLinesCleared() const;
    Piece currentPiece() const;
    Piece nextPiece() const;
    Piece heldPiece() const;
    int pieceX() const;
    int pieceY() const;

    // Settled cells only, or the composed settled + active board.
    bool settled(int x, int y) const;
    bool occupied(int x, int y) const;

    // Composed 16x16 display. Score is MSB-first, row-major in the 5x6
    // bottom-right region; leading zero bits are unlit.
    bool pixel(int x, int y) const;

private:
    struct Cell { int8_t x, y; };

    uint16_t rows[BoardHeight]; // low 10 bits per settled row
    Piece active, next, held;
    int8_t x, y;
    uint8_t orientation;
    bool holdUsed, gameOver;
    uint8_t lastCleared;
    uint32_t points, randomState;
    Piece bag[7];
    uint8_t bagIndex;

    static void cells(Piece piece, uint8_t rotation, Cell out[4]);
    static bool previewPixel(Piece piece, int x, int y);
    bool fits(Piece piece, uint8_t rotation, int atX, int atY) const;
    uint32_t random();
    Piece drawPiece();
    void spawn(Piece piece);
    void lockPiece();
};
