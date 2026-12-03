#include "SetupScreen.h"

#include <Draw.h>
#include <Theme.h>
#include <stdio.h>

#include "App.h"
#include "Options.h"
#include "Scene.h"

namespace {
constexpr Rect BACK = {4, 6, 44, 44};
constexpr Rect LENGTH = {theme::PAD, 96, gfx::W - 2 * theme::PAD, 36};
constexpr Rect PACE = {theme::PAD, 160, gfx::W - 2 * theme::PAD, 36};
constexpr Rect THEMES = {theme::PAD, 220, gfx::W - 2 * theme::PAD, 26};
constexpr Rect START = {theme::PAD, 268, gfx::W - 2 * theme::PAD, theme::BUTTON_H};
}  // namespace

void SetupScreen::onTap(int16_t x, int16_t y, uint32_t) {
  Prefs& pr = app_.prefs;
  int8_t i;
  if (BACK.contains(x, y)) {
    app_.showMenu();
  } else if ((i = draw::segmentAt(LENGTH, options::COUNT, x, y)) >= 0) {
    pr.len = uint8_t(i);
    markDirty();
  } else if ((i = draw::segmentAt(PACE, options::COUNT, x, y)) >= 0) {
    pr.pace = uint8_t(i);
    markDirty();
  } else if ((i = draw::segmentAt(THEMES, PALETTE_COUNT, x, y)) >= 0) {
    pr.theme[ex_] = uint8_t(i);
    markDirty();
  } else if (START.contains(x, y)) {
    pr.last = ex_;
    pr.save();
    app_.showPlayer();
  }
}

void SetupScreen::draw(gfx::Canvas& c, uint32_t) {
  const Scene& s = scenes::at(ex_);
  const Palette& p = app_.palette(ex_);
  draw::background(c);
  draw::backChevron(c, BACK, theme::INK);
  c.text(s.title, 48, 8, gfx::Font::Title, theme::INK);
  s.drawIcon(c, gfx::W - theme::PAD - 18, 28, p);
  char line[48];
  snprintf(line, sizeof line, "%s  %s", s.exercise, s.pattern->label);
  c.text(line, theme::PAD, 54, gfx::Font::Small, theme::MUTED);

  draw::caption(c, theme::PAD, 72, "Length (minutes)");
  draw::segments(c, LENGTH, options::LENGTH_LABELS, options::COUNT, app_.prefs.len, p.accent);
  draw::caption(c, theme::PAD, 136, "Pace");
  draw::segments(c, PACE, options::PACE_LABELS, options::COUNT, app_.prefs.pace, p.accent);
  draw::caption(c, theme::PAD, 196, "Theme");
  gfx::Color accents[PALETTE_COUNT];
  for (uint8_t i = 0; i < PALETTE_COUNT; i++) accents[i] = s.palettes[i].accent;
  draw::swatches(c, THEMES, accents, PALETTE_COUNT, app_.prefs.theme[ex_]);
  c.text(p.name, theme::PAD, 246, gfx::Font::Small, theme::MUTED);
  draw::button(c, START, "Start", p.accent);
}
