#pragma once
#include "Canvas.h"

// Shared widgets for the shell screens. Every widget is drawn from a Rect so
// the same Rect is used for hit testing (see lib/input/src/Hit.h).
struct Rect {
  int16_t x, y, w, h;
  bool contains(int16_t px, int16_t py) const {
    return px >= x && px < x + w && py >= y && py < y + h;
  }
};

namespace draw {

// Screen background in theme::BG.
void background(gfx::Canvas& c);
// White rounded panel with a 1px theme::LINE border.
void panel(gfx::Canvas& c, const Rect& r);
// Filled pill button with centred label; filled with accent, label in white.
// When !enabled the button is drawn in theme::LINE with muted text.
void button(gfx::Canvas& c, const Rect& r, const char* label, gfx::Color accent, bool enabled = true);
// Segmented choice row: n equal segments inside r, labels[i], segment `selected`
// filled with accent. Returns nothing; use segmentAt() to hit test.
void segments(gfx::Canvas& c, const Rect& r, const char* const* labels, uint8_t n, uint8_t selected,
              gfx::Color accent);
// Index of the segment containing (x, y), or -1.
int8_t segmentAt(const Rect& r, uint8_t n, int16_t x, int16_t y);
// Row of n round swatches (one per colour), the selected one ringed in theme::INK.
void swatches(gfx::Canvas& c, const Rect& r, const gfx::Color* colors, uint8_t n, uint8_t selected);
// Thin horizontal progress bar, fraction 0..1.
void progress(gfx::Canvas& c, const Rect& r, float fraction, gfx::Color fg, gfx::Color bg);
// "<" back chevron sized to a 44x44 touch target at r.
void backChevron(gfx::Canvas& c, const Rect& r, gfx::Color color);
// Left-aligned muted caption above a control, e.g. "Length".
void caption(gfx::Canvas& c, int16_t x, int16_t y, const char* text);
// Formats ms as "m:ss" into buf (>= 6 chars).
void formatClock(uint32_t ms, char* buf);

}  // namespace draw
