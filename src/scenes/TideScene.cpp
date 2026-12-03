#include <math.h>

#include "Scene.h"

// Tide: the sea fills the screen from the bottom for 4-7-8 breathing.
// The level rises on the inhale, stills on the hold and ebbs on the exhale.

namespace {

using breath::Phase;

constexpr breath::Pattern PATTERN = {
    "4-7-8", 3, {{Phase::In, 40}, {Phase::HoldIn, 70}, {Phase::Out, 80}, {}}};

// bg is the sky top, secondary the pale horizon, primary the water at the
// surface and bg2 the deep water. ink stays readable over water and horizon.
constexpr Palette PALETTES[PALETTE_COUNT] = {
    {"Lagoon", gfx::hex(0xBFE6EE), gfx::hex(0x5FB4C4), gfx::hex(0x7FD8E0),
     gfx::hex(0xEAF8F8), gfx::hex(0x0E8FA8), gfx::hex(0x08303C)},
    {"North Sea", gfx::hex(0xAEBBC6), gfx::hex(0x5E7588), gfx::hex(0x8DA3B5),
     gfx::hex(0xDCE3E9), gfx::hex(0x4A6A86), gfx::hex(0x0E1A24)},
    {"Dusk", gfx::hex(0x7C5BA6), gfx::hex(0x16525E), gfx::hex(0x2F8F95),
     gfx::hex(0xC27AA6), gfx::hex(0x7A4FA8), gfx::hex(0xFFFFFF)},
};

constexpr float LOW_Y = 250.0f;   // surface when empty
constexpr float HIGH_Y = 90.0f;   // surface when full
constexpr int16_t COL = 3;        // column width
constexpr int BANDS = 8;          // gradient bands below the surface
constexpr int16_t BAND_H = 20;
constexpr float CALM_AMP = 1.5f;
constexpr float MOVE_AMP = 6.0f;

float lerpf(float a, float b, float t) { return a + (b - a) * t; }

// Wave phase is integrated so pausing slows the drift instead of jumping it.
float advancePhase(const breath::BreathState& s, uint32_t nowMs) {
  static float phase = 0;
  static uint32_t last = 0;
  uint32_t dt = nowMs - last;
  last = nowMs;
  if (dt > 200) dt = 0;  // first frame or long gap
  bool moving = s.phase == Phase::In || s.phase == Phase::Out;
  float speed = s.paused ? 0.02f : (moving ? 1.0f : 0.35f);
  phase += dt * 0.0016f * speed;
  return phase;
}

float amplitude(const breath::BreathState& s) {
  if (s.phase != Phase::In && s.phase != Phase::Out) return CALM_AMP;
  // Peaks mid-phase, matching the speed of the eased level.
  return CALM_AMP + (MOVE_AMP - CALM_AMP) * sinf(3.14159265f * s.progress);
}

void draw(gfx::Canvas& c, const breath::BreathState& s, const Palette& p, uint32_t nowMs) {
  const float level = s.level < 0 ? 0 : (s.level > 1 ? 1 : s.level);
  const float base = lerpf(LOW_Y, HIGH_Y, level);
  const float amp = amplitude(s);
  const float ph = advancePhase(s, nowMs);

  // Sky down to a pale horizon.
  if (c.visible(0, 270)) c.vGradient(0, 0, gfx::W, 270, p.bg, p.secondary);

  gfx::Color band[BANDS];
  for (int k = 0; k < BANDS; ++k) band[k] = gfx::mix(p.primary, p.bg2, uint8_t(k * 255 / (BANDS - 1)));
  const gfx::Color crest = gfx::mix(p.primary, 0xFFFF, 150);

  const int16_t top = c.stripTop();
  const int16_t bottom = c.stripBottom();

  for (int16_t x = 0; x < gfx::W; x += COL) {
    float fx = x + COL * 0.5f;
    float wave = sinf(fx * 0.045f + ph) + 0.4f * sinf(fx * 0.11f - ph * 1.3f);
    int16_t sy = int16_t(base + amp * 0.75f * wave);
    for (int k = 0; k < BANDS; ++k) {
      int16_t y0 = sy + k * BAND_H;
      int16_t y1 = (k == BANDS - 1) ? gfx::H : int16_t(y0 + BAND_H);
      if (y0 < top) y0 = top;
      if (y1 > bottom) y1 = bottom;
      if (y1 <= y0) continue;
      c.fillRect(x, y0, COL, y1 - y0, band[k]);
    }
    if (c.visible(sy, 2)) {
      int16_t y0 = sy < top ? top : sy;
      int16_t y1 = sy + 2 > bottom ? bottom : sy + 2;
      if (y1 > y0) c.fillRect(x, y0, COL, y1 - y0, crest);
    }
  }
}

void drawIcon(gfx::Canvas& c, int16_t cx, int16_t cy, const Palette& p) {
  c.fillCircle(cx, cy, 17, p.accent);
  const gfx::Color light = gfx::mix(p.accent, 0xFFFF, 220);
  for (int row = -1; row <= 1; ++row) {
    float y0 = cy + row * 7.0f;
    float half = row == 0 ? 11.0f : 8.0f;  // shorter strokes stay inside the circle
    float px = cx - half, py = y0;
    for (int i = 1; i <= 8; ++i) {
      float x = cx - half + (2 * half) * i / 8.0f;
      float y = y0 + 2.2f * sinf(i * 0.785398f * 1.0f);
      c.wideLine(px, py, x, y, 2.0f, light, p.accent);
      px = x;
      py = y;
    }
  }
}

}  // namespace

extern const Scene TIDE;
const Scene TIDE = {"Tide", "Relaxing breath", &PATTERN, PALETTES, draw, drawIcon};
