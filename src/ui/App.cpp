#include "App.h"

void App::go(Screen& s) {
  current_ = &s;
  s.enter(now_);
  s.markDirty();
}

void App::begin(uint32_t nowMs) {
  now_ = nowMs;
  prefs.load();
#if DEMO_CYCLE
  demoStep();
#else
  go(menu_);
#endif
}

void App::onTap(int16_t x, int16_t y, uint32_t nowMs) {
  now_ = nowMs;
#if !DEMO_CYCLE
  current_->onTap(x, y, nowMs);
#endif
}

void App::onLongPress(int16_t x, int16_t y, uint32_t nowMs) {
  now_ = nowMs;
#if !DEMO_CYCLE
  current_->onLongPress(x, y, nowMs);
#endif
}

void App::tick(uint32_t nowMs) {
  now_ = nowMs;
#if DEMO_CYCLE
  if (nowMs - demoStartMs_ >= 20000u) demoStep();
#endif
  current_->tick(nowMs);
}

void App::showMenu() { go(menu_); }

void App::showSetup(uint8_t exercise) {
  setup_.select(exercise);
  go(setup_);
}

void App::showPlayer() { go(player_); }

void App::showDone() {
  done_.setResult(player_.elapsedMs(), player_.completed());
  go(done_);
}

#if DEMO_CYCLE
// Palette is the outer loop so each scene shows up once per palette round.
void App::demoStep() {
  const uint8_t ex = demoIndex_ % scenes::COUNT;
  prefs.last = ex;
  prefs.theme[ex] = (demoIndex_ / scenes::COUNT) % PALETTE_COUNT;
  prefs.len = options::COUNT - 1;  // longest, so the session outlasts the 20 s slot
  demoIndex_ = (demoIndex_ + 1) % (scenes::COUNT * PALETTE_COUNT);
  demoStartMs_ = now_;
  showPlayer();
}
#endif
