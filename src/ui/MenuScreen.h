#pragma once
#include "Screen.h"

class App;

// Five exercise rows; the last-played one carries an accent bar.
class MenuScreen : public Screen {
 public:
  explicit MenuScreen(App& app) : app_(app) {}
  void onTap(int16_t x, int16_t y, uint32_t nowMs) override;
  void draw(gfx::Canvas& c, uint32_t nowMs) override;

 private:
  App& app_;
};
