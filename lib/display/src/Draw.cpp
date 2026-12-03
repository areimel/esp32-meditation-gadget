#include "Draw.h"

#include <stdio.h>

#include "Theme.h"

namespace draw {

using gfx::Align;
using gfx::Font;

namespace {
// Top y that vertically centres one line of font f inside r.
int16_t centredTop(gfx::Canvas& c, const Rect& r, Font f) {
  return int16_t(r.y + (r.h - c.fontHeight(f)) / 2);
}
}  // namespace

void background(gfx::Canvas& c) { c.fill(theme::BG); }

void panel(gfx::Canvas& c, const Rect& r) {
  c.fillRoundRect(r.x, r.y, r.w, r.h, theme::RADIUS, theme::LINE);
  c.fillRoundRect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, theme::RADIUS - 1, theme::PANEL);
}

void button(gfx::Canvas& c, const Rect& r, const char* label, gfx::Color accent, bool enabled) {
  gfx::Color fill = enabled ? accent : theme::LINE;
  gfx::Color ink = enabled ? gfx::hex(0xFFFFFF) : theme::MUTED;
  c.fillRoundRect(r.x, r.y, r.w, r.h, r.h / 2, fill);
  c.text(label, r.x + r.w / 2, centredTop(c, r, Font::Bold), Font::Bold, ink, Align::Center);
}

int8_t segmentAt(const Rect& r, uint8_t n, int16_t x, int16_t y) {
  if (n == 0 || !r.contains(x, y)) return -1;
  int idx = (x - r.x) * n / r.w;
  return int8_t(idx < n ? idx : n - 1);
}

void segments(gfx::Canvas& c, const Rect& r, const char* const* labels, uint8_t n, uint8_t selected,
              gfx::Color accent) {
  if (n == 0) return;
  const int16_t rad = r.h / 2;
  c.fillRoundRect(r.x, r.y, r.w, r.h, rad, theme::LINE);
  c.fillRoundRect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, rad - 1, theme::PANEL);
  for (uint8_t i = 0; i < n; i++) {
    int16_t x0 = int16_t(r.x + r.w * i / n);
    int16_t x1 = int16_t(r.x + r.w * (i + 1) / n);
    bool sel = i == selected;
    if (sel) {
      // Inset so the accent pill sits inside the outline.
      c.fillRoundRect(x0 + 2, r.y + 2, x1 - x0 - 4, r.h - 4, rad - 2, accent);
    }
    Rect seg{x0, r.y, int16_t(x1 - x0), r.h};
    Font f = sel ? Font::Bold : Font::Body;
    c.text(labels[i], x0 + (x1 - x0) / 2, centredTop(c, seg, f), f,
           sel ? gfx::hex(0xFFFFFF) : theme::INK, Align::Center);
  }
}

void swatches(gfx::Canvas& c, const Rect& r, const gfx::Color* colors, uint8_t n, uint8_t selected) {
  constexpr int16_t RAD = 14;
  const int16_t cy = r.y + r.h / 2;
  for (uint8_t i = 0; i < n; i++) {
    int16_t cx = int16_t(r.x + r.w * (2 * i + 1) / (2 * n));
    c.fillCircle(cx, cy, RAD, colors[i]);
    if (i == selected) {
      // Two 1px rings give the 2px outline.
      c.drawCircle(cx, cy, RAD + 4, theme::INK);
      c.drawCircle(cx, cy, RAD + 3, theme::INK);
    }
  }
}

void progress(gfx::Canvas& c, const Rect& r, float fraction, gfx::Color fg, gfx::Color bg) {
  constexpr int16_t BAR = 4;
  if (fraction < 0) fraction = 0;
  if (fraction > 1) fraction = 1;
  const int16_t y = int16_t(r.y + (r.h - BAR) / 2);
  c.fillRoundRect(r.x, y, r.w, BAR, BAR / 2, bg);
  int16_t w = int16_t(r.w * fraction);
  if (w >= BAR) c.fillRoundRect(r.x, y, w, BAR, BAR / 2, fg);
  else if (w > 0) c.fillRect(r.x, y, w, BAR, fg);
}

void backChevron(gfx::Canvas& c, const Rect& r, gfx::Color color) {
  const float cx = r.x + r.w / 2.0f, cy = r.y + r.h / 2.0f;
  // Panel/background colour under the line is unknown here; theme::BG is the common case.
  c.wideLine(cx + 4, cy - 9, cx - 5, cy, 2.5f, color, theme::BG);
  c.wideLine(cx - 5, cy, cx + 4, cy + 9, 2.5f, color, theme::BG);
}

void caption(gfx::Canvas& c, int16_t x, int16_t y, const char* text) {
  c.text(text, x, y, Font::Small, theme::MUTED);
}

void formatClock(uint32_t ms, char* buf) {
  uint32_t s = ms / 1000;
  snprintf(buf, 6, "%lu:%02lu", (unsigned long)(s / 60 % 100), (unsigned long)(s % 60));
}

}  // namespace draw
