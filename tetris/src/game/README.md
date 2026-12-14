# Game board

`Game` is independent of the display, input, sound, and game loop. It models a
10x16 board and a single active tetromino; settled rows use ten bits each.
Call `step()` for gravity, `move(-1)` / `move(1)` or `moveTo(x)` for horizontal
movement, `rotate()`, `hardDrop()`, and `hold()` as appropriate. `moveTo()`
stops at obstacles; `pieceX()` is the left edge of the normalized shape.
`step()` locks a piece when it cannot descend; `hardDrop()` locks immediately.
After a spawn collision, `isGameOver()` becomes true; `reset(seed)` starts over.
The seed makes the seven-piece shuffled bags repeatable; callers can choose a
seed later. Rotation has simple horizontal kicks rather than full SRS.

Line clears score 100, 300, 500, or 800 points for one through four lines,
respectively, matching modern level-1 values. There is no level multiplier or
drop bonus. The score saturates at 2^30 - 1 to fit the display.
`lastLinesCleared()` reports the most recent lock's clear count. A hold can be
used once per locked piece. Both hold and next show the unrotated shape.

`pixel(x, y)` supplies the composed 16x16 image, without touching hardware:

```text
columns 0..9   10    11..15
board          |     hold       rows 0..3
board          |     -----      row 4
board          |     next       rows 5..8
board          |     -----      row 9
board          |     score      rows 10..15
```

The 5x6 score is a 30-bit unsigned integer in row-major order: bit 29 is at
(11,10), bit 0 at (15,15), with leading zeroes off. Piece previews are
centered within each 5x4 box. No score labels fit on this display.
The caller can copy each `pixel(x, y)` into `DisplayDriver::setPixel()` and
then call `renderDisplay()`. No input mappings or clock are imposed here.
