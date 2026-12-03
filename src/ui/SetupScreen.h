#pragma once
#include "Screen.h"

class App;

// Length, pace and theme for one exercise, then Start.
class SetupScreen : public Screen {
 public:
  explicit SetupScreen(App& app) : app_(app) {}
  void select(uint8_t exercise) { ex_ = exercise; }
  void onTap(int16_t x, int16_t y, uint32_t nowMs) override;
  void draw(gfx::Canvas& c, uint32_t nowMs) override;

 private:
  App& app_;
  uint8_t ex_ = 0;
};
