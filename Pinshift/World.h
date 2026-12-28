#pragma once
#include "Rooms.h"

namespace pinshift {
// Unpack the active room once, then run the simulation on the original grid.
struct World {
  Room room = {};
  Runner runner;
  uint16_t frame = 0;
  Rebound feel = Classic;

  void load(const PackedRoom &source) {
    room.load(source);
    runner.reset(cell(room.entry.col), cell(room.entry.row), room.entry.dx, room.entry.dy);
    frame = 0;
  }

  void flip(uint8_t i) {
    if (i >= room.count) return;
    Deflector &p = room.deflectors[i];
    p.tilt = p.tilt == Slash ? Backslash : Slash;
  }

  bool isBlocked(int8_t col, int8_t row) const {
    return col < 0 || col >= Grid::cols || row < 0 || row >= Grid::rows ||
           room.isWall(col, row);
  }

  bool atExit(const Runner &r) const {
    if (!room.exit.enabled()) return false;
    if (r.dx != room.exit.dx || r.dy != room.exit.dy) return false;
    const int8_t cx = cell(room.exit.col), cy = cell(room.exit.row);
    if (r.dx < 0) return r.y == cy && r.x <= Grid::wall;
    if (r.dx > 0) return r.y == cy && r.x >= room.width - 1 - Grid::wall;
    if (r.dy < 0) return r.x == cx && r.y <= Grid::wall;
    return r.x == cx && r.y >= Grid::height - 1 - Grid::wall;
  }

  void internalWalls(Runner &r) {
    if (room.exit.enabled()) {
      const int8_t col = (r.x - Grid::origin + Grid::pitch / 2) / Grid::pitch;
      const int8_t row = (r.y - Grid::origin + Grid::pitch / 2) / Grid::pitch;
      if (col >= 0 && col < Grid::cols && row >= 0 && row < Grid::rows) {
        if (r.dx > 0 && room.isWall(col + 1, row) && r.x >= cell(col) + 2) {
          r.bounce(feel);
          return;
        }
        if (r.dx < 0 && room.isWall(col - 1, row) && r.x <= cell(col) - 2) {
          r.bounce(feel);
          return;
        }
        if (r.dy > 0 && room.isWall(col, row + 1) && r.y >= cell(row) + 2) {
          r.bounce(feel);
          return;
        }
        if (r.dy < 0 && room.isWall(col, row - 1) && r.y <= cell(row) - 2) {
          r.bounce(feel);
          return;
        }
      }
    }
  }

  bool deflect(int8_t reach) {
    Runner &r = runner;
    // Finish any committed turn. Clear the outer cell when leaving a wall.
    if (r.bending() || (r.contact == Wall && r.age < r.releaseAge() + 2)) return false;
    for (uint8_t i = 0; i < room.count; ++i) {
      const Deflector &p = room.deflectors[i];
      const int8_t x = cell(p.x), y = cell(p.y);
      if (r.dx ? r.y != y : r.x != x) continue;
      const int8_t distance = r.dx ? (x - r.x) * r.dx : (y - r.y) * r.dy;
      if (distance < 0 || distance > reach) continue;
      const int8_t vx = p.tilt == Slash ? -r.dy : r.dy;
      const int8_t vy = p.tilt == Slash ? -r.dx : r.dx;
      // If the cell immediately in the outgoing direction is a wall or outer
      // border, wait until centre so the Runner never clips into the block.
      if (distance && isBlocked(p.x + vx, p.y + vy)) continue;
      r.turn(vx, vy, distance);
      return true;
    }
    return false;
  }

  bool step() {
    ++frame;
    Runner &r = runner;
    // Catch a freshly flipped deflector directly under the centre before moving.
    if (deflect(0)) return false;
    uint8_t steps = r.step();
    do {
      if (steps) {
        r.move(r.dx, r.dy);
        --steps;
      }
      if (atExit(r)) return true;
      internalWalls(r);
      if (r.contact != Wall || r.age)
        r.walls(Grid::wall, room.width - 1 - Grid::wall, Grid::wall, Grid::height - 1 - Grid::wall, feel);
      deflect(5);
      if (r.contact != Free && !r.age) break;
    } while (steps);
    return false;
  }
};
} // namespace pinshift
