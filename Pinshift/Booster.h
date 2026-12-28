#pragma once
#include "Motion.h"

namespace pinshift {
enum Facing : uint8_t { NoPad, East, West, North, South };

struct Booster {
  static constexpr uint8_t capacity = 4;
  static constexpr uint8_t reach = 7 * Grid::pitch;
  int8_t x, y;  // Centre in pixels
  Facing facing;
  uint8_t charges, flash;

  int8_t dx() const { return facing == East ? 1 : (facing == West ? -1 : 0); }
  int8_t dy() const { return facing == South ? 1 : (facing == North ? -1 : 0); }

  // Give the leading edge a short run-up, so a nearby bumper's launch
  // blends straight into the boost. Only the centre crossing costs a dot.
  bool approaching(const Runner &r) const {
    if (!charges || facing == NoPad || dx() != r.dx || dy() != r.dy) return false;
    if (r.dx ? y != r.y : x != r.x) return false;
    const int d = (x-r.x)*r.dx + (y-r.y)*r.dy;
    return d > 0 && d <= 4;
  }

  template<class LabRunner>
  void cross(LabRunner &r, Point from) {
    if (!charges || facing == NoPad || r.x != x || r.y != y) return;
    // A stationary frame, a sideways pass or a return trip costs nothing.
    if (x - from.x != dx() || y - from.y != dy()) return;
    --charges;
    flash = 14;
    r.boost(reach);
  }
};
} // namespace pinshift
