#include "game.h"

namespace {

// Four (x,y) offsets per piece, like the Java implementation's block shapes.
// Coordinates are normalized after rotation, so x is always the left edge.
const int8_t Shapes[7][4][2] = {
    {{0, 0}, {1, 0}, {2, 0}, {3, 0}}, // I
    {{0, 0}, {1, 0}, {0, 1}, {1, 1}}, // O
    {{1, 0}, {0, 1}, {1, 1}, {2, 1}}, // T
    {{1, 0}, {2, 0}, {0, 1}, {1, 1}}, // S
    {{0, 0}, {1, 0}, {1, 1}, {2, 1}}, // Z
    {{0, 0}, {0, 1}, {1, 1}, {2, 1}}, // J
    {{2, 0}, {0, 1}, {1, 1}, {2, 1}}, // L
};

const uint16_t FullRow = (1u << Game::BoardWidth) - 1u;

}

Game::Game(uint32_t seed) { reset(seed); }

void Game::reset(uint32_t seed) {
    for (int row = 0; row < BoardHeight; ++row) rows[row] = 0;
    randomState = seed ? seed : 1;
    bagIndex = 7;
    points = 0;
    lastCleared = 0;
    held = Piece::None;
    holdUsed = false;
    gameOver = false;
    next = drawPiece();
    const Piece first = next;
    next = drawPiece();
    spawn(first);
}

uint32_t Game::random() {
    // xorshift32; the nonzero state never becomes zero.
    randomState ^= randomState << 13;
    randomState ^= randomState >> 17;
    randomState ^= randomState << 5;
    return randomState;
}

Game::Piece Game::drawPiece() {
    if (bagIndex == 7) {
        for (uint8_t i = 0; i < 7; ++i) bag[i] = static_cast<Piece>(i);
        for (uint8_t i = 6; i > 0; --i) {
            const uint8_t j = random() % (i + 1);
            const Piece temp = bag[i];
            bag[i] = bag[j];
            bag[j] = temp;
        }
        bagIndex = 0;
    }
    return bag[bagIndex++];
}

void Game::cells(Piece piece, uint8_t rotation, Cell out[4]) {
    const uint8_t type = static_cast<uint8_t>(piece);
    if (type >= 7) {
        for (int i = 0; i < 4; ++i) out[i] = {-1, -1};
        return;
    }
    for (int i = 0; i < 4; ++i) {
        out[i] = {Shapes[type][i][0], Shapes[type][i][1]};
    }
    // Rotating the square must not move its cells.
    if (piece == Piece::O) return;
    for (uint8_t turn = 0; turn < (rotation & 3); ++turn) {
        int8_t minX = 3;
        int8_t minY = 3;
        for (int i = 0; i < 4; ++i) {
            const int8_t oldX = out[i].x;
            out[i].x = 3 - out[i].y;
            out[i].y = oldX;
            if (out[i].x < minX) minX = out[i].x;
            if (out[i].y < minY) minY = out[i].y;
        }
        for (int i = 0; i < 4; ++i) {
            out[i].x -= minX;
            out[i].y -= minY;
        }
    }
}

bool Game::fits(Piece piece, uint8_t rotation, int atX, int atY) const {
    if (piece == Piece::None) return false;
    Cell parts[4];
    cells(piece, rotation, parts);
    for (int i = 0; i < 4; ++i) {
        const int px = atX + parts[i].x;
        const int py = atY + parts[i].y;
        if (px < 0 || px >= BoardWidth || py < 0 || py >= BoardHeight ||
            (rows[py] & (1u << px))) return false;
    }
    return true;
}

void Game::spawn(Piece piece) {
    active = piece;
    orientation = 0;
    x = 3;
    y = 0;
    if (!fits(active, orientation, x, y)) gameOver = true;
}

bool Game::move(int dx) {
    if (gameOver || (dx != -1 && dx != 1) ||
        !fits(active, orientation, x + dx, y)) return false;
    x += dx;
    return true;
}

bool Game::moveTo(int target) {
    if (gameOver) return false;
    if (target < 0) target = 0;
    if (target >= BoardWidth) target = BoardWidth - 1;
    bool moved = false;
    while (x != target && move(target < x ? -1 : 1)) moved = true;
    return moved;
}

