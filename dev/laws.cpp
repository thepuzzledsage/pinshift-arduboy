// Standalone checks against the same contact solver the sketch includes.
#include <math.h>
#include <stdio.h>
#include "Physics.h"
using namespace pinshift;

#ifdef __AVR__
#define report(...) ((void)0)
#else
#define report printf
#endif
#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (0)

static int laws() {
  Physics hit;
  hit.velocity = 44; // incident speed of this test fixture only
  bool crossedBoth = false;
  for (int step = 0; step < 240; ++step) {
    hit.impact(Classic);
    if (!crossedBoth && hit.compression >= 1) {
      // Compare the two positions crossed on the inward stroke.
      Physics sample = hit;
      sample.compression = 0.5f;
      const float half = sample.springForce(Classic);
      sample.compression = 1;
      const float full = sample.springForce(Classic);
      CHECK(half == -600 && full == 2 * half);
      crossedBoth = true;
      report("PASS  Hooke   x=0.5 -> F=%g, x=1 -> F=%g (2x restoring force)\n", half, full);
    }
    if (!hit.compression) break;
    // Check kinetic energy plus stored spring and gas work during contact.
    const double x = hit.compression;
    CHECK(hit.volume() > 0);
    const double speed = hit.velocity;
    const double stored = 0.5 * Physics::stiffness(Classic) * x * x
        + Physics::C * (Physics::L * log(Physics::L / (Physics::L - x)) - x);
    const double energy = 0.5 * Physics::mass * speed * speed + stored;
    CHECK(fabs(energy - 0.5 * Physics::mass * 44 * 44) < 0.05);
  }
  CHECK(crossedBoth && hit.compression == 0 && fabsf(hit.velocity + 44) < 0.01f);
  report("PASS  Contact compressed, reversed and released at %.3f px/s out\n", -hit.velocity);

  Physics squash;
  const float v = squash.volume(), p = squash.pressure();
  CHECK(squash.gasForce() == 0);
  squash.compression = v / (2 * Physics::area);
  CHECK(squash.volume() == v / 2 && squash.pressure() == p * 2);
  CHECK(squash.pressure() * squash.volume() == p * v);
  CHECK(squash.gasForce() == -p * Physics::area);
  report("PASS  Boyle   V=%g -> P=%g, V=%g -> P=%g (2x pressure, PV=%g)\n",
              v, p, squash.volume(), squash.pressure(), p*v);
  const float spring = squash.springForce(Classic);
  squash.impact(Classic);
  CHECK(squash.velocity < spring * Physics::dt / Physics::mass);
  report("PASS  Net pressure adds outward acceleration to the spring\n");
  return 0;
}

#ifdef __AVR__
// The test HEX is separate from the game. Ardens can read this result in SRAM.
// Zero means running, -1 passed, a positive value identifies the failed line.
volatile int testResult;
int main() {
  const int error = laws();
  testResult = error ? error : -1;
  for (;;) {}
}
#else
int main() {
  const int error = laws();
  if (error) fprintf(stderr, "Failed at laws.cpp line %d\n", error);
  return error;
}
#endif
