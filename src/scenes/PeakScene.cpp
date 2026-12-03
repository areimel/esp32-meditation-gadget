#include "Scene.h"
#include <math.h>

// Peak: a sun climbs the left slope, rests above the summit, then sets down the right slope.
namespace {

constexpr int16_t HORIZON = 215;
constexpr int16_t APEX_X = 120, APEX_Y = 60;
constexpr float SUN_R = 12.0f;
// Sun path: foot of the left slope, above the summit, foot of the right slope.
constexpr float P0[2] = {24, 160}, P1[2] = {120, 34}, P2[2] = {216, 160};

constexpr Palette PALETTES[PALETTE_COUNT] = {
    {"Dawn", gfx::hex(0xE9C9D2), gfx::hex(0xFFC27A), gfx::hex(0x5B3A5E), gfx::hex(0xC48FA6),
     gfx::hex(0xA8456A), gfx::hex(0xFFF1E0)},
    {"Alpine", gfx::hex(0xC8DCEC), gfx::hex(0x8EC5F0), gfx::hex(0x3F4F63), gfx::hex(0x8FA3B8),
     gfx::hex(0x2F6FA8), gfx::hex(0xFFFFFF)},
    {"Desert", gfx::hex(0xBFE6E2), gfx::hex(0xF3D9A4), gfx::hex(0x9C4A33), gfx::hex(0xD99A6C),
     gfx::hex(0xB0502F), gfx::hex(0xFFF1D6)},
};

// Sky colour at row y for the current warmth.
struct Sky {
  gfx::Color top, bottom;
  gfx::Color at(float y) const { return gfx::mix(top, bottom, uint8_t(y * 255.0f / HORIZON)); }
};

float lerp(float a, float b, float t) { return a + (b - a) * t; }

// Dotted trail along a -> b, stopping at fraction t of the way.
void trail(gfx::Canvas& c, const Sky& sky, gfx::Color col, const float* a, const float* b, float t) {
  float dx = b[0] - a[0], dy = b[1] - a[1];
  float len = sqrtf(dx * dx + dy * dy);
  int n = int(len * t / 13.0f);
  for (int i = 1; i <= n; i++) {
    float f = (i * 13.0f) / len;
    float x = a[0] + dx * f, y = a[1] + dy * f;
    if (!c.visible(int16_t(y) - 2, 4)) continue;
    c.fillCircle(int16_t(x + 0.5f), int16_t(y + 0.5f), 1, gfx::mix(sky.at(y), col, 150));
  }
}

void draw(gfx::Canvas& c, const breath::BreathState& s, const Palette& p, uint32_t nowMs) {
  using breath::Phase;
  float lvl = s.level < 0 ? 0 : (s.level > 1 ? 1 : s.level);
  uint8_t warm = uint8_t(lvl * 255.0f);
  Sky sky{gfx::mix(p.bg, p.bg2, uint8_t(warm / 2)),
          gfx::mix(p.bg, p.bg2, uint8_t(128 + warm / 2))};
  c.vGradient(0, 0, gfx::W, HORIZON, sky.top, sky.bottom);

  // Sun position by phase (not level: Out runs 1 -> 0 but the sun travels right).
  float t = s.progress < 0 ? 0 : (s.progress > 1 ? 1 : s.progress);
  float e = breath::easeInOut(t);
  float sx = P1[0], sy = P1[1];
  float halo = 0;
  if (s.phase == Phase::In) {
    sx = lerp(P0[0], P1[0], e); sy = lerp(P0[1], P1[1], e);
  } else if (s.phase == Phase::Out) {
    sx = lerp(P1[0], P2[0], e); sy = lerp(P1[1], P2[1], e);
  } else if (s.phase == Phase::HoldIn) {
    halo = 2.5f * (0.5f + 0.5f * sinf(nowMs * 0.0025f));  // slow pulse, near-still
  } else {
    sx = P0[0]; sy = P0[1];  // HoldOut (unused by this pattern): rest at the foot
  }

  // Trail of the path already travelled this cycle.
  if (s.phase != Phase::HoldOut) {
    float full = s.phase == Phase::In ? e : 1.0f;
    trail(c, sky, p.ink, P0, P1, full);
    if (s.phase == Phase::Out) trail(c, sky, p.ink, P1, P2, e);
  }

  // Sun with soft halo, brighter as the lungs fill.
  if (c.visible(int16_t(sy - 30), 60)) {
    gfx::Color bg = sky.at(sy);
    gfx::Color core = gfx::mix(p.secondary, p.ink, uint8_t(120 + 135 * lvl));
    int16_t ix = int16_t(sx + 0.5f), iy = int16_t(sy + 0.5f);
    c.fillCircle(ix, iy, int16_t(SUN_R + 14 + halo), gfx::mix(bg, p.ink, uint8_t(18 + 18 * lvl)));
    c.fillCircle(ix, iy, int16_t(SUN_R + 7 + halo), gfx::mix(bg, p.ink, uint8_t(45 + 40 * lvl)));
    c.fillCircle(ix, iy, int16_t(SUN_R), core);
  }

  // Back range, then the main mountain with a lit tip.
  if (c.visible(105, HORIZON - 105)) {
    c.fillTriangle(-50, HORIZON, 40, 128, 130, HORIZON, p.secondary);
    c.fillTriangle(100, HORIZON, 195, 108, 290, HORIZON, p.secondary);
  }
  c.fillTriangle(-20, HORIZON, 260, HORIZON, APEX_X, APEX_Y, p.primary);
  if (c.visible(APEX_Y, 30)) {
    // Slopes are 140 wide per 155 tall: at 28 below the apex each side is 25 out.
    c.fillTriangle(APEX_X, APEX_Y, APEX_X - 25, APEX_Y + 28, APEX_X + 25, APEX_Y + 28,
                   gfx::mix(p.primary, p.ink, 215));
  }

  // Flat ground band, darkened so the overlay text keeps its contrast.
  c.fillRect(0, HORIZON, gfx::W, gfx::H - HORIZON, gfx::dim(p.primary, 170));
}

void drawIcon(gfx::Canvas& c, int16_t cx, int16_t cy, const Palette& p) {
  c.fillTriangle(cx - 16, cy + 13, cx + 16, cy + 13, cx, cy - 9, p.accent);
  c.fillCircle(cx, cy - 14, 3, p.accent);
}

}  // namespace

extern const Scene PEAK;
constexpr breath::Pattern PEAK_PATTERN = {
    "4-4-4",
    3,
    {{breath::Phase::In, 40}, {breath::Phase::HoldIn, 40}, {breath::Phase::Out, 40}}};
const Scene PEAK = {"Peak", "Triangle breathing", &PEAK_PATTERN, PALETTES, draw, drawIcon};
