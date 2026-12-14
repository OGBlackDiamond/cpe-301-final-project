// Host-only tests: g++ -std=c++11 -DGAME_TEST game.cpp game_test.cpp -o game_test
#ifdef GAME_TEST
#include <assert.h>
#define private public
#include "game.h"
#undef private

int main() {
    Game game(42);
    Game same(42);
    assert(game.currentPiece() == same.currentPiece());
    assert(game.nextPiece() == same.nextPiece());
    assert(game.heldPiece() == Game::Piece::None);
    assert(game.pixel(10, 0) && game.pixel(15, 4) && game.pixel(11, 9));
    assert(!game.pixel(-1, 0) && !game.pixel(16, 15));
    int previewCount = 0;
    for (int py = 5; py < 9; ++py)
        for (int px = 11; px < 16; ++px) previewCount += game.pixel(px, py);
    assert(previewCount == 4);
    const Game::Piece original = game.currentPiece();
    const Game::Piece firstNext = game.nextPiece();
    assert(game.hold());
    assert(game.heldPiece() == original && game.currentPiece() == firstNext);
    assert(!game.hold());
    game.hardDrop();
    assert(game.hold());
    assert(game.currentPiece() == original);

    game.reset(7);
    for (int row = 0; row < Game::BoardHeight; ++row) game.rows[row] = 0;
    // Two nearly full adjacent rows completed by the O piece.
    game.rows[14] = 0x3FC;
    game.rows[15] = 0x3FC;
    game.rows[13] = 1u << 4;
    game.active = Game::Piece::O;
    game.orientation = 0;
    game.x = 0;
    game.y = 0;
    game.hardDrop();
    assert(game.score() == 300 && game.lastLinesCleared() == 2);
    assert(game.rows[15] == (1u << 4));
    assert(game.rows[14] == 0);
    assert(!game.pixel(15, 15)); // 300: bit 0
    assert(game.pixel(13, 15));  // 300: bit 2

    game.reset(8);
    game.rows[0] = 0x3FF;
    game.spawn(Game::Piece::T);
    assert(game.isGameOver());
    assert(!game.move(1) && !game.rotate() && !game.hold() && !game.step());
    game.reset(8);
    assert(!game.isGameOver() && game.score() == 0);

    // Every bag contains exactly one of each piece.
    game.bagIndex = 7;
    unsigned int seen = 0;
    for (int i = 0; i < 7; ++i) {
        unsigned int bit = 1u << static_cast<unsigned int>(game.drawPiece());
        assert(!(seen & bit));
        seen |= bit;
    }
    assert(seen == 0x7F);

    // Out-of-bounds targets and blocked movement stay safe.
    game.active = Game::Piece::I;
    game.orientation = 0;
    game.x = 3;
    game.y = 0;
    game.moveTo(-1000);
    assert(game.pieceX() == 0);
    game.moveTo(1000);
    assert(game.pieceX() == 6);
    assert(game.rotate());
    return 0;
}
#endif
