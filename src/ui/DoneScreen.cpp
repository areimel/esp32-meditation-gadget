#include "DoneScreen.h"

#include <Draw.h>
#include <Theme.h>
#include <stdio.h>

#include "App.h"
#include "Scene.h"

namespace {
constexpr Rect AGAIN = {theme::PAD, 214, gfx::W - 2 * theme::PAD, theme::BUTTON_H};
constexpr Rect BACK = {theme::PAD, 266, gfx::W - 2 * theme::PAD, theme::BUTTON_H};
}  // namespace

void DoneScreen::onTap(int16_t x, int16_t y, uint32_t) {
  if (AGAIN.contains(x, y)) app_.showPlayer();
  else if (BACK.contains(x, y)) app_.showMenu();
}

void DoneScreen::draw(gfx::Canvas& c, uint32_t) {
  const uint8_t ex = app_.prefs.last;
  const Scene& s = scenes::at(ex);
  const Palette& p = app_.palette(ex);
  draw::background(c);
  c.fillCircle(gfx::W / 2, 72, 44, theme::PANEL);
  s.drawIcon(c, gfx::W / 2, 72, p);
  c.text(completed_ ? "Session complete" : "Session ended", gfx::W / 2, 128, gfx::Font::Title,
         theme::INK, gfx::Align::Center);
  // Under a minute reads in seconds, so a quick early end is not rounded up to "1 minute".
  const bool secs = elapsedMs_ < 60000u;
  const unsigned n = secs ? unsigned(elapsedMs_ / 1000u) : unsigned((elapsedMs_ + 30000u) / 60000u);
  char line[64];
  snprintf(line, sizeof line, "%u %s%s of %s", n, secs ? "second" : "minute", n == 1 ? "" : "s",
           s.exercise);
  c.text(line, gfx::W / 2, 172, gfx::Font::Small, theme::MUTED, gfx::Align::Center);
  draw::button(c, AGAIN, "Again", p.accent);
  draw::button(c, BACK, "Back to menu", theme::INK);
}
