#pragma once
#include "DoneScreen.h"
#include "MenuScreen.h"
#include "PlayerScreen.h"
#include "Prefs.h"
#include "Scene.h"
#include "SetupScreen.h"

// On-device visual check: skip the menu and cycle every scene and palette.
#ifndef DEMO_CYCLE
#define DEMO_CYCLE 0
#endif

// Owns the screens and routes input, ticks and drawing to the current one.
class App {
 public:
  void begin(uint32_t nowMs);
  void onTap(int16_t x, int16_t y, uint32_t nowMs);
  void onLongPress(int16_t x, int16_t y, uint32_t nowMs);
  void tick(uint32_t nowMs);
  bool wantsFrame() const { return current_->animating() || current_->dirty(); }
  void draw(gfx::Canvas& c, uint32_t nowMs) { current_->draw(c, nowMs); }
  void frameDrawn() { current_->clearDirty(); }

  // Navigation, called by screens.
  void showMenu();
  void showSetup(uint8_t exercise);
  void showPlayer();
  void showDone();

  const Palette& palette(uint8_t exercise) const {
    return scenes::at(exercise).palettes[prefs.theme[exercise]];
  }

  Prefs prefs;

 private:
  void go(Screen& s);
#if DEMO_CYCLE
  void demoStep();
  uint8_t demoIndex_ = 0;
  uint32_t demoStartMs_ = 0;
#endif
  MenuScreen menu_{*this};
  SetupScreen setup_{*this};
  PlayerScreen player_{*this};
  DoneScreen done_{*this};
  Screen* current_ = &menu_;
  uint32_t now_ = 0;  // latest time seen, used when a screen navigates
};
