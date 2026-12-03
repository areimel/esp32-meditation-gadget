#pragma once
#include <stdint.h>

#include "Options.h"

// The user's remembered choices. Edited freely in memory; save() persists them
// when a session starts, so taps in Setup cause no flash writes.
struct Prefs {
  static constexpr uint8_t EXERCISES = 5;
  static constexpr uint8_t THEMES = 3;

  uint8_t last = 0;   // last-played exercise, highlighted in the menu
  uint8_t len = 1;    // index into options::MINUTES
  uint8_t pace = 1;   // index into options::PACE_PCT
  uint8_t theme[EXERCISES] = {0, 0, 0, 0, 0};

  void load();
  void save() const;
};
