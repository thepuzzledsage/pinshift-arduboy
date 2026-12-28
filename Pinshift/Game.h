#pragma once
#include <Arduboy2.h>
#include "World.h"

namespace pinshift {
enum Mode : uint8_t { Board, Cleared };

struct Cursor {
  int8_t col = 4, row = 2;
  int8_t x = cell(4), y = cell(2);

  void move(int8_t dx, int8_t dy) {
    if (col + dx >= 0 && col + dx < Grid::cols) col += dx;
    if (row + dy >= 0 && row + dy < Grid::rows) row += dy;
  }

  static void ease(int8_t &p, int8_t dest) {
    const int8_t d = dest - p;
    p += d > 0 ? (d * 2 + 4) / 5 : -((-d * 2 + 4) / 5);
  }
  void animate() {
    ease(x, cell(col));
    ease(y, cell(row));
  }

  int8_t over(const Room &room) const {
    for (uint8_t i = 0; i < room.count; ++i)
      if (room.deflectors[i].x == col && room.deflectors[i].y == row) return i;
    return -1;
  }
};

// Hard mode counts successful flips only, in room order.
constexpr uint8_t flipLimits[] PROGMEM = {
  3, 4, 6, 6, 6,
  6, 6, 7, 7, 7,
  7, 7, 8, 9, 9,
  9, 9, 9, 10, 10,
  10, 10, 10, 11, 11,
  11, 11, 12, 12, 13,
  13, 13, 13, 13, 13,
  14, 14, 14, 14, 14,
  14, 14, 14, 14, 14,
  15, 15, 15, 15, 16
};
static_assert(sizeof(flipLimits) == roomCount, "Each room needs a Hard limit");

struct Game {
  Mode mode = Board;
  World board;
  Cursor cursor;
  uint8_t previous = 0, repeat = 0, index = 0;
  uint8_t backHeld = 0, hint = 0;
  uint8_t yay = 0;
  // Zero waits for the first wall release. Only the portrait uses this sequence.
  uint8_t hitsToSmile = 0;
  uint16_t smileSeed = 0;
  static constexpr uint8_t unlimited = 255;
  uint8_t flipsLeft = unlimited;
  bool hard() const { return flipsLeft != unlimited; }

  void smile() {
    yay = 15;
    smileSeed = uint16_t(smileSeed * 25173u + 13849u);
    hitsToSmile = 8 + (((smileSeed >> 8) * 11u) >> 8);
  }
  // The first sample counts as 1, before any time has elapsed.
  static constexpr uint8_t resetDelay = 12; // 0.2 s at 60 Hz
  static constexpr uint8_t resetFill = 48;  // 0.8 s at 60 Hz
  static constexpr uint8_t resetTicks = 1 + resetDelay + resetFill;

  void begin() { start(0); }

  void start(uint8_t number) {
    index = number;
    if (hard()) flipsLeft = pgm_read_byte(&flipLimits[index]);
    board.load(rooms[number]);
    cursor = Cursor{};
    repeat = backHeld = hint = yay = 0;
    hitsToSmile = 0;
    mode = Board;
  }

  void gridInput(uint8_t keys, uint8_t pressed, int8_t dx, int8_t dy) {
    Cursor &c = cursor;
    if (hint) --hint;
    if (pressed & B_BUTTON) {
      backHeld = 1;
      return;
    }
    if (backHeld) {
      if (!(keys & B_BUTTON)) {
        backHeld = 0;
        hint = 36; // Only a release before reset triggers FIND.
        return;
      }
      if (++backHeld == resetTicks) start(index);
      return;
    }
    c.move(dx, dy);
    if (pressed & A_BUTTON) {
      const int8_t i = c.over(board.room);
      if (i >= 0 && flipsLeft) {
        board.flip(i);
        if (hard()) --flipsLeft;
        hint = 0;
      }
    }
  }

  void update(uint8_t keys) {
    const uint8_t pressed = keys & ~previous;
    const uint8_t changed = keys ^ previous;
    previous = keys;
    const uint8_t directions = UP_BUTTON | DOWN_BUTTON | LEFT_BUTTON | RIGHT_BUTTON;
    if ((changed & directions) || !(keys & directions)) repeat = 0;
    int8_t dx = 0, dy = 0;
    if (keys & directions) {
      if (!repeat) {
        dx = int8_t(bool(keys & RIGHT_BUTTON)) - int8_t(bool(keys & LEFT_BUTTON));
        dy = int8_t(bool(keys & DOWN_BUTTON)) - int8_t(bool(keys & UP_BUTTON));
        repeat = (pressed & directions) ? 17 : 7;
      }
      --repeat;
    }
    if (yay) --yay;
    if (mode == Cleared) {
      if (pressed & B_BUTTON) start(index);
      else if (pressed & A_BUTTON) start(index + 1 == roomCount ? 0 : index + 1);
      return;
    }
    gridInput(keys, pressed, dx, dy);
    if (mode != Board) return;
    cursor.animate();
    const Runner &r = board.runner;
    const bool compressed = r.contact == Wall && !r.released;
    if (board.step()) {
      mode = Cleared;
      yay = 30;
      backHeld = 0;
    } else {
      // Count a wall once on release and a deflector once on entry.
      const bool rebound = compressed && r.contact == Wall && r.released;
      const bool turn = r.contact == Mirror && !r.age;
      if (!hitsToSmile) {
        if (rebound) smile();
      } else if ((turn || rebound) && --hitsToSmile == 0) {
        smile();
      }
    }
  }
};
} // namespace pinshift
