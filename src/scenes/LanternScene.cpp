// Lanterns: fourfold breath. One paper lantern per step; the current one
// swells with the breath and earlier ones keep a faint after-glow.
#include <math.h>

#include "Scene.h"

namespace {

using breath::Phase;

constexpr breath::Pattern PATTERN = {
    "4-4-4-4", 4,
    {{Phase::In, 40}, {Phase::HoldIn, 40}, {Phase::Out, 40}, {Phase::HoldOut, 40}}};

constexpr Palette PALETTES[PALETTE_COUNT] = {
    // name, bg, bg2, primary, secondary, accent, ink
    {"Amber", gfx::hex(0x1B1B3A), gfx::hex(0x3A2748), gfx::hex(0xF0A030), gfx::hex(0xFFD98A),
     gfx::hex(0xC26E08), gfx::hex(0xFFF3DC)},
    {"Jade", gfx::hex(0x07130F), gfx::hex(0x10302A), gfx::hex(0x2FBF8E), gfx::hex(0xA6F0D0),
     gfx::hex(0x0B8A66), gfx::hex(0xE6FFF5)},
    {"Paper", gfx::hex(0xEDE8E0), gfx::hex(0xD3CBBF), gfx::hex(0xE2531F), gfx::hex(0xF6A064),
     gfx::hex(0xC4401A), gfx::hex(0x2B2420)},
};

constexpr int16_t COUNT = 4;
constexpr int16_t STRING_Y = 40;
constexpr int16_t CAP_Y = 94;
constexpr int16_t BODY_CY = 132;  // body centre
constexpr int16_t BODY_RX = 22;
constexpr int16_t BODY_RY = 34;
constexpr int16_t HALO_CY = BODY_CY;
constexpr int16_t HALO_MIN = 26;
constexpr int16_t HALO_GAIN = 36;
constexpr uint8_t RINGS = 5;

int16_t lanternX(int i) { return int16_t(30 + 60 * i); }

// 0..1 glow for lantern i at the current step.
float glowFor(int i, const breath::BreathState& s, uint32_t nowMs) {
  if (i > s.step) return 0.06f;
  if (i < s.step) return s.phase == Phase::HoldOut ? 0.14f : 0.24f;
  switch (s.phase) {
    case Phase::In:
    case Phase::Out: return 0.10f + 0.90f * s.level;
    case Phase::HoldIn: {
      float t = float(nowMs) * 0.0021f + float(i);
      return 0.93f + 0.04f * sinf(t) + 0.025f * sinf(t * 2.3f);
    }
    default: return 0.10f;  // ember
  }
}

uint8_t u8(float v) { return uint8_t(v < 0 ? 0 : v > 1 ? 255 : v * 255.0f); }

void drawHalo(gfx::Canvas& c, int16_t x, float g, gfx::Color bgHere, gfx::Color glow) {
  int16_t maxR = HALO_MIN + int16_t(HALO_GAIN * g);
  if (!c.visible(HALO_CY - maxR, 2 * maxR)) return;
  for (uint8_t k = 0; k < RINGS; k++) {
    int16_t r = maxR - int16_t((maxR - 20) * k / RINGS);
    float a = g * 0.55f * float(k + 1) / RINGS;
    c.fillCircle(x, HALO_CY, r, gfx::mix(bgHere, glow, u8(a)));
  }
}

void drawBody(gfx::Canvas& c, int16_t x, int16_t cy, int16_t rx, int16_t ry, float g,
              const Palette& p, gfx::Color dark) {
  gfx::Color lit = gfx::mix(dark, p.primary, u8(g));
  c.fillEllipse(x, cy, rx, ry, lit);
  // Warm core, brighter as the lantern fills.
  c.fillEllipse(x, cy, rx * 2 / 3, ry * 2 / 3, gfx::mix(lit, p.secondary, u8(g * 0.8f)));
}

void drawLantern(gfx::Canvas& c, int16_t x, float g, const Palette& p, gfx::Color dark) {
  c.drawLine(x, STRING_Y, x, CAP_Y, dark);
  drawBody(c, x, BODY_CY, BODY_RX, BODY_RY, g, p, dark);
  // Paper ribs.
  gfx::Color rib = gfx::mix(gfx::mix(dark, p.primary, u8(g)), dark, 90);
  c.drawLine(x - BODY_RX / 2, BODY_CY - BODY_RY * 3 / 4, x - BODY_RX / 2, BODY_CY + BODY_RY * 3 / 4, rib);
  c.drawLine(x + BODY_RX / 2, BODY_CY - BODY_RY * 3 / 4, x + BODY_RX / 2, BODY_CY + BODY_RY * 3 / 4, rib);
  c.fillRoundRect(x - 12, CAP_Y, 24, 8, 3, dark);
  c.fillRoundRect(x - 12, BODY_CY + BODY_RY - 6, 24, 7, 3, dark);
  c.drawLine(x, BODY_CY + BODY_RY + 1, x, BODY_CY + BODY_RY + 16, dark);
  c.fillCircle(x, BODY_CY + BODY_RY + 18, 3, gfx::mix(dark, p.primary, u8(g * 0.6f)));
}

void draw(gfx::Canvas& c, const breath::BreathState& s, const Palette& p, uint32_t nowMs) {
  c.vGradient(0, 0, gfx::W, gfx::H, p.bg, p.bg2);
  if (!c.visible(STRING_Y - 2, 170)) return;

  gfx::Color bgHere = gfx::mix(p.bg, p.bg2, u8(float(HALO_CY) / gfx::H));
  gfx::Color dark = gfx::mix(bgHere, p.primary, 48);
  float g[COUNT];
  for (int i = 0; i < COUNT; i++) g[i] = glowFor(i, s, nowMs);

  c.fillRect(8, STRING_Y - 1, gfx::W - 16, 2, dark);
  for (int i = 0; i < COUNT; i++) drawHalo(c, lanternX(i), g[i], bgHere, p.primary);
  for (int i = 0; i < COUNT; i++)
    if (c.visible(CAP_Y - 2, 110)) drawLantern(c, lanternX(i), g[i], p, dark);
}

void drawIcon(gfx::Canvas& c, int16_t cx, int16_t cy, const Palette& p) {
  c.drawCircle(cx, cy, 16, gfx::mix(p.primary, gfx::hex(0xFFFFFF), 120));
  c.drawCircle(cx, cy, 17, gfx::mix(p.primary, gfx::hex(0xFFFFFF), 170));
  gfx::Color dark = gfx::mix(p.accent, gfx::hex(0x000000), 110);
  c.fillRoundRect(cx - 5, cy - 13, 10, 3, 1, dark);
  c.fillEllipse(cx, cy, 8, 10, p.primary);
  c.fillEllipse(cx, cy, 5, 7, p.secondary);
  c.fillRoundRect(cx - 5, cy + 8, 10, 3, 1, dark);
  c.drawLine(cx, cy + 11, cx, cy + 14, dark);
}

}  // namespace

extern const Scene LANTERNS = {"Lanterns", "Fourfold breath", &PATTERN, PALETTES, draw, drawIcon};
