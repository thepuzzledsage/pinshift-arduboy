#pragma once
#include <string.h>
#include "Game.h"

namespace pinshift {
// 3x5 glyphs. Each group of three bits is a row, starting at the top.
const uint16_t glyphs[] PROGMEM = {
  0b111101101101111, 0b010110010010111, 0b111001111100111, 0b111001111001111,
  0b101101111001001, 0b111100111001111, 0b111100111101111, 0b111001010010010,
  0b111101111101111, 0b111101111001111,
  0b010101111101101, 0b110101110101110, 0b111100100100111, 0b110101101101110,
  0b111100110100111, 0b111100110100100, 0b111100101101111, 0b101101111101101,
  0b111010010010111, 0b001001001101111, 0b101101110101101, 0b100100100100111,
  0b101111111101101, 0b101111111111101, 0b010101101101010, 0b111101111100100,
  0b010101101111011, 0b110101110101101, 0b111100111001111, 0b111010010010010,
  0b101101101101111, 0b101101101101010, 0b101101111111101, 0b101101010101101,
  0b101101010010010, 0b111001010100111
};

constexpr char roomNames[] PROGMEM =
  "FIRST FLIP\0"
  "OVER THE WALL\0"
  "UNDER AND OVER\0"
  "SWITCHBACK\0"
  "THE GALLERY\0"
  "THE WEAVE\0"
  "THE FOLD\0"
  "TWIN CROSSINGS\0"
  "SWITCHYARD\0"
  "THE KNOT\0"
  "THE HOOK\0"
  "THE OVERPASS\0"
  "DOUBLE BACK\0"
  "THE LOOM\0"
  "THE LABYRINTH\0"
  "THE NEEDLE\0"
  "THE SPINDLE\0"
  "HOURGLASS\0"
  "HIGH WIRE\0"
  "GRAND JUNCTION\0"
  "THE PLUNGE\0"
  "DOUBLE TAKE\0"
  "CROSS STITCH\0"
  "THE RHINO\0"
  "THE LATTICE\0"
  "THE CLIMB\0"
  "UNDERTOW\0"
  "THE VIADUCT\0"
  "FISHHOOK\0"
  "THE CROWN\0"
  "THE LONG WAY\0"
  "CLOSE SHAVE\0"
  "DRAWBRIDGE\0"
  "CROSSWIND\0"
  "THE VAULT\0"
  "KEYHOLE\0"
  "PORTSIDE\0"
  "STARBOARD\0"
  "THE NARROWS\0"
  "THE LOCKPICK\0"
  "ROUND TRIP\0"
  "THE BELLOWS\0"
  "SCISSOR LIFT\0"
  "HAIRPIN\0"
  "THE TANGLE\0"
  "TURNSTILE\0"
  "DEEP DIVE\0"
  "THE GAUNTLET\0"
  "LAST HOLDOUT\0"
  "FULL TILT";

// Count the separators and implicit final terminator at compile time.
constexpr unsigned countNames(unsigned first, unsigned last) {
  return last - first == 1 ? roomNames[first] == 0 :
      countNames(first, (first+last)/2) + countNames((first+last)/2, last);
}
static_assert(countNames(0, sizeof(roomNames)) == roomCount, "Each room needs a name");

struct Canvas {
  // The drawn divider is one pixel beyond the original frame. Keep the
  // grid, the right collision plane and the completion card in place.
  static constexpr int divider = Grid::width;
  uint8_t *pixels;
  void dot(int x, int y, bool white = true) {
    if (unsigned(x) >= 128 || unsigned(y) >= 64) return;
    uint8_t &b = pixels[x + 128 * (y >> 3)];
    const uint8_t bit = 1u << (y & 7);
    if (white) b |= bit;
    else b &= ~bit;
  }
  void fill(int x, int y, int w, int h, bool white = true) {
    if (w == 1 && h == 1) { dot(x, y, white); return; }
    int right = x + w, end = y + h;
    if (right > 128) right = 128;
    if (end > 64) end = 64;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= right || y >= end) return;
    const uint8_t width = right - x;
    const uint8_t last = (end - 1) >> 3;
    uint8_t mask = 0xffu << (y & 7);
    for (uint8_t page = y >> 3; page <= last; ++page) {
      if (page == last) mask &= 0xffu >> (7 - ((end - 1) & 7));
      uint8_t *p = pixels + page * 128 + x;
      if (white) for (uint8_t i = 0; i < width; ++i) p[i] |= mask;
      else       for (uint8_t i = 0; i < width; ++i) p[i] &= ~mask;
      mask = 0xff;
    }
  }
  void box(int x, int y, int w, int h, bool white = true) {
    fill(x, y, w, 1, white); fill(x, y + h - 1, w, 1, white);
    fill(x, y, 1, h, white); fill(x + w - 1, y, 1, h, white);
  }
  void letter(int x, int y, char c, uint8_t scale = 1, bool white = true) {
    if (c == ' ') return;
    uint8_t index = c <= '9' ? c - '0' : c - 'A' + 10;
    uint16_t bits = pgm_read_word(&glyphs[index]);
    for (int r = 0; r < 5; ++r) for (int col = 0; col < 3; ++col) {
      if (bits & 0x4000) fill(x + col * scale, y + r * scale, scale, scale, white);
      bits <<= 1;
    }
  }
  void text(int x, int y, const char *s, uint8_t scale = 1, bool white = true) {
    while (*s) { letter(x, y, *s++, scale, white); x += 4 * scale; }
  }
  void star(int x, int y, int radius) {
    fill(x - radius, y, 2 * radius + 1, 1);
    fill(x, y - radius, 1, 2 * radius + 1);
  }
  void trail(const Runner &r) {
    const uint8_t velocity = r.displayVelocity();
    const bool single = r.contact == Wall && r.rebound == Classic && velocity <= 128;
    const uint8_t shortest = single ? 8 : 4;
    for (uint8_t i = 8; i >= shortest; i -= 2) {
      if (r.count < i || (i == 6 && velocity < 120) ||
          (i == 4 && velocity < 176)) continue;
      const Point p = r.behind(i);
      dot(p.x, p.y);
    }
  }
  void runner(const Runner &r, bool blink, int rightEdge) {
    if (r.contact != Free || r.burst) blink = false;
    int x = r.x, y = r.y;
    int dx = r.dx, dy = r.dy;
    const bool wall = r.contact == Wall;
    const bool squeeze = wall && r.motion.compression >= 0.25f;
    const bool bank = r.contact == Mirror && r.age >= 1 && r.age <= 5;
    const uint8_t release = r.releaseAge();
    const uint8_t settle = release + r.stretch();
    const bool classic = wall && r.rebound == Classic;
    const bool unfolding = classic && (r.age == release || r.age == settle);
    const bool extended = (wall && !unfolding && r.age >= release && r.age < settle) ||
                          (r.contact == Free && r.burst >= 7);
    if (r.contact != Free && r.age == 0) { dx = r.inX; dy = r.inY; }
    if (squeeze) {
      x += r.inX; y += r.inY;
      blink = true;
      dx = dy = 0;
    }
    if (bank) {
      const int lean = (r.inX + r.dx) * (r.inY + r.dy);
      for (int row = -4; row <= 4; ++row) {
        int width = 7 - abs(row);
        int left = x - 3 + (row * lean > 0 ? abs(row) : 0);
        fill(left - 1, y + row, width + 2, 1, false);
        if (abs(row) < 4) fill(left, y + row, width, 1);
      }
      blink = true;
      dx = dy = 0;
    } else {
      const int bias = (squeeze ? -1 : (extended ? 1 : 0)) * (r.dx ? 1 : -1);
      int rx = 3 + bias, ry = 3 - bias;
      fill(x - rx - 1, y - ry, 2 * rx + 3, 2 * ry + 1, false);
      fill(x - rx, y - ry - 1, 2 * rx + 1, 2 * ry + 3, false);
      fill(x - rx, y - ry + 2, 2 * rx + 1, 2 * ry - 3);
      fill(x - rx + 1, y - ry + 1, 2 * rx - 1, 2 * ry - 1);
      fill(x - rx + 2, y - ry, 2 * rx - 3, 2 * ry + 1);
      if (classic && squeeze && r.motion.compression < 0.75f) {
        dot(x - 4 * r.dy, y - 4 * r.dx, false);
        dot(x + 4 * r.dy, y + 4 * r.dx, false);
        for (int i = -1; i <= 1; ++i)
          dot(x + 3 * r.dx + i * r.dy, y + 3 * r.dy + i * r.dx);
      } else if (unfolding) {
        dot(x - 4 * dx, y - 4 * dy);
        if (r.age == release) dx = dy = 0;
      } else if (classic && r.age == settle - 1) {
        for (int i = -1; i <= 1; i += 2) {
          dot(x + 3 * i * dy, y + 3 * i * dx);
          dot(x - dx + 3 * i * dy, y - dy + 3 * i * dx);
        }
      }
      if (r.leadOutline() && (r.contact == Free || (wall && r.age >= 10))) {
        const int8_t radius = extended ? 2 : 3;
        for (int side = -1; side <= 1; side += 2) {
          for (int band = 2; band <= radius; ++band) {
            const int cx = x + side * band * dy;
            const int cy = y + side * band * dx;
            const int edge = 4 - band;
            dot(cx - dx * edge, cy - dy * edge, false);
            dot(cx + dx * (edge + 1), cy + dy * (edge + 1));
          }
        }
      }
      if (wall && r.rebound == Spring && (r.age == 8 || r.age == 9)) {
        dot(x - 4 * dx, y - 4 * dy);
        dot(x + 4 * dx, y + 4 * dy);
      }
    }
    dot(x + dx - 1, y + dy, false); dot(x + dx + 1, y + dy, false);
    if (!blink) { dot(x + dx - 1, y + dy - 1, false); dot(x + dx + 1, y + dy - 1, false); }
    if (wall && r.age >= 1 && r.age <= 7) {
      int d = 5 + r.age / 2;
      int cx = r.hitX + r.inX * (3 - r.age / 3);
      int cy = r.hitY + r.inY * (3 - r.age / 3);
      for (int side = -1; side <= 1; side += 2) {
        int px = cx + side * d * r.inY, py = cy + side * d * r.inX;
        if (px < 2 || px > rightEdge || py < 2 || py > 61) continue;
        dot(px, py);
        if (r.age <= 3) dot(px - r.inX + side * r.inY, py - r.inY + side * r.inX);
      }
    }
  }
  void corners(int x, int y, int rx, int ry, int arm) {
    for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) {
      const int X = x + a * rx, Y = y + b * ry;
      fill(X - (a > 0 ? arm - 1 : 0), Y, arm, 1);
      fill(X, Y - (b > 0 ? arm - 1 : 0), 1, arm);
    }
  }
  // Solid monochrome internal wall block (9x9 outer frame with solid 5x5 core).
  void wallBlock(int col, int row) {
    // A 9-pixel wall spans exactly two display pages. Preserve pixels outside it.
    const uint8_t top = cell(row) - 4;
    uint8_t *p = pixels + (top >> 3) * 128 + cell(col) - 4;
    const uint8_t shift = top & 7;
    const uint16_t full = 0x1ffu << shift;
    const uint16_t rim = 0x101u << shift;
    const uint16_t core = 0x17du << shift;
    for (uint8_t i = 0; i < 9; ++i) {
      const uint16_t bits = (i == 0 || i == 8) ? full : (i == 1 || i == 7) ? rim : core;
      p[i] = (p[i] & uint8_t(~full)) | uint8_t(bits);
      p[i + 128] = (p[i + 128] & uint8_t(~(full >> 8))) | uint8_t(bits >> 8);
    }
  }
  // Stationary flip-in-place diagonal deflector (no rail track, no stop sockets).
  void deflector(const World &g, uint8_t index, bool hint, bool focus) {
    const Deflector &p = g.room.deflectors[index];
    const int x = cell(p.x), y = cell(p.y);
    const Runner &r = g.runner;
    const bool flex = r.contact == Mirror && r.age >= 1 && r.age <= 6 &&
                      x == r.hitX && y == r.hitY;
    const int sx = flex ? r.inX - r.dx : 0;
    const int sy = flex ? r.inY - r.dy : 0;
    fill(x - 4, y - 4, 9, 9, false);
    const int end = focus || hint ? 2 : 3;
    for (int d = -end; d <= end; ++d) {
      const int v = (p.tilt == Slash) ? -d : d;
      dot(x + d + sx, y + v + sy);
      if (v < end) dot(x + d + sx, y + v + 1 + sy);
      if (v > -end && !focus && !hint) dot(x + d + sx, y + v - 1 + sy);
    }
    if (hint && !focus) corners(x, y, 4, 4, 2);
  }
  // Outer-wall doorway helper: opens the 2-px frame and draws either the entry
  // arrow (pointing inward) or the exit opening (pulsing chevron/dot).
  void doorway(const Door &d, bool isExit, bool pulse) {
    if (!d.enabled()) return;
    const int right = divider, bottom = Grid::height - 1;
    const int cx = cell(d.col), cy = cell(d.row);
    // Determine which outer edge the door sits on.
    const bool leftEdge   = (d.col == 0 && (isExit ? d.dx < 0 : d.dx > 0));
    const bool rightEdge  = (d.col == Grid::cols - 1 && (isExit ? d.dx > 0 : d.dx < 0));
    const bool topEdge    = (d.row == 0 && (isExit ? d.dy < 0 : d.dy > 0));
    const bool bottomEdge = (d.row == Grid::rows - 1 && (isExit ? d.dy > 0 : d.dy < 0));
    if (leftEdge) {
      fill(0, cy - 3, 2, 7, false);
      if (isExit) {
        if (pulse) { dot(0, cy - 1); dot(0, cy + 1); dot(1, cy); }
        else { dot(0, cy); }
      } else {
        dot(0, cy - 2); dot(0, cy - 1); dot(0, cy); dot(0, cy + 1); dot(0, cy + 2);
        dot(1, cy - 1); dot(1, cy); dot(1, cy + 1);
      }
    } else if (rightEdge) {
      fill(right - 1, cy - 3, 2, 7, false);
      if (isExit) {
        if (pulse) { dot(right, cy - 1); dot(right, cy + 1); dot(right - 1, cy); }
        else { dot(right, cy); }
      } else {
        dot(right, cy - 2); dot(right, cy - 1); dot(right, cy); dot(right, cy + 1); dot(right, cy + 2);
        dot(right - 1, cy - 1); dot(right - 1, cy); dot(right - 1, cy + 1);
      }
    } else if (topEdge) {
      fill(cx - 3, 0, 7, 2, false);
      if (isExit) {
        if (pulse) { dot(cx - 1, 0); dot(cx + 1, 0); dot(cx, 1); }
        else { dot(cx, 0); }
      } else {
        fill(cx - 2, 0, 5, 1);
        fill(cx - 1, 1, 3, 1);
      }
    } else if (bottomEdge) {
      fill(cx - 3, bottom - 1, 7, 2, false);
      if (isExit) {
        if (pulse) { dot(cx - 1, bottom); dot(cx + 1, bottom); dot(cx, bottom - 1); }
        else { dot(cx, bottom); }
      } else {
        fill(cx - 2, bottom, 5, 1);
        fill(cx - 1, bottom - 1, 3, 1);
      }
    }
  }
  void bumper(const Bumper &bar) {
    const int x = bar.centre.x, y = bar.centre.y;
    if (bar.axis == Vertical) {
      fill(x - 1, y - 4, 3, 9); fill(x, y - 2, 1, 5, false);
    } else if (bar.axis == Across) {
      fill(x - 4, y - 1, 9, 3); fill(x - 2, y, 5, 1, false);
    }
  }
  void booster(const Booster &pad, const Runner &r, bool small, bool enabled) {
    if (pad.facing == NoPad) return;
    const int x = pad.x, y = pad.y, dx = pad.dx(), dy = pad.dy();
    const int d = abs(x - r.x) + abs(y - r.y);
    const int radius = small ? 2 : 3;
    if (d >= 5 && pad.flash <= 3) {
      for (int row = -radius; row <= radius; ++row) {
        for (int i = 0; i < 2; ++i) {
          const int tip = i * 2 * radius - 1 - abs(row);
          const int px = x + dx * tip - dy * row, py = y + dy * tip + dx * row;
          dot(px, py);
          if (pad.charges && enabled && d >= 10) dot(px - dx, py - dy);
        }
      }
    }
    if (pad.flash) {
      const int t = 14 - pad.flash;
      for (int side = -1; side <= 1; side += 2) {
        const int back = t * 2 / 3, spread = side * (3 + t / 5);
        const int px = x - back * dx - spread * dy, py = y - back * dy + spread * dx;
        dot(px, py);
        if (t < 7) dot(px - dx - side * dy, py - dy + side * dx);
      }
    }
  }
  void pieces(const World &w, bool hint, int8_t focus = -1) {
    const Room &level = w.room;
    for (int8_t row = 0; row < Grid::rows; ++row)
      for (int8_t col = 0; col < Grid::cols; ++col)
        if (level.isWall(col, row)) wallBlock(col, row);
    for (uint8_t i = 0; i < level.count; ++i) deflector(w, i, hint, focus == i);
  }
  void foreground(const World &w) {
    const Room &level = w.room;
    const Runner &r = w.runner;
    trail(r);
    runner(r, (w.frame % 194) < 6, level.width - 3);
  }
  void portrait(const Game &g) {
    const Runner &r = g.board.runner;
    int x = divider + 9 + ((r.x - Grid::wall) * 7 + 46) / 93;
    const int y = 30 + ((r.y - Grid::wall) * 4 + 26) / 53;
    const bool wall = r.contact == Wall;
    const bool squeeze = wall && r.motion.compression >= 0.25f;
    const bool bank = r.contact == Mirror && r.age >= 1 && r.age <= 5;
    const bool stretch = wall && r.released && r.age > r.released &&
                         r.age < r.released + r.stretch();
    const bool shut = squeeze || bank ||
        (r.contact == Free && !r.burst && g.board.frame % 194 < 6);
    const int bias = (stretch - squeeze) * (r.dx ? 1 : -1);
    // The widest pose needs 17 pixels. Preserve the full silhouette
    // and one dark column next to the divider at either extreme.
    if (bias > 0) {
      if (x < divider + 10) x = divider + 10;
      if (x > 119) x = 119;
    }
    // Half-widths of the portrait, centre row to rim.
    static const uint8_t span[3][9] PROGMEM = {
      {6,6,6,6,5,5,4,3,2}, {7,7,7,6,6,5,4,2,0}, {8,8,8,7,7,5,3,0,0}
    };
    for (int row = bias - 7; row <= 7 - bias; ++row) {
      int half = pgm_read_byte(&span[bias + 1][abs(row)]);
      int lean = 0;
      if (bank && abs(row) >= 3)
        lean = (row > 0 ? 1 : -1) * (r.inX + r.dx) * (r.inY + r.dy);
      int extra = lean && (abs(row)==3 || ((r.age==1 || r.age==5) && abs(row)==4));
      fill(x + lean - half - (extra && lean>0), y + row, half * 2 + 1 + extra, 1);
    }
    const bool incoming = r.contact != Free && !r.age;
    const int dx = shut ? 0 : (incoming ? r.inX : r.dx);
    const int dy = shut ? 0 : (incoming ? r.inY : r.dy);
    // Three frames opening and closing, with 9 or 24 fully open.
    const bool grin = g.yay > 3 && g.yay <= (g.mode == Cleared ? 27 : 12);
    const int space = bias < 0 ? 2 : 3;
    for (int side = -1; side <= 1; side += 2) {
      const int ex = x + dx + side * space, ey = y + dy - 2;
      if (shut) {
        dot(ex - 1, ey + 1, false); dot(ex, ey, false); dot(ex + 1, ey + 1, false);
      } else {
        dot(ex, ey - 2, false); dot(ex - side, ey - 2, false);
        if (!grin && side != dx && dy >= 0) dot(ex + side, ey - 2, false);
        dot(ex - 1, ey - 1, false); dot(ex + 1, ey - 1, false);
        fill(ex - 1, ey, 3, 1, false);
        dot(ex, ey + 1, false);
        if (!grin) dot(ex - side, ey + 1, false);
      }
    }
    const int mx = x + dx, my = y + dy + 3;
    for (int side = -1; side <= 1; side += 2) {
      fill(mx + side * 3, my - 2, 1, 2, false);
      dot(mx + side * 2, my, false);
    }
    fill(mx - 1, my + 1, 3, 1, false);
    if (g.yay) fill(mx - 1, my, 3, 1, false);
    if (grin) fill(mx - 2, my - 1, 5, 1, false);
  }
  void panel(const Game &g) {
    const int left = divider + 1, mid = left + Grid::panel / 2;
    fill(left + 2, 1, 20, 9);
    if (g.hard()) {
      // Deflector, multiplication sign and two digits in the existing label.
      for (int i = 0; i < 5; ++i) fill(left + 3 + i, 7 - i, 2, 1, false);
      for (int i = 0; i < 3; ++i) {
        dot(left + 10 + i, 4 + i, false);
        dot(left + 10 + i, 6 - i, false);
      }
      letter(left + 14, 3, '0' + g.flipsLeft / 10, 1, false);
      letter(left + 18, 3, '0' + g.flipsLeft % 10, 1, false);
    } else {
      text(mid - 8, 3, "ROOM", 1, false);
    }
    letter(mid - 7, 12, '0' + (g.index + 1) / 10, 2);
    letter(mid + 1, 12, '0' + (g.index + 1) % 10, 2);

    portrait(g);

    if (g.backHeld > Game::resetDelay) {
      text(left + 2, 44, "RESET");
      box(left + 2, 54, 19, 5);
      fill(left + 3, 55, (g.backHeld - Game::resetDelay) * 17 / Game::resetFill, 3);
      return;
    }
    const bool done = g.mode == Cleared;
    const char *a = done ? (g.index + 1 == roomCount ? "01" : "NEXT") : "FLIP";
    fill(left + 1, 44, 5, 7); letter(left + 2, 45, 'A', 1, false);
    text(left + 8, 45, a);
    fill(left + 1, 55, 5, 7); letter(left + 2, 56, 'B', 1, false);
    text(left + 8, 56, done ? "REDO" : "FIND");
  }
  void frame(const Room &room, const Cursor &c, bool pulse) {
    const int right = divider, bottom = Grid::height - 1;
    box(0, 0, divider + 1, Grid::height);
    for (int i = 0; i < Grid::cols; ++i) {
      fill(cell(i) - 1, 1, 3, 1); fill(cell(i) - 1, bottom - 1, 3, 1);
    }
    for (int i = 0; i < Grid::rows; ++i) {
      fill(1, cell(i) - 1, 1, 3); fill(right - 1, cell(i) - 1, 1, 3);
    }
    fill(c.x - 4, 1, 9, 1); fill(c.x - 4, bottom - 1, 9, 1);
    fill(1, c.y - 4, 1, 9); fill(right - 1, c.y - 4, 1, 9);
    // Punch open the outer-wall entrance and exit doorways on top of the frame.
    doorway(room.entry, false, pulse);
    doorway(room.exit, true, pulse);
  }
  void boardScreen(const Game &g) {
    const World &w = g.board;
    const Cursor &c = g.cursor;
    const int width = Grid::width, height = Grid::height;
    const int8_t focus = c.over(w.room);
    for (int x = Grid::frame + Grid::pitch; x < width - Grid::frame; x += Grid::pitch)
      for (int y = Grid::frame + Grid::pitch; y < height - Grid::frame; y += Grid::pitch)
        if (abs(x - c.x) > 6 || abs(y - c.y) > 6) dot(x, y);
    pieces(w, g.hint && (g.hint / 6) % 2, focus);
    const int beat = abs(int(w.frame % 36) - 18);
    const bool rim = c.x <= cell(0) || c.x >= cell(Grid::cols - 1) ||
                     c.y <= cell(0) || c.y >= cell(Grid::rows - 1);
    const int radius = focus >= 0 ? 4 + (!rim && beat >= 9) :
                       rim ? 3 + (beat >= 9) : 3 + (beat + 4) / 9;
    const int arm = 2 + (beat >= 9);
    corners(c.x, c.y, radius, radius, arm);
    foreground(w);
    frame(w.room, c, ((w.frame / 18) & 1) != 0);
    if (c.x >= cell(Grid::cols - 1)) fill(divider - 1, c.y - 4, 1, 9, false);
    if (c.y >= cell(Grid::rows - 1)) fill(c.x - 4, height - 2, 9, 1, false);
    doorway(w.room.entry, false, ((w.frame / 18) & 1) != 0);
    doorway(w.room.exit, true, ((w.frame / 18) & 1) != 0);
    panel(g);
    if (g.mode == Cleared) {
      const bool last = g.index + 1 == roomCount;
      fill(16, 14, 72, 36, false); box(17, 15, 70, 34);
      text(38, 17, "ROOM");
      letter(58, 17, '0' + (g.index + 1) / 10);
      letter(62, 17, '0' + (g.index + 1) % 10);
      const char *name = roomNames;
      for (uint8_t i=0; i<g.index; ++i) name += strlen_P(name) + 1;
      int x = Grid::width / 2 - 2 * int(strlen_P(name));
      for (char c; (c = pgm_read_byte(name++)); x += 4) letter(x, 23, c);
      text(last ? 25 : 33, 30, last ? "ALL SET" : "CLEAR", 2);
      text(last ? 36 : 40, 42, last ? "A ROOM 01" : "A NEXT");
      star(27, 44, 1); star(76, 44, 1);
    }
  }
};
// Approved 128x64 final screen. Each tag holds length minus one.
// Bit 7 selects a repeated byte instead of literal display bytes.
inline void drawVictory(uint8_t *buffer) {
  static const uint8_t art[] PROGMEM = {
    0x89, 0x00, 0x00, 0x20, 0x82, 0x00, 0x10, 0xf8, 0xf0, 0xe0, 0xc0, 0x80, 0xc0, 0xe0, 0xf0, 0xf8,
    0xf0, 0xe0, 0xc0, 0x80, 0xc0, 0xe0, 0xf0, 0xf8, 0x88, 0x00, 0x00, 0x80, 0x88, 0x00, 0x82, 0xe0,
    0x81, 0x60, 0x82, 0xe0, 0x00, 0x60, 0x82, 0xe0, 0x05, 0x60, 0xe0, 0xe0, 0x60, 0xe0, 0x60, 0x84,
    0xe0, 0x82, 0x60, 0x00, 0xe0, 0x82, 0x60, 0x84, 0xe0, 0x00, 0x60, 0x82, 0xe0, 0x82, 0x60, 0x05,
    0xe0, 0x60, 0xe0, 0x60, 0xe0, 0x60, 0x82, 0xe0, 0x00, 0x60, 0x86, 0xe0, 0x82, 0x60, 0x00, 0xe0,
    0x82, 0x60, 0x01, 0xe0, 0x60, 0x82, 0xe0, 0x81, 0x60, 0x87, 0x00, 0x81, 0x20, 0x00, 0xf8, 0x81,
    0x20, 0x85, 0x00, 0x83, 0x0b, 0x89, 0x8b, 0x82, 0x0b, 0x87, 0x00, 0x02, 0x01, 0x03, 0x01, 0x87,
    0x00, 0x82, 0x3f, 0x0e, 0x30, 0x3d, 0x32, 0x3f, 0x38, 0x37, 0x38, 0x3f, 0x38, 0x37, 0x38, 0x3f,
    0x30, 0x3c, 0x30, 0x84, 0x3f, 0x06, 0x34, 0x35, 0x31, 0x3f, 0x30, 0x37, 0x30, 0x84, 0x3f, 0x00,
    0x30, 0x82, 0x3f, 0x0c, 0x30, 0x3d, 0x3f, 0x3f, 0x30, 0x37, 0x30, 0x3f, 0x30, 0x37, 0x37, 0x3f,
    0x30, 0x81, 0x37, 0x85, 0x3f, 0x0c, 0x30, 0x3f, 0x3f, 0x37, 0x30, 0x37, 0x3f, 0x30, 0x37, 0x37,
    0x3f, 0x3f, 0x30, 0x8e, 0x00, 0x81, 0xe0, 0x81, 0xf8, 0x81, 0x7e, 0x81, 0x9e, 0x81, 0x1f, 0x85,
    0xff, 0x81, 0x1f, 0x81, 0x9e, 0x81, 0x7e, 0x81, 0xf8, 0x81, 0xe0, 0x96, 0x00, 0x81, 0x80, 0x81,
    0x60, 0x81, 0x80, 0x81, 0x00, 0x81, 0xe0, 0x85, 0x00, 0x81, 0xe0, 0x8d, 0x00, 0x81, 0xe0, 0x83,
    0x60, 0x81, 0x00, 0x81, 0xe0, 0x83, 0x60, 0x81, 0x00, 0x81, 0x60, 0x81, 0xe0, 0x81, 0x60, 0x91,
    0x00, 0x00, 0x01, 0x83, 0x00, 0x81, 0xfe, 0x83, 0xff, 0x81, 0xf8, 0x81, 0x61, 0x81, 0xf8, 0x85,
    0xff, 0x81, 0xf8, 0x81, 0x61, 0x81, 0xf8, 0x83, 0xff, 0x81, 0xfe, 0x8a, 0x00, 0x81, 0x04, 0x00,
    0x1f, 0x81, 0x04, 0x84, 0x00, 0x81, 0x7f, 0x81, 0x06, 0x81, 0x7f, 0x81, 0x00, 0x81, 0x7f, 0x83,
    0x60, 0x81, 0x00, 0x81, 0x7f, 0x83, 0x60, 0x89, 0x00, 0x81, 0x67, 0x81, 0x66, 0x81, 0x7e, 0x81,
    0x00, 0x81, 0x7f, 0x81, 0x66, 0x81, 0x60, 0x83, 0x00, 0x81, 0x7f, 0x87, 0x00, 0x81, 0x04, 0x00,
    0x1f, 0x81, 0x04, 0x8b, 0x00, 0x81, 0x07, 0x81, 0x7f, 0x83, 0xff, 0x81, 0xf8, 0x81, 0xe1, 0x85,
    0x81, 0x81, 0xe1, 0x81, 0xf8, 0x83, 0xff, 0x81, 0x7f, 0x81, 0x07, 0x82, 0x00, 0x81, 0x08, 0x00,
    0x3e, 0x81, 0x08, 0x8c, 0x00, 0x06, 0xe0, 0xa0, 0xa0, 0x00, 0xe0, 0x20, 0xe0, 0x84, 0x00, 0x10,
    0xe0, 0xa0, 0x40, 0x00, 0xc0, 0x20, 0xc0, 0x00, 0xc0, 0x20, 0xc0, 0x00, 0xe0, 0xc0, 0xe0, 0x00,
    0xe0, 0x81, 0xa0, 0x84, 0x00, 0x04, 0xe0, 0x20, 0x20, 0x00, 0xe0, 0x82, 0x00, 0x0a, 0xe0, 0xa0,
    0x20, 0x00, 0xc0, 0xa0, 0xc0, 0x00, 0xe0, 0xa0, 0x40, 0x91, 0x00, 0x02, 0x04, 0x0e, 0x04, 0x84,
    0x00, 0x81, 0x01, 0x83, 0x07, 0x89, 0x1f, 0x83, 0x07, 0x81, 0x01, 0x82, 0x00, 0x00, 0x40, 0x94,
    0x00, 0x81, 0x02, 0x04, 0x03, 0x00, 0x03, 0x02, 0x03, 0x84, 0x00, 0x12, 0x03, 0x00, 0x03, 0x00,
    0x01, 0x02, 0x01, 0x00, 0x01, 0x02, 0x01, 0x00, 0x03, 0x00, 0x03, 0x00, 0x02, 0x02, 0x03, 0x84,
    0x00, 0x12, 0x03, 0x02, 0x02, 0x00, 0x03, 0x02, 0x02, 0x00, 0x03, 0x02, 0x02, 0x00, 0x03, 0x00,
    0x03, 0x00, 0x03, 0x00, 0x03, 0x8f, 0x00, 0x81, 0x04, 0x81, 0x00, 0x81, 0x04, 0x81, 0x00, 0x81,
    0x04, 0x81, 0x00, 0x81, 0x04, 0x81, 0x80, 0x81, 0x84, 0x33, 0x80, 0x00, 0x04, 0x04, 0x00, 0x00,
    0x04, 0x04, 0x00, 0x00, 0x04, 0x04, 0x00, 0x00, 0x04, 0x04, 0x00, 0x00, 0x04, 0x04, 0x00, 0x00,
    0x04, 0x04, 0x00, 0x00, 0x04, 0x04, 0x00, 0x00, 0x04, 0x04, 0x00, 0x00, 0x04, 0x04, 0x00, 0x00,
    0x04, 0x04, 0x00, 0x00, 0x04, 0x04, 0x00, 0x00, 0x04, 0x04, 0x00, 0x00, 0x04, 0x84, 0x81, 0x80,
    0x81, 0x84, 0x81, 0x00, 0x81, 0x04, 0x81, 0x00, 0x81, 0x04, 0x81, 0x00, 0x81, 0x04, 0x81, 0x00,
    0x81, 0x04, 0x81, 0x00, 0x81, 0x04, 0x81, 0x00, 0x81, 0x04, 0x81, 0x00, 0x81, 0x04, 0x81, 0x00,
    0x81, 0x04, 0x81, 0x00, 0x81, 0x04, 0x81, 0x00, 0x81, 0x04, 0x81, 0x00, 0x81, 0x04, 0x81, 0x00,
    0x81, 0x04, 0x81, 0x00, 0x81, 0x04, 0x8f, 0x00, 0x04, 0x3f, 0x21, 0x3a, 0x21, 0x3f, 0x82, 0x00,
    0x0e, 0x1f, 0x05, 0x1a, 0x00, 0x0e, 0x11, 0x0e, 0x00, 0x0e, 0x11, 0x0e, 0x00, 0x1f, 0x06, 0x1f,
    0x84, 0x00, 0x06, 0x1f, 0x11, 0x1f, 0x00, 0x12, 0x1f, 0x10, 0x93, 0x00, 0x04, 0x3f, 0x20, 0x2a,
    0x35, 0x3f, 0x82, 0x00, 0x0e, 0x1f, 0x05, 0x1a, 0x00, 0x1f, 0x15, 0x11, 0x00, 0x1f, 0x11, 0x0e,
    0x00, 0x0e, 0x11, 0x0e, 0x84, 0x00, 0x06, 0x17, 0x15, 0x1d, 0x00, 0x1f, 0x11, 0x1f, 0x95, 0x00,
  };
  const uint8_t *src = art;
  while (src < art + sizeof(art)) {
    const uint8_t tag = pgm_read_byte(src++);
    uint8_t count = (tag & 127) + 1;
    if (tag & 128) {
      const uint8_t pixel = pgm_read_byte(src++);
      do { *buffer++ = pixel; } while (--count);
    } else {
      do { *buffer++ = pgm_read_byte(src++); } while (--count);
    }
  }
}
inline void draw(const Game &game, uint8_t *buffer) {
  if (game.mode == Cleared && game.index + 1 == roomCount) {
    drawVictory(buffer);
    return;
  }
  memset(buffer, 0, 1024);
  Canvas canvas = {buffer};
  canvas.boardScreen(game);
}
} // namespace pinshift
