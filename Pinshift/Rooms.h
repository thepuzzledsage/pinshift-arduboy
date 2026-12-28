#pragma once
#include <avr/pgmspace.h>
#include "Booster.h"

namespace pinshift {
constexpr int8_t cell(int8_t tile) { return Grid::origin + Grid::pitch * tile; }
constexpr Point tile(int8_t col, int8_t row) { return {cell(col), cell(row)}; }

enum Axis : uint8_t { Unused, Across, Vertical };
enum Tilt : uint8_t { Slash, Backslash };

// A fixed, double-sided bar used in the physics lab.
struct Bumper {
  Point centre;
  Axis axis;
  bool hit(const Runner &r) const {
    if (axis == Vertical)
      return r.y == centre.y && (centre.x - r.x) * r.dx == 5;
    if (axis == Across)
      return r.x == centre.x && (centre.y - r.y) * r.dy == 5;
    return false;
  }
};

// A stationary deflector sitting on a single grid cell. Pressing A flips it.
struct Deflector {
  int8_t x, y; // In grid cells (col, row)
  Tilt tilt;
};

// Outer-wall doorway. Disabled when col < 0 (used by the physics lab).
struct Door {
  int8_t col, row;
  int8_t dx, dy; // Outward unit direction for Exit, inward for Entry
  bool enabled() const { return col >= 0; }
};

constexpr Bumper bumperAt(int8_t col, int8_t row, Axis axis) {
  return {tile(col, row), axis};
}
constexpr Booster boosterAt(int8_t col, int8_t row, Facing direction) {
  return {cell(col), cell(row), direction, Booster::capacity, 0};
}

// Each wallRows[row] bit (1 << col) marks a solid internal wall block.
constexpr uint16_t wm(int8_t c) { return uint16_t(1u) << c; }

// The playable rooms have perimeter doors and no lab equipment.
// One byte per deflector, one per door and ten bits per wall row.
struct PackedPiece {
  uint8_t bits;
  constexpr PackedPiece(uint8_t x=0, uint8_t y=0, Tilt tilt=Slash)
      : bits(x | (y << 4) | (tilt << 7)) {}
};
struct PackedDoor {
  uint8_t bits;
  constexpr PackedDoor(int x, int y, int dx, int dy)
      : bits((dx ? y : x) | (dy ? 16 : 0) | (dx + dy < 0 ? 32 : 0)) {}
};
struct Walls {
  uint8_t low[6], high[2];
  constexpr Walls(unsigned a,unsigned b,unsigned c,unsigned d,unsigned e,unsigned f)
      : low{uint8_t(a),uint8_t(b),uint8_t(c),uint8_t(d),uint8_t(e),uint8_t(f)},
        high{uint8_t((a>>8) | ((b>>8)<<2) | ((c>>8)<<4) | ((d>>8)<<6)),
             uint8_t((e>>8) | ((f>>8)<<2))} {}
};
struct PackedRoom {
  PackedDoor entry, exit;
  uint8_t count;
  Walls walls;
  PackedPiece deflectors[16];
};
static_assert(sizeof(PackedRoom) == 27, "Unexpected room layout");

struct Room {
  Door entry, exit;
  static constexpr uint8_t width = Grid::width;
  uint8_t count;
  uint16_t wallRows[Grid::rows];
  Deflector deflectors[16];

  static Door decode(const PackedDoor &door, bool incoming) {
    const uint8_t bits = pgm_read_byte(&door.bits);
    const int8_t position = bits & 15;
    const bool negative = bits & 32;
    const int8_t direction = negative ? -1 : 1;
    const bool farEdge = negative == incoming;
    if (bits & 16)
      return {position, int8_t(farEdge ? Grid::rows-1 : 0), 0, direction};
    return {int8_t(farEdge ? Grid::cols-1 : 0), position, direction, 0};
  }

