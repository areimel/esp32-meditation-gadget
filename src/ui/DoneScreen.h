#pragma once
#include "Screen.h"

class App;

// Session summary with Again and Back to menu.
class DoneScreen : public Screen {
 public:
  explicit DoneScreen(App& app) : app_(app) {}
  void setElapsed(uint32_t ms) { elapsedMs_ = ms; }
  void onTap(int16_t x, int16_t y, uint32_t nowMs) override;
  void draw(gfx::Canvas& c, uint32_t nowMs) override;

 private:
  App& app_;
  uint32_t elapsedMs_ = 0;
};
