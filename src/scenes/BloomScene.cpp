#include <math.h>

#include "Scene.h"

// Coherent breathing: a flower whose petals open on the inhale and fold into a
// bud on the exhale, turning very slowly.
namespace {

constexpr breath::Pattern PATTERN = {
    "5.5-5.5", 2, {{breath::Phase::In, 55}, {breath::Phase::Out, 55}}};

constexpr Palette PALETTES[PALETTE_COUNT] = {
    // Rose: blush petals on pale porcelain
    {"Rose", gfx::hex(0xFBEFEE), gfx::hex(0xFFFBFA), gfx::hex(0xE8798F),
     gfx::hex(0xF2B3C0), gfx::hex(0xC93E63), gfx::hex(0x5A2335)},
    // Lilac: lavender on deep plum
    {"Lilac", gfx::hex(0x2B1A3F), gfx::hex(0x4A2F66), gfx::hex(0xC9A6F2),
     gfx::hex(0x8B63BD), gfx::hex(0x7A4FC4), gfx::hex(0xF3EAFF)},
    // Citrus: lemon and lime on fresh white-green
    {"Citrus", gfx::hex(0xF1F8E4), gfx::hex(0xFCFFF2), gfx::hex(0xF4D03F),
     gfx::hex(0xA6D63C), gfx::hex(0x5E9E1E), gfx::hex(0x2F4A12)},
};

constexpr int16_t CX = 120, CY = 120;
constexpr float DEG = 0.017453293f;
constexpr int PETALS = 8;

// One petal: a pointed lens (half-width w * sin(pi t)) filled as a triangle
// fan from the base around the outline. ang in radians, -pi/2 = up (y down).
constexpr int SIDE = 4;  // outline samples per side, tip excluded

void petal(gfx::Canvas& c, float ang, float len, float w, gfx::Color col) {
  const float dx = cosf(ang), dy = sinf(ang);
  const float px = -dy, py = dx;  // perpendicular
  float ox[2 * SIDE + 2], oy[2 * SIDE + 2];
  int n = 0;
  for (int side = 0; side < 2; side++) {
    const float sgn = side ? -1.0f : 1.0f;
    for (int k = 1; k <= SIDE; k++) {
      const int kk = side ? SIDE + 1 - k : k;  // left side runs tip to base
      const float t = float(kk) / float(SIDE + 1);
      const float hw = sgn * w * sinf(3.1415927f * t);
      ox[n] = CX + dx * len * t + px * hw;
      oy[n] = CY + dy * len * t + py * hw;
      n++;
    }
    if (side == 0) {  // tip sits between the two sides
      ox[n] = CX + dx * len;
      oy[n] = CY + dy * len;
      n++;
    }
  }
  for (int i = 0; i + 1 < n; i++)
    c.fillTriangle(CX, CY, int16_t(ox[i] + 0.5f), int16_t(oy[i] + 0.5f),
                   int16_t(ox[i + 1] + 0.5f), int16_t(oy[i + 1] + 0.5f), col);
}

void draw(gfx::Canvas& c, const breath::BreathState& s, const Palette& p, uint32_t nowMs) {
  c.fill(p.bg);
  if (!c.visible(30, 190)) return;
  // Soft glow around the flower: bg2 toward the centre.
  c.fillCircle(CX, CY, 170, gfx::mix(p.bg, p.bg2, 70));
  c.fillCircle(CX, CY, 130, gfx::mix(p.bg, p.bg2, 140));
  c.fillCircle(CX, CY, 95, gfx::mix(p.bg, p.bg2, 210));
  c.fillCircle(CX, CY, 78, p.bg2);

  const float open = s.level;
  // Gentle sway: continuous, scaled by openness so the closed bud stays upright.
  const float rot = 5.0f * sinf(float(nowMs % 20000u) * (6.2831853f / 20000.0f)) * open;
  // Closed: petals overlap in a ~60 px bud. Open: 8 petals spaced 45 degrees.
  const float step = 5.0f + 40.0f * open;
  const float len = 60.0f + 25.0f * open;
  const float wid = 11.0f + 4.0f * open;

  for (int pass = 0; pass < 2; pass++) {  // back petals first, then front
    for (int i = 0; i < PETALS - pass; i++) {  // 7 front petals keep it symmetric
      const float k = float(i) - (pass ? 3.0f : 3.5f);
      const float ang = (-90.0f + k * step + rot) * DEG;
      if (pass == 0)
        petal(c, ang, len, wid, p.secondary);
      else
        petal(c, ang, len * 0.86f, wid * 0.9f, p.primary);
    }
  }
  // Centre appears as the flower opens; hidden behind the bud when closed.
  const int16_t r = int16_t(16.0f * open * open + 0.5f);
  if (r > 1) {
    c.fillCircle(CX, CY, r, p.accent);
    c.fillCircle(CX, CY, r / 2, gfx::mix(p.accent, 0xFFFF, 150));
  }
}

void drawIcon(gfx::Canvas& c, int16_t cx, int16_t cy, const Palette& p) {
  for (int i = 0; i < 5; i++) {
    const float ang = (-90.0f + i * 72.0f) * DEG;
    const float dx = cosf(ang), dy = sinf(ang);
    const int16_t x = int16_t(cx + dx * 10.0f), y = int16_t(cy + dy * 10.0f);
    c.fillCircle(x, y, 6, i % 2 ? p.primary : p.secondary);
  }
  c.fillCircle(cx, cy, 6, p.accent);
  c.fillCircle(cx, cy, 3, gfx::mix(p.accent, 0xFFFF, 150));
}

}  // namespace

extern const Scene BLOOM = {"Bloom", "Coherent breathing", &PATTERN, PALETTES, draw, drawIcon};