  void load(const PackedRoom &src) {
    entry = decode(src.entry, true);
    exit = decode(src.exit, false);
    count = pgm_read_byte(&src.count);
    uint8_t high = 0;
    for (uint8_t i=0; i<Grid::rows; ++i) {
      if (!(i & 3)) high = pgm_read_byte(&src.walls.high[i/4]);
      wallRows[i] = pgm_read_byte(&src.walls.low[i]) | (uint16_t(high & 3) << 8);
      high >>= 2;
    }
    for (uint8_t i=0; i<count; ++i) {
      const uint8_t bits = pgm_read_byte(&src.deflectors[i].bits);
      deflectors[i] = {int8_t(bits & 15), int8_t((bits >> 4) & 7), Tilt(bits >> 7)};
    }
  }

  bool isWall(int8_t col, int8_t row) const {
    if (col < 0 || col >= Grid::cols || row < 0 || row >= Grid::rows) return false;
    return (wallRows[row] & (uint16_t(1u) << col)) != 0;
  }
};

// Entry, exit, deflector count, six wall masks, deflectors in original order.
const PackedRoom rooms[] PROGMEM = {
  // Room 1 — First Flip (1 deflector, 1 flip: \ -> /)
  // Entry (0,3) E, Exit (6,0) N, wall pillar at col 8 rows 2..4
  {{0, 3, 1, 0}, {6, 0, 0, -1}, 1,
   {0, 0, wm(8), wm(8), wm(8), 0},
   {{6, 3, Backslash}}},

  // Room 2 — Over the Wall (2 deflectors, 2 flips: \\ -> //)
  // Entry (0,4) E, Exit (9,1) E, tall wall at col 5 rows 2..5
  {{0, 4, 1, 0}, {9, 1, 1, 0}, 2,
   {0, 0, wm(5), wm(5), wm(5), wm(5)},
   {{3, 4, Backslash}, {3, 1, Backslash}}},

  // Room 3 — Under and Over (4 deflectors, 4 flips: //\\ -> \\//)
  // Entry (0,1) E, Exit (9,1) E, walls col 4 rows 0..3 & col 7 rows 3..5
  {{0, 1, 1, 0}, {9, 1, 1, 0}, 4,
   {wm(4), wm(4), wm(4), wm(4) | wm(7), wm(7), wm(7)},
   {{2, 1, Slash}, {2, 4, Slash}, {6, 4, Backslash}, {6, 1, Backslash}}},

  // Room 4 — Switchback (5 deflectors, 4 flips: \\/\\ -> //\\/)
  // Entry (9,1) W, Exit (1,5) S, walls col 5 rows 0..2 & col 3 rows 2..5
  {{9, 1, -1, 0}, {1, 5, 0, 1}, 5,
   {wm(5), wm(5), wm(5) | wm(3), wm(3), wm(3), wm(3)},
   {{7, 1, Backslash}, {7, 4, Backslash}, {4, 4, Slash}, {4, 1, Backslash}, {1, 1, Backslash}}},

  // Room 5 — The Gallery (6 deflectors, 6 flips: \//\\\ -> /\\///)
  // Entry (1,5) N, Exit (8,0) N, walls col 3 rows 3..5, col 5 rows 0..3, col 7 rows 2..4
  {{1, 5, 0, -1}, {8, 0, 0, -1}, 6,
   {wm(5), wm(5), wm(5) | wm(7), wm(3) | wm(5) | wm(7), wm(3) | wm(7), wm(3)},
   {{1, 2, Backslash}, {4, 2, Slash}, {4, 4, Slash}, {6, 4, Backslash}, {6, 1, Backslash}, {8, 1, Backslash}}},

  // Room 6 - The Weave
  {{0,4,1,0},{9,1,1,0},6,{64,64,64,218,8,8},{{2,4,Backslash},{2,1,Slash},{5,1,Slash},{5,4,Backslash},{8,4,Backslash},{8,1,Backslash}}},

  // Room 7 - The Fold
  {{9,1,-1,0},{0,3,-1,0},6,{322,2,6,256,256,256},{{3,1,Backslash},{3,4,Slash},{7,4,Slash},{7,2,Slash},{5,2,Slash},{5,3,Backslash}}},

  // Room 8 - Twin Crossings
  {{3,5,0,-1},{5,5,0,1},6,{180,640,4,148,512,0},{{3,1,Slash},{1,1,Slash},{1,4,Slash},{8,4,Backslash},{8,2,Slash},{5,2,Backslash}}},

  // Room 9 - Switchyard
  {{0,2,1,0},{9,3,1,0},6,{73,320,0,13,1,328},{{7,2,Slash},{7,4,Backslash},{1,4,Slash},{1,1,Backslash},{5,1,Backslash},{5,3,Slash}}},

  // Room 10 - The Knot
  {{0,3,1,0},{9,2,1,0},6,{164,21,0,0,513,185},{{8,3,Backslash},{8,1,Slash},{6,1,Backslash},{6,4,Slash},{1,4,Slash},{1,2,Backslash}}},

  // Room 11 - The Hook
  {{8,0,0,1},{9,2,1,0},7,{150,128,0,0,640,204},{{8,3,Slash},{2,3,Slash},{2,1,Backslash},{5,1,Backslash},{5,4,Backslash},{1,4,Slash},{1,2,Backslash}}},

  // Room 12 - The Overpass
  {{9,3,-1,0},{2,5,0,1},7,{256,256,329,0,536,256},{{1,3,Slash},{1,1,Backslash},{7,1,Backslash},{7,4,Backslash},{5,4,Slash},{5,0,Slash},{2,0,Slash}}},

  // Room 13 - Double Back
  {{0,4,1,0},{0,3,-1,0},8,{84,65,512,256,256,320},{{7,4,Backslash},{7,2,Slash},{1,2,Backslash},{1,5,Slash},{3,5,Slash},{3,1,Backslash},{5,1,Backslash},{5,3,Backslash}}},

  // Room 14 - The Loom
  {{9,2,-1,0},{6,5,0,1},9,{256,257,1,0,416,10},{{2,2,Backslash},{2,4,Slash},{4,4,Slash},{4,1,Backslash},{7,1,Slash},{7,3,Backslash},{1,3,Slash},{1,0,Backslash},{6,0,Backslash}}},

  // Room 15 - The Labyrinth
  {{2,0,0,1},{9,3,1,0},9,{880,0,1,0,513,2},{{2,4,Slash},{8,4,Slash},{8,2,Slash},{3,2,Backslash},{3,5,Slash},{7,5,Slash},{7,1,Slash},{1,1,Backslash},{1,3,Slash}}},

  // Room 16 - The Needle
  {{0,2,1,0},{6,5,0,1},9,{128,513,512,1,1,410},{{7,2,Slash},{7,4,Backslash},{2,4,Slash},{2,1,Slash},{8,1,Slash},{8,3,Backslash},{1,3,Slash},{1,0,Backslash},{6,0,Backslash}}},

  // Room 17 - The Spindle
  {{9,1,-1,0},{0,2,-1,0},10,{448,1,0,640,513,14},{{1,1,Backslash},{1,3,Slash},{6,3,Slash},{6,5,Backslash},{4,5,Backslash},{4,0,Backslash},{2,0,Slash},{2,4,Slash},{8,4,Backslash},{8,2,Slash}}},

  // Room 18 - Hourglass
  {{0,2,1,0},{9,3,1,0},10,{256,1,672,0,513,643},{{3,2,Slash},{3,5,Slash},{6,5,Slash},{6,0,Slash},{2,0,Slash},{2,4,Slash},{8,4,Backslash},{8,1,Backslash},{1,1,Backslash},{1,3,Slash}}},

  // Room 19 - High Wire
  {{3,0,0,1},{9,2,1,0},11,{22,513,0,513,1,384},{{3,3,Slash},{7,3,Backslash},{7,0,Slash},{5,0,Slash},{5,5,Backslash},{2,5,Backslash},{2,1,Backslash},{8,1,Backslash},{8,4,Backslash},{1,4,Slash},{1,2,Backslash}}},

  // Room 20 - Grand Junction
  {{9,4,-1,0},{0,3,-1,0},12,{14,513,512,0,1,512},{{6,4,Slash},{6,0,Slash},{4,0,Slash},{4,4,Backslash},{1,4,Slash},{1,2,Backslash},{7,2,Backslash},{7,5,Backslash},{2,5,Backslash},{2,1,Backslash},{8,1,Slash},{8,3,Backslash}}},

  // Room 21 - The Plunge
  {{6,0,0,1},{3,5,0,1},12,{769,513,0,513,512,5},{{6,4,Slash},{1,4,Slash},{1,2,Backslash},{8,2,Slash},{8,5,Backslash},{4,5,Backslash},{4,0,Slash},{2,0,Slash},{2,3,Slash},{7,3,Backslash},{7,1,Slash},{3,1,Backslash}}},

  // Room 22 - Double Take
  {{9,3,-1,0},{9,2,1,0},12,{513,0,1,0,1,519},{{1,3,Slash},{1,1,Backslash},{3,1,Slash},{3,4,Slash},{8,4,Backslash},{8,1,Slash},{4,1,Backslash},{4,5,Slash},{6,5,Slash},{6,0,Slash},{2,0,Slash},{2,2,Slash}}},

  // Room 23 - Cross Stitch
  {{0,3,1,0},{9,2,1,0},12,{513,0,1,0,512,769},{{8,3,Backslash},{8,1,Slash},{5,1,Backslash},{5,5,Backslash},{3,5,Backslash},{3,1,Slash},{1,1,Backslash},{1,4,Slash},{7,4,Backslash},{7,0,Slash},{2,0,Slash},{2,2,Slash}}},

  // Room 24 - The Rhino
  {{9,3,-1,0},{0,5,-1,0},12,{643,1,512,1,0,512},{{2,3,Slash},{2,1,Backslash},{8,1,Slash},{8,4,Backslash},{1,4,Slash},{1,2,Backslash},{7,2,Slash},{7,5,Backslash},{5,5,Backslash},{5,0,Slash},{3,0,Backslash},{3,5,Backslash}}},

  // Room 25 - The Lattice
  {{0,2,1,0},{9,3,1,0},12,{1,512,0,0,513,771},{{8,2,Backslash},{8,0,Slash},{6,0,Backslash},{6,5,Backslash},{4,5,Backslash},{4,0,Slash},{2,0,Backslash},{2,4,Slash},{7,4,Backslash},{7,1,Slash},{1,1,Backslash},{1,3,Slash}}},
  // Room 26 - The Climb
  {{0,3,1,0},{2,0,0,-1},13,{771,1,0,0,1,416},{{7,3,Backslash},{7,1,Slash},{3,1,Backslash},{3,5,Backslash},{1,5,Backslash},{1,2,Backslash},{9,2,Slash},{9,4,Slash},{6,4,Slash},{6,0,Slash},{4,0,Slash},{4,4,Backslash},{2,4,Slash}}},
  // Room 27 - Undertow
  {{2,0,0,1},{0,2,-1,0},13,{17,512,0,513,768,897},{{2,3,Slash},{7,3,Backslash},{7,1,Slash},{5,1,Backslash},{5,5,Backslash},{3,5,Backslash},{3,1,Slash},{1,1,Backslash},{1,4,Slash},{6,4,Backslash},{6,0,Backslash},{8,0,Backslash},{8,2,Backslash}}},
  // Room 28 - The Viaduct
  {{2,0,0,1},{9,0,0,-1},14,{257,0,0,0,0,512},{{2,4,Slash},{4,4,Backslash},{4,0,Backslash},{6,0,Backslash},{6,4,Slash},{8,4,Backslash},{8,2,Slash},{0,2,Backslash},{0,5,Backslash},{7,5,Slash},{7,1,Slash},{1,1,Backslash},{1,3,Slash},{9,3,Backslash}}},
  // Room 29 - Fishhook
  {{0,3,1,0},{1,5,0,1},15,{259,1,0,0,1,521},{{9,3,Backslash},{9,1,Backslash},{7,1,Backslash},{7,5,Backslash},{5,5,Backslash},{5,1,Slash},{2,1,Backslash},{2,4,Slash},{4,4,Backslash},{4,0,Backslash},{6,0,Backslash},{6,4,Slash},{8,4,Backslash},{8,2,Slash},{1,2,Backslash}}},
  // Room 30 - The Crown
  {{1,0,0,1},{3,0,0,-1},16,{513,1,0,1,1,259},{{1,2,Slash},{9,2,Slash},{9,4,Slash},{7,4,Slash},{7,0,Slash},{5,0,Slash},{5,4,Backslash},{2,4,Slash},{2,1,Backslash},{4,1,Slash},{4,5,Slash},{6,5,Slash},{6,1,Backslash},{8,1,Slash},{8,3,Backslash},{3,3,Slash}}},
  // Room 31 - The Long Way
  {{6,5,0,-1},{9,0,0,-1},16,{0,32,0,0,0,769},{{6,0,Slash},{0,0,Slash},{0,2,Backslash},{3,2,Slash},{3,5,Slash},{4,5,Slash},{4,2,Backslash},{8,2,Backslash},{8,1,Slash},{7,1,Backslash},{7,4,Backslash},{1,4,Slash},{1,1,Backslash},{2,1,Slash},{2,3,Slash},{9,3,Backslash}}},
  // Room 32 - Close Shave
  {{7,0,0,1},{9,0,0,-1},16,{4,8,0,0,512,512},{{7,5,Backslash},{0,5,Backslash},{0,1,Slash},{1,1,Slash},{1,3,Slash},{8,3,Backslash},{8,1,Slash},{6,1,Backslash},{6,4,Backslash},{5,4,Slash},{5,0,Slash},{4,0,Slash},{4,4,Backslash},{2,4,Slash},{2,2,Backslash},{9,2,Backslash}}},
  // Room 33 - Drawbridge
  {{2,0,0,1},{0,0,0,-1},16,{0,32,0,0,1,1},{{2,5,Slash},{8,5,Slash},{8,1,Backslash},{9,1,Slash},{9,3,Slash},{1,3,Slash},{1,1,Backslash},{3,1,Slash},{3,4,Slash},{4,4,Backslash},{4,0,Backslash},{6,0,Backslash},{6,4,Slash},{7,4,Backslash},{7,2,Slash},{0,2,Slash}}},
  // Room 34 - Crosswind
  {{6,0,0,1},{9,5,0,1},16,{514,32,0,0,0,1},{{6,5,Backslash},{2,5,Backslash},{2,1,Slash},{0,1,Backslash},{0,3,Backslash},{7,3,Backslash},{7,1,Backslash},{8,1,Slash},{8,4,Backslash},{4,4,Slash},{4,0,Slash},{3,0,Slash},{3,4,Backslash},{1,4,Slash},{1,2,Backslash},{9,2,Slash}}},
  // Room 35 - The Vault
  {{7,5,0,-1},{9,5,0,1},16,{513,512,0,0,16,2},{{7,0,Slash},{2,0,Slash},{2,4,Backslash},{0,4,Slash},{0,2,Slash},{8,2,Slash},{8,4,Backslash},{6,4,Slash},{6,1,Slash},{5,1,Backslash},{5,5,Backslash},{3,5,Backslash},{3,1,Slash},{1,1,Backslash},{1,3,Slash},{9,3,Slash}}},
  // Room 36 - Keyhole
  {{7,0,0,1},{9,0,0,-1},16,{259,1,1,512,0,513},{{7,3,Backslash},{1,3,Backslash},{1,4,Slash},{4,4,Backslash},{4,0,Backslash},{5,0,Backslash},{5,4,Slash},{8,4,Backslash},{8,2,Slash},{6,2,Backslash},{6,5,Backslash},{3,5,Backslash},{3,2,Slash},{2,2,Slash},{2,1,Backslash},{9,1,Backslash}}},
  // Room 37 - Portside
  {{2,5,0,-1},{0,0,0,-1},16,{706,0,0,512,512,778},{{2,1,Backslash},{8,1,Slash},{8,2,Backslash},{6,2,Backslash},{6,5,Backslash},{5,5,Backslash},{5,2,Slash},{1,2,Backslash},{1,3,Slash},{3,3,Backslash},{3,0,Backslash},{4,0,Backslash},{4,3,Slash},{7,3,Slash},{7,4,Backslash},{0,4,Slash}}},
  // Room 38 - Starboard
  {{7,5,0,-1},{9,0,0,-1},16,{267,1,1,0,0,321},{{7,1,Slash},{2,1,Backslash},{2,2,Slash},{3,2,Slash},{3,5,Slash},{4,5,Slash},{4,2,Backslash},{8,2,Slash},{8,3,Backslash},{6,3,Slash},{6,0,Slash},{5,0,Slash},{5,3,Backslash},{1,3,Backslash},{1,4,Slash},{9,4,Backslash}}},
  // Room 39 - The Narrows
  {{7,5,0,-1},{0,0,0,-1},16,{640,0,512,512,0,513},{{7,2,Slash},{1,2,Backslash},{1,4,Slash},{2,4,Backslash},{2,0,Backslash},{3,0,Backslash},{3,4,Slash},{8,4,Backslash},{8,1,Slash},{6,1,Backslash},{6,5,Backslash},{5,5,Backslash},{5,1,Slash},{4,1,Backslash},{4,3,Backslash},{0,3,Slash}}},
  // Room 40 - The Lockpick
  {{7,0,0,1},{9,5,0,1},16,{517,0,0,1,1,323},{{7,4,Backslash},{2,4,Slash},{2,3,Backslash},{5,3,Backslash},{5,0,Backslash},{6,0,Backslash},{6,3,Slash},{8,3,Backslash},{8,1,Slash},{4,1,Backslash},{4,5,Backslash},{3,5,Backslash},{3,1,Slash},{1,1,Backslash},{1,2,Slash},{9,2,Slash}}},
  // Room 41 - Round Trip
  {{2,5,0,-1},{0,5,0,1},16,{579,0,512,0,512,512},{{2,1,Backslash},{5,1,Slash},{5,5,Slash},{7,5,Slash},{7,1,Backslash},{8,1,Slash},{8,3,Backslash},{1,3,Backslash},{1,4,Slash},{3,4,Backslash},{3,0,Backslash},{4,0,Backslash},{4,4,Slash},{6,4,Backslash},{6,2,Slash},{0,2,Backslash}}},
  // Room 42 - The Bellows
  {{2,0,0,1},{0,5,0,1},16,{641,0,0,512,512,770},{{2,4,Slash},{3,4,Backslash},{3,0,Backslash},{5,0,Backslash},{5,4,Slash},{7,4,Backslash},{7,3,Slash},{1,3,Slash},{1,1,Backslash},{4,1,Slash},{4,5,Slash},{6,5,Slash},{6,1,Backslash},{8,1,Slash},{8,2,Backslash},{0,2,Backslash}}},
  // Room 43 - Scissor Lift
  {{7,5,0,-1},{9,0,0,-1},16,{259,1,0,0,1,515},{{7,1,Slash},{6,1,Backslash},{6,5,Backslash},{3,5,Backslash},{3,1,Slash},{2,1,Backslash},{2,4,Slash},{4,4,Backslash},{4,0,Backslash},{5,0,Backslash},{5,4,Slash},{8,4,Backslash},{8,3,Slash},{1,3,Slash},{1,2,Backslash},{9,2,Backslash}}},
  // Room 44 - Hairpin
  {{7,0,0,1},{9,0,0,-1},16,{1,0,1,1,512,773},{{7,4,Backslash},{4,4,Slash},{4,0,Slash},{3,0,Slash},{3,4,Backslash},{1,4,Slash},{1,1,Backslash},{5,1,Slash},{5,5,Slash},{6,5,Slash},{6,1,Backslash},{8,1,Slash},{8,3,Backslash},{2,3,Slash},{2,2,Backslash},{9,2,Backslash}}},
  // Room 45 - The Tangle
  {{2,5,0,-1},{0,5,0,1},16,{771,513,0,0,512,768},{{2,1,Backslash},{3,1,Slash},{3,5,Slash},{4,5,Slash},{4,1,Backslash},{7,1,Slash},{7,4,Backslash},{6,4,Slash},{6,0,Slash},{5,0,Slash},{5,4,Backslash},{1,4,Slash},{1,2,Backslash},{8,2,Slash},{8,3,Backslash},{0,3,Backslash}}},
  // Room 46 - Turnstile
  {{3,5,0,-1},{9,0,0,-1},16,{381,273,1,1,0,391},{{3,3,Backslash},{8,3,Backslash},{8,2,Slash},{5,2,Backslash},{5,5,Backslash},{4,5,Backslash},{4,2,Slash},{2,2,Slash},{2,1,Slash},{1,1,Backslash},{1,4,Slash},{6,4,Backslash},{6,1,Backslash},{7,1,Slash},{7,4,Slash},{9,4,Backslash}}},
  // Room 47 - Deep Dive
  {{6,0,0,1},{9,0,0,-1},16,{429,1,1,513,16,791},{{6,5,Slash},{7,5,Slash},{7,2,Slash},{2,2,Slash},{2,1,Slash},{1,1,Backslash},{1,4,Slash},{3,4,Backslash},{3,1,Backslash},{4,1,Slash},{4,3,Slash},{8,3,Slash},{8,4,Backslash},{5,4,Slash},{5,1,Backslash},{9,1,Backslash}}},
  // Room 48 - The Gauntlet
  {{4,0,0,1},{0,5,0,1},16,{773,1,512,512,514,730},{{4,4,Slash},{5,4,Backslash},{5,0,Backslash},{7,0,Backslash},{7,4,Slash},{8,4,Backslash},{8,1,Slash},{3,1,Backslash},{3,4,Backslash},{2,4,Slash},{2,1,Slash},{1,1,Backslash},{1,2,Slash},{6,2,Slash},{6,3,Backslash},{0,3,Backslash}}},
  // Room 49 - Last Holdout
  {{9,1,-1,0},{0,5,-1,0},16,{727,5,513,513,1,936},{{8,1,Backslash},{8,4,Backslash},{6,4,Slash},{6,1,Slash},{5,1,Backslash},{5,4,Backslash},{4,4,Slash},{4,1,Slash},{3,1,Backslash},{3,4,Slash},{2,4,Slash},{2,3,Backslash},{7,3,Backslash},{7,2,Slash},{1,2,Backslash},{1,5,Backslash}}},
  // Room 50 - Full Tilt
  {{0,2,1,0},{9,1,1,0},16,{939,0,512,1,769,855},{{8,2,Slash},{8,3,Backslash},{1,3,Slash},{1,1,Backslash},{2,1,Slash},{2,4,Slash},{3,4,Backslash},{3,1,Backslash},{4,1,Slash},{4,4,Slash},{5,4,Backslash},{5,1,Backslash},{6,1,Slash},{6,4,Slash},{7,4,Backslash},{7,1,Backslash}}},
};
constexpr uint8_t roomCount = sizeof(rooms) / sizeof(rooms[0]);
} // namespace pinshift
