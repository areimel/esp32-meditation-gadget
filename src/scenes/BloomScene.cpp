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

// One petal: a diamond of two triangles with a round tip. Base sits just off
// the centre; ang is in radians, 0 = right, -pi/2 = up (y grows downward).
void petal(gfx::Canvas& c, float ang, float len, float w, gfx::Color col) {
  const float dx = cosf(ang), dy = sinf(ang);
  const float r0 = 6.0f, tipR = w * 0.55f;
  const float bx = CX + dx * r0, by = CY + dy * r0;
  const float mx = CX + dx * len * 0.55f, my = CY + dy * len * 0.55f;
  const float tx = CX + dx * (len - tipR), ty = CY + dy * (len - tipR);
  const float px = -dy * w, py = dx * w;  // perpendicular
  c.fillTriangle(int16_t(bx), int16_t(by), int16_t(mx + px), int16_t(my + py), int16_t(tx),
                 int16_t(ty), col);
  c.fillTriangle(int16_t(bx), int16_t(by), int16_t(mx - px), int16_t(my - py), int16_t(tx),
                 int16_t(ty), col);
  c.fillTriangle(int16_t(mx + px), int16_t(my + py), int16_t(mx - px), int16_t(my - py),
                 int16_t(tx), int16_t(ty), col);
  c.fillCircle(int16_t(tx), int16_t(ty), int16_t(tipR + 0.5f), col);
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
  // Gentle sway instead of a full turn: continuous, so petals never jump, and
  // scaled by openness so the closed bud stays upright.
  const float rot = 6.0f * sinf(float(nowMs % 20000u) * (6.2831853f / 20000.0f)) * open;
  const float len = 40.0f + 38.0f * open;
  const float wid = len * (0.20f + 0.10f * open);

  for (int pass = 0; pass < 2; pass++) {  // back petals first, then front
    for (int i = pass; i < PETALS; i += 2) {
      float off = i * 45.0f;
      if (off > 180.0f) off -= 360.0f;
      const float ang = (-90.0f + off * open + rot) * DEG;
      if (pass == 0)
        petal(c, ang, len, wid, p.secondary);
      else
        petal(c, ang, len * 0.86f, wid * 0.9f, p.primary);
    }
  }
  c.fillCircle(CX, CY, 16, p.accent);
  c.fillCircle(CX, CY, 8, gfx::mix(p.accent, 0xFFFF, 150));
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
