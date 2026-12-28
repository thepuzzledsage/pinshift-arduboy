#include <Arduboy2.h>
#include "Game.h"
#include "Draw.h"
#include "Title.h"

Arduboy2Base arduboy;
pinshift::Game game;
uint32_t nextTick;
uint8_t thirds;
uint8_t titleOffset = 0;

void setup() {
  arduboy.begin();
  game.begin();
  nextTick = micros();
}

void loop() {
  // Three ticks total 50 ms. Keep an absolute deadline so integer millisecond
  // rounding and varying draw times cannot accumulate into a visible hitch.
  const uint32_t now = micros();
  const int32_t until = int32_t(nextTick - now);
  if (until > 0) {
    if (until > 1200) arduboy.idle();
    return;
  }
  if (until < -16667L) nextTick = now; // Don't replay a backlog after a stall.
  nextTick += 16667UL;
  if (++thirds == 3) { --nextTick; thirds = 0; }

  arduboy.pollButtons();

  // Return to the FX menu after three continuous seconds on both buttons.
  constexpr uint8_t menuKeys = UP_BUTTON | DOWN_BUTTON;
  static uint32_t menuStart;
  if ((arduboy.currentButtonState & menuKeys) == menuKeys) {
    if ((arduboy.previousButtonState & menuKeys) != menuKeys) menuStart = now;
    else if (now - menuStart >= 3000000UL) arduboy.exitToBootloader();
  }

  if (titleOffset < 128) {
    // Only the idle title accepts the secret chord. Wait for release
    // so lifting one thumb first cannot move the selection.
    static uint8_t held;
    constexpr uint8_t chord = LEFT_BUTTON | RIGHT_BUTTON;
    constexpr uint8_t open = 121; // 120 complete intervals at 60 Hz
    if (!titleOffset) {
      const uint8_t keys = arduboy.currentButtonState & chord;
      if (held < open) {
        held = keys == chord ? held + 1 : 0;
      } else if (held == open) {
        if (!keys) ++held;
      } else if (keys != chord) {
        const uint8_t last = pinshift::roomCount - 1;
        if (arduboy.justPressed(LEFT_BUTTON) || arduboy.justPressed(DOWN_BUTTON))
          game.index = game.index ? game.index - 1 : last;
        else if (arduboy.justPressed(RIGHT_BUTTON) || arduboy.justPressed(UP_BUTTON))
          game.index = game.index == last ? 0 : game.index + 1;
      }
    }
    // Latch the selection once, before the existing 16-frame swipe.
    if (titleOffset || arduboy.justPressed(A_BUTTON) || arduboy.justPressed(B_BUTTON)) {
      if (!titleOffset) {
        if (game.index) game.start(game.index);
        game.smileSeed = uint16_t(now);
        if (!arduboy.justPressed(A_BUTTON)) game.flipsLeft = pgm_read_byte(&pinshift::flipLimits[game.index]);
      }
      titleOffset += 8;
    }
    pinshift::drawTitle(game, arduboy.getBuffer(), titleOffset);
    if (held >= open && titleOffset < 128)
      pinshift::drawSelection(game.index, arduboy.getBuffer(), titleOffset);
    game.previous = arduboy.currentButtonState;
  } else {
    game.update(arduboy.currentButtonState);
    pinshift::draw(game, arduboy.getBuffer());
  }
  arduboy.display();
}
