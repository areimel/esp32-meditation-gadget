#include "MenuScreen.h"

#include <Draw.h>
#include <Theme.h>

#include "App.h"
#include "Scene.h"

namespace {
constexpr Rect PANEL = {theme::PAD, 52, gfx::W - 2 * theme::PAD, theme::ROW_H * scenes::COUNT};
constexpr int16_t ICON_SLOT = 36;
}  // namespace

void MenuScreen::onTap(int16_t x, int16_t y, uint32_t) {
  if (!PANEL.contains(x, y)) return;
  app_.showSetup(uint8_t((y - PANEL.y) / theme::ROW_H));
}

void MenuScreen::draw(gfx::Canvas& c, uint32_t) {
  draw::background(c);
  c.text("Breathe", theme::PAD, 8, gfx::Font::Title, theme::INK);
  draw::panel(c, PANEL);

  const int16_t nameH = c.fontHeight(gfx::Font::Serif);
  const int16_t subH = c.fontHeight(gfx::Font::Small);
  const int16_t textX = PANEL.x + 12 + ICON_SLOT + 10;
  for (uint8_t i = 0; i < scenes::COUNT; i++) {
    const int16_t ry = PANEL.y + i * theme::ROW_H;
    if (!c.visible(ry, theme::ROW_H)) continue;
    const Scene& s = scenes::at(i);
    const Palette& p = app_.palette(i);
    if (i > 0) c.fillRect(PANEL.x + 12, ry, PANEL.w - 24, 1, theme::LINE);
    if (i == app_.prefs.last) c.fillRect(PANEL.x + 1, ry + 6, 3, theme::ROW_H - 12, p.accent);
    s.drawIcon(c, PANEL.x + 12 + ICON_SLOT / 2, ry + theme::ROW_H / 2, p);
    const int16_t top = ry + (theme::ROW_H - (nameH + subH - 4)) / 2;
    c.text(s.exercise, textX, top, gfx::Font::Serif, theme::INK);
    c.text(s.pattern->label, textX, top + nameH - 4, gfx::Font::Small, theme::MUTED);
  }
}
