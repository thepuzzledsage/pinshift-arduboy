#pragma once
#include "Physics.h"

namespace pinshift {
struct Point { int8_t x, y; };
struct Grid {
  // The frame and readout are outside the 60 playable cells.
  static constexpr int8_t cols = 10, rows = 6, pitch = 10, frame = 2;
  static constexpr int8_t origin = frame + pitch/2;
  static constexpr int8_t width = cols*pitch + 2*frame, height = rows*pitch + 2*frame;
  static constexpr int8_t panel = 24;
  static constexpr int8_t wall = frame + 3;  // clearance for the round runner
};
static_assert(Grid::width + Grid::panel == 128 && Grid::height == 64, "Board must fit the OLED");

enum Contact : uint8_t { Free, Wall, Mirror };

// All movement runs at 60 Hz. Accumulate fractions along the path, never
// independently on X and Y, so the runner always exits on a grid centreline.
struct Runner {
  int8_t x = 64, y = 36, dx = 1, dy = 0;
  int8_t inX = 0, inY = 0, hitX = 0, hitY = 0;
  Contact contact = Free;
  Physics motion;
  float phase = 0; // unrounded distance remaining on the current path
  uint8_t age = 0, lead = 0, released = 0;
  uint8_t bendStep = 0;
  Rebound rebound = Classic;
  // No powered pads in the campaign. Keep the lab API out of runtime state.
  static constexpr uint8_t burst = 0;
  static constexpr uint8_t traceSize = 9;
  Point trace[traceSize] = {};
  uint8_t head = 0, count = 0;

  void reset(int8_t px, int8_t py, int8_t vx, int8_t vy) {
    x = px; y = py; dx = vx; dy = vy;
    contact = Free;
    motion = Physics{};
    motion.velocity = Physics::initialVelocity;
    phase = 0;
    age = lead = released = bendStep = count = head = 0;
    rebound = Classic;
  }

  // The original trail and meter measure 128 units per pixel per frame.
  // This readout never feeds back into the physics.
  uint8_t displayVelocity() const {
    if (contact == Wall && age && !released) return 0;
    return uint8_t(motion.velocity * (128.0f / 60) + 0.5f);
  }
  bool leadOutline() const { return phase > 0.25f; }

  // The original release pose starts on the first pixel away from the face.
  // The solver decides when contact ends, independently of pixel rounding.
  uint8_t releaseAge() const { return released ? released : age+1; }
  uint8_t stretch() const { return rebound == Soft ? 2 : (rebound == Spring ? 4 : 3); }

  // Sample in time, so the trail stretches at speed and closes up on coasting.
  void sample() {
    trace[head] = {x, y};
    if (++head == traceSize) head = 0;
    if (count < traceSize) ++count;
  }

  void move(int8_t sx, int8_t sy) {
    if (contact != Mirror) {
      if (lead) --lead;
    } else if (bending()) {
      // Follow the original deflector path. Its first point is one pixel
      // in. Subsequent points can advance both axes together.
      if (!bendStep) {
        sx = inX; sy = inY;
        --lead;
      } else if (lead) {
        sx += inX; sy += inY;
        --lead;
      }
      ++bendStep;
    }
    x += sx; y += sy;
  }

  Point behind(uint8_t distance) const {
    return trace[head >= distance ? head-distance : head+traceSize-distance];
  }

  void strike(Contact type, int8_t vx, int8_t vy) {
    inX = dx; inY = dy;
    hitX = x; hitY = y;
    dx = vx; dy = vy;
    contact = type;
    age = 0;
    if (type == Wall) count = 0;
  }

  void turn(int8_t vx, int8_t vy, uint8_t distance) {
    strike(Mirror, vx, vy);
    // Distance to the intersection may be shorter for a last-moment slide.
    lead = distance;
    bendStep = distance ? 0 : 1;
    hitX += inX * distance;
    hitY += inY * distance;
  }

  bool bending() const { return contact == Mirror ? bendStep < 5 : lead != 0; }

  uint8_t step() {
    sample();
    if (contact != Free) {
      if (contact != Mirror || !bending() || age < 5) ++age;
      if (age >= 14 && (contact != Wall || released)) contact = Free;
    }
    for (uint8_t i = 0; i < Physics::substeps; ++i) {
      if (contact == Wall && !released) {
        phase += motion.impact(rebound);
        if (motion.compression <= 0) {
          // The force has already reversed velocity. Express it along
          // the outgoing direction chosen by the original wall geometry.
          motion.velocity = -motion.velocity;
          released = age;
        }
      } else {
        phase += motion.travel(false);
      }
    }
    // Round once per frame. Exact half pixels stay on the near side.
    uint8_t steps = 0;
    // Round to the nearest point along the actual path. A diagonal
    // advances one pixel on each axis, so its length is sqrt(1^2 + 1^2).
    constexpr float diagonal = 1.41421356237f;
    while (phase > 0.5f) {
      const bool across = contact == Mirror && steps < lead &&
                          bendStep + steps > 0 && bendStep + steps < 5;
      const float distance = across ? diagonal : 1.0f;
      if (phase <= distance * 0.5f) break;
      phase -= distance;
      ++steps;
    }
    // If the outward fraction is still below a pixel, starting the pose
    // now would draw its trailing edge inside the bumper.
    if (contact == Wall && released == age && !steps) ++released;
    return steps;
  }

  void bounce(Rebound feel) {
    // An outward turn on a perimeter cell meets the wall before the
    // bend finishes. Carry its remaining path through that same crossing
    // on the way back, even when a slow rebound takes more than two ticks.
    lead = contact == Mirror && bending() ? (x-hitX)*dx + (y-hitY)*dy + 1 : 0;
    strike(Wall, -dx, -dy);
    phase = 0;
    released = 0;
    rebound = feel;
    motion.compression = 0;
  }

  void walls(int8_t left, int8_t right, int8_t top, int8_t bottom, Rebound feel) {
    if ((x <= left && dx < 0) || (x >= right && dx > 0) ||
        (y <= top && dy < 0) || (y >= bottom && dy > 0)) bounce(feel);
  }
};
} // namespace pinshift
