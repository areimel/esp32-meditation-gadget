#pragma once
#include <Breath.h>

#include "Scene.h"
#include "Screen.h"

class App;

// Runs one breathing session: scene full-screen plus a text overlay.
class PlayerScreen : public Screen {
 public:
  explicit PlayerScreen(App& app) : app_(app) {}
  void enter(uint32_t nowMs) override;
  void onTap(int16_t x, int16_t y, uint32_t nowMs) override;
  void onLongPress(int16_t x, int16_t y, uint32_t nowMs) override;
  void tick(uint32_t nowMs) override;
  void draw(gfx::Canvas& c, uint32_t nowMs) override;
  bool animating() const override { return !session_.paused() && !done_; }
  uint32_t elapsedMs() const { return elapsedMs_; }  // active time of the last session
  bool completed() const { return completed_; }       // false when ended early

 private:
  void drawOverlay(gfx::Canvas& c, const breath::BreathState& st, const Palette& p);
  void drawPause(gfx::Canvas& c, const Palette& p);
  App& app_;
  breath::Session session_;
  uint8_t ex_ = 0;
  uint32_t elapsedMs_ = 0;
  bool done_ = false;
  bool completed_ = false;
};
