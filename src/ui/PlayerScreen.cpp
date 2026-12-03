#include "PlayerScreen.h"

#include <stdio.h>

#include <Draw.h>
#include <Theme.h>

#include "App.h"
#include "Options.h"
#include "Scene.h"

namespace {
constexpr Rect PAUSE_PANEL = {24, 76, 192, 172};
constexpr Rect RESUME = {44, 128, 152, theme::BUTTON_H};
constexpr Rect END = {44, 182, 152, theme::BUTTON_H};
constexpr Rect BAR = {theme::PAD, 296, 168, 4};

const char* phaseWord(breath::Phase p) {
  switch (p) {
    case breath::Phase::In: return "Breathe in";
    case breath::Phase::Out: return "Breathe out";
    default: return "Hold";
  }
}
}  // namespace

void PlayerScreen::enter(uint32_t nowMs) {
  ex_ = app_.prefs.last;
  done_ = false;
  completed_ = false;
  elapsedMs_ = 0;
  session_.start(*scenes::at(ex_).pattern, options::lengthMs(app_.prefs.len),
                 options::pace(app_.prefs.pace), nowMs);
}

void PlayerScreen::tick(uint32_t nowMs) {
  if (done_) return;
  const breath::BreathState st = session_.state(nowMs);
  elapsedMs_ = st.elapsedMs;
  if (st.done) {
    done_ = true;
    completed_ = true;
    app_.showDone();
  }
}

void PlayerScreen::onTap(int16_t x, int16_t y, uint32_t nowMs) {
  if (!session_.paused()) {
    session_.pause(nowMs);
    markDirty();
  } else if (END.contains(x, y)) {
    app_.showMenu();
  } else {
    session_.resume(nowMs);
    markDirty();
  }
}

void PlayerScreen::onLongPress(int16_t, int16_t, uint32_t nowMs) {
  if (done_) return;
  elapsedMs_ = session_.state(nowMs).elapsedMs;
  done_ = true;
  app_.showDone();
}

void PlayerScreen::draw(gfx::Canvas& c, uint32_t nowMs) {
  const Palette& p = app_.palette(ex_);
  const breath::BreathState st = session_.state(nowMs);
  scenes::at(ex_).draw(c, st, p, nowMs);
  drawOverlay(c, st, p);
  if (session_.paused()) drawPause(c, p);
}

void PlayerScreen::drawOverlay(gfx::Canvas& c, const breath::BreathState& st, const Palette& p) {
  c.text(phaseWord(st.phase), gfx::W / 2, 222, gfx::Font::Body, p.ink, gfx::Align::Center);
  char buf[8];
  snprintf(buf, sizeof buf, "%u", st.stepSecsLeft);
  c.text(buf, gfx::W / 2, 246, gfx::Font::Count, p.ink, gfx::Align::Center);
  float frac = st.totalMs ? float(st.elapsedMs) / float(st.totalMs) : 0.0f;
  draw::progress(c, BAR, frac, p.ink, gfx::mix(p.bg, p.ink, 70));
  draw::formatClock(st.remainingMs + 999u, buf);  // round up: 3:00 at start, 0:01 at the end
  c.text(buf, gfx::W - theme::PAD, 284, gfx::Font::Small, p.ink, gfx::Align::Right);
}

void PlayerScreen::drawPause(gfx::Canvas& c, const Palette& p) {
  c.fillRoundRect(PAUSE_PANEL.x, PAUSE_PANEL.y, PAUSE_PANEL.w, PAUSE_PANEL.h, theme::RADIUS,
                  gfx::mix(p.bg, p.ink, 48));
  c.text("Paused", gfx::W / 2, PAUSE_PANEL.y + 12, gfx::Font::Body, p.ink, gfx::Align::Center);
  draw::button(c, RESUME, "Resume", p.accent);
  draw::button(c, END, "End", p.accent);
}