bool Game::rotate(bool clockwise) {
    if (gameOver) return false;
    const uint8_t nextRotation = (orientation + (clockwise ? 1 : 3)) & 3;
    // Simple horizontal wall kicks, not the full Tetris SRS kick tables.
    const int8_t kicks[] = {0, -1, 1, -2, 2};
    for (unsigned int i = 0; i < sizeof(kicks) / sizeof(kicks[0]); ++i) {
        if (fits(active, nextRotation, x + kicks[i], y)) {
            x += kicks[i];
            orientation = nextRotation;
            return true;
        }
    }
    return false;
}

bool Game::step() {
    if (gameOver) return false;
    if (fits(active, orientation, x, y + 1)) {
        ++y;
        return true;
    }
    lockPiece();
    return false;
}

int Game::hardDrop() {
    if (gameOver) return 0;
    int distance = 0;
    while (fits(active, orientation, x, y + 1)) {
        ++y;
        ++distance;
    }
    lockPiece();
    return distance;
}

void Game::lockPiece() {
    Cell parts[4];
    cells(active, orientation, parts);
    for (int i = 0; i < 4; ++i) rows[y + parts[i].y] |= 1u << (x + parts[i].x);

    // Compact all non-full rows in one pass, including adjacent full rows.
    int dest = BoardHeight - 1;
    uint8_t cleared = 0;
    for (int src = BoardHeight - 1; src >= 0; --src) {
        if (rows[src] == FullRow) {
            ++cleared;
        } else {
            rows[dest--] = rows[src];
        }
    }
    while (dest >= 0) rows[dest--] = 0;
    // Modern guideline line-clear values at level 1; no level system yet.
    const uint16_t linePoints[] = {0, 100, 300, 500, 800};
    lastCleared = cleared;
    const uint16_t earned = linePoints[cleared];
    points = (points > MaxScore - earned) ? MaxScore : points + earned;
    holdUsed = false;
    const Piece incoming = next;
    next = drawPiece();
    spawn(incoming);
}

bool Game::hold() {
    if (gameOver || holdUsed) return false;
    const Piece incoming = held;
    held = active;
    if (incoming == Piece::None) {
        const Piece newPiece = next;
        next = drawPiece();
        spawn(newPiece);
    } else {
        spawn(incoming);
    }
    holdUsed = true;
    return true;
}

bool Game::isGameOver() const { return gameOver; }
uint32_t Game::score() const { return points; }
uint8_t Game::lastLinesCleared() const { return lastCleared; }
Game::Piece Game::currentPiece() const { return active; }
Game::Piece Game::nextPiece() const { return next; }
Game::Piece Game::heldPiece() const { return held; }
int Game::pieceX() const { return x; }
int Game::pieceY() const { return y; }

bool Game::settled(int px, int py) const {
    return px >= 0 && px < BoardWidth && py >= 0 && py < BoardHeight &&
           (rows[py] & (1u << px));
}

bool Game::occupied(int px, int py) const {
    if (px < 0 || px >= BoardWidth || py < 0 || py >= BoardHeight) return false;
    if (settled(px, py)) return true;
    if (gameOver) return false;
    Cell parts[4];
    cells(active, orientation, parts);
    for (int i = 0; i < 4; ++i) {
        if (x + parts[i].x == px && y + parts[i].y == py) return true;
    }
    return false;
}

bool Game::previewPixel(Piece piece, int px, int py) {
    if (piece == Piece::None) return false;
    Cell parts[4];
    cells(piece, 0, parts);
    int width = 0;
    int height = 0;
    for (int i = 0; i < 4; ++i) {
        if (parts[i].x + 1 > width) width = parts[i].x + 1;
        if (parts[i].y + 1 > height) height = parts[i].y + 1;
    }
    const int offsetX = (5 - width) / 2;
    const int offsetY = (4 - height) / 2;
    for (int i = 0; i < 4; ++i) {
        if (parts[i].x + offsetX == px && parts[i].y + offsetY == py) return true;
    }
    return false;
}

bool Game::pixel(int px, int py) const {
    if (px < 0 || px >= ScreenWidth || py < 0 || py >= ScreenHeight) return false;
    if (px < BoardWidth) return occupied(px, py);
    if (px == 10 || py == 4 || py == 9) return true;
    if (py < 4) return previewPixel(held, px - 11, py);
    if (py < 9) return previewPixel(next, px - 11, py - 5);
    const uint8_t bit = 29 - ((py - 10) * 5 + (px - 11));
    return (points & (1UL << bit)) != 0;
}
