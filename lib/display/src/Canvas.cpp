#if FEATURE_DISPLAY
#include "Canvas.h"

#include <TFT_eSPI.h>

namespace gfx {

// RGB565 blend using the 5-bit spread trick: green is moved next to red/blue
// so all three channels blend in one multiply.
Color mix(Color a, Color b, uint8_t t) {
  constexpr uint32_t MASK = 0x07E0F81F;
  uint32_t ca = (a | (uint32_t(a) << 16)) & MASK;
  uint32_t cb = (b | (uint32_t(b) << 16)) & MASK;
  uint32_t alpha = (uint32_t(t) + 4) >> 3;  // 0..32
  uint32_t r = (ca + (((cb - ca) * alpha) >> 5)) & MASK;
  return Color(r | (r >> 16));
}

Color dim(Color c, uint8_t level) { return mix(0, c, level); }

namespace {

const GFXfont* fontFor(Font f) {
  switch (f) {
    case Font::Small: return &FreeSans9pt7b;
    case Font::Body: return &FreeSans12pt7b;
    case Font::Bold: return &FreeSansBold12pt7b;
    case Font::Title: return &FreeSerifItalic18pt7b;
    case Font::Serif: return &FreeSerifItalic12pt7b;
    case Font::Count: return &FreeSansBold24pt7b;
    default: return &FreeSans12pt7b;
  }
}

uint8_t datumFor(Align a) {
  switch (a) {
    case Align::Center: return TC_DATUM;
    case Align::Right: return TR_DATUM;
    default: return TL_DATUM;
  }
}

}  // namespace

#define SPR (static_cast<TFT_eSprite*>(spr_))
#define GUARD \
  if (!spr_) return

void Canvas::fill(Color c) { GUARD; SPR->fillSprite(c); }

void Canvas::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, Color c) {
  GUARD;
  SPR->fillRect(x, y - top_, w, h, c);
}
void Canvas::drawRect(int16_t x, int16_t y, int16_t w, int16_t h, Color c) {
  GUARD;
  SPR->drawRect(x, y - top_, w, h, c);
}
void Canvas::fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, Color c) {
  GUARD;
  SPR->fillRoundRect(x, y - top_, w, h, r, c);
}
void Canvas::drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, Color c) {
  GUARD;
  SPR->drawRoundRect(x, y - top_, w, h, r, c);
}
void Canvas::fillCircle(int16_t x, int16_t y, int16_t r, Color c) {
  GUARD;
  // Default bg (0x00FFFFFF) makes TFT_eSPI blend the edge over the existing pixels.
  SPR->fillSmoothCircle(x, y - top_, r, c);
}
void Canvas::drawCircle(int16_t x, int16_t y, int16_t r, Color c) {
  GUARD;
  SPR->drawCircle(x, y - top_, r, c);
}
void Canvas::fillEllipse(int16_t x, int16_t y, int16_t rx, int16_t ry, Color c) {
  GUARD;
  SPR->fillEllipse(x, y - top_, rx, ry, c);
}
void Canvas::fillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2,
                          Color c) {
  GUARD;
  SPR->fillTriangle(x0, y0 - top_, x1, y1 - top_, x2, y2 - top_, c);
}
void Canvas::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, Color c) {
  GUARD;
  SPR->drawLine(x0, y0 - top_, x1, y1 - top_, c);
}
void Canvas::wideLine(float x0, float y0, float x1, float y1, float w, Color c, Color bg) {
  GUARD;
  SPR->drawWideLine(x0, y0 - top_, x1, y1 - top_, w, c, bg);
}
void Canvas::arc(int16_t cx, int16_t cy, int16_t r, int16_t ir, uint16_t startDeg, uint16_t endDeg,
                 Color c, Color bg) {
  GUARD;
  SPR->drawSmoothArc(cx, cy - top_, r, ir, startDeg, endDeg, c, bg, true);
}

// Own row loop: fillRectVGradient would compute colours from the clipped
// rect, so a gradient spanning both strips would restart at the seam.
void Canvas::vGradient(int16_t x, int16_t y, int16_t w, int16_t h, Color topC, Color bottomC) {
  GUARD;
  if (h <= 0 || !visible(y, h)) return;
  int16_t y0 = y < top_ ? top_ : y;
  int16_t y1 = (y + h > top_ + h_) ? int16_t(top_ + h_) : int16_t(y + h);
  const int32_t span = h > 1 ? h - 1 : 1;
  for (int16_t row = y0; row < y1; row++) {
    uint8_t t = uint8_t((int32_t(row - y) * 255) / span);
    SPR->drawFastHLine(x, row - top_, w, mix(topC, bottomC, t));
  }
}
void Canvas::pixel(int16_t x, int16_t y, Color c) {
  GUARD;
  SPR->drawPixel(x, y - top_, c);
}

void Canvas::text(const char* s, int16_t x, int16_t y, Font f, Color c, Align a) {
  GUARD;
  const GFXfont* g = fontFor(f);
  SPR->setFreeFont(g);
  if (!visible(y, SPR->fontHeight())) return;
  SPR->setTextDatum(datumFor(a));
  SPR->setTextColor(c);  // no bg: transparent
  SPR->drawString(s, x, y - top_);
}

int16_t Canvas::textWidth(const char* s, Font f) {
  GUARD 0;
  SPR->setFreeFont(fontFor(f));
  return SPR->textWidth(s);
}

int16_t Canvas::fontHeight(Font f) {
  GUARD 0;
  SPR->setFreeFont(fontFor(f));
  return SPR->fontHeight();
}

}  // namespace gfx
#endif  // FEATURE_DISPLAY
