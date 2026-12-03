#include "Scene.h"

// Tracer: a glowing dot traces a square, one side per phase; traced sides stay lit.
namespace {

constexpr float L = 45, R = 195, T = 50, B = 200;  // 150px square, centred (120,125)
constexpr float CX = 120, CY = 125;
// Corner order follows the pattern: up, across, down, back.
constexpr float CORNER[5][2] = {{L, B}, {L, T}, {R, T}, {R, B}, {L, B}};

constexpr Palette PALETTES[PALETTE_COUNT] = {
    {"Blueprint", gfx::hex(0x0B1F3A), gfx::hex(0x10294A), gfx::hex(0x9FEFFF), gfx::hex(0x35607F),
     gfx::hex(0x1B86AB), gfx::hex(0xE6F7FF)},
    {"Graphite", gfx::hex(0x222428), gfx::hex(0x2D2F35), gfx::hex(0xF4ECDC), gfx::hex(0x5E5F63),
     gfx::hex(0x8C6A34), gfx::hex(0xF5EFE4)},
    {"Mint", gfx::hex(0xE4F5ED), gfx::hex(0xD2ECE1), gfx::hex(0x0F6B66), gfx::hex(0x9DCBC0),
     gfx::hex(0x0F6B66), gfx::hex(0x0B3D3A)},
};

// Background colour at row y, so strokes blend over the gradient.
gfx::Color bgAt(const Palette& p, float y) {
  return gfx::mix(p.bg, p.bg2, uint8_t(y * 255.0f / gfx::H));
}

void side(gfx::Canvas& c, const Palette& p, float x0, float y0, float x1, float y1, float w,
          gfx::Color col) {
  float top = y0 < y1 ? y0 : y1;
  float len = y0 < y1 ? y1 - y0 : y0 - y1;
  if (!c.visible(int16_t(top - w - 2), int16_t(len + 2 * w + 4))) return;
  c.wideLine(x0, y0, x1, y1, w, col, bgAt(p, (y0 + y1) * 0.5f));
}

void draw(gfx::Canvas& c, const breath::BreathState& s, const Palette& p, uint32_t) {
  c.vGradient(0, 0, gfx::W, gfx::H, p.bg, p.bg2);

  // Faint inner square that breathes with lung fullness.
  float half = 10.0f + 55.0f * s.level;
  int16_t hs = int16_t(half);
  if (c.visible(int16_t(CY) - hs, 2 * hs)) {
    c.fillRoundRect(int16_t(CX) - hs, int16_t(CY) - hs, 2 * hs, 2 * hs, 6,
                    gfx::mix(bgAt(p, CY), p.primary, 16));
  }

  const gfx::Color dimCol = p.secondary;
  int cur = s.step < 4 ? s.step : 3;
  bool eased = s.phase == breath::Phase::In || s.phase == breath::Phase::Out;
  float t = s.progress < 0 ? 0 : (s.progress > 1 ? 1 : s.progress);
  if (eased) t = breath::easeInOut(t);

  // Corner crop marks sit outside the square.
  for (int i = 0; i < 4; i++) {
    float x = CORNER[i][0], y = CORNER[i][1];
    float sx = x < CX ? -1.0f : 1.0f, sy = y < CY ? -1.0f : 1.0f;
    side(c, p, x, y, x + sx * 10, y, 1.5f, p.secondary);
    side(c, p, x, y, x, y + sy * 10, 1.5f, p.secondary);
  }

  for (int i = 0; i < 4; i++) {
    float x0 = CORNER[i][0], y0 = CORNER[i][1], x1 = CORNER[i + 1][0], y1 = CORNER[i + 1][1];
    if (i < cur) {
      side(c, p, x0, y0, x1, y1, 3.0f, p.primary);
    } else {
      side(c, p, x0, y0, x1, y1, 2.0f, dimCol);
    }
  }

  float x0 = CORNER[cur][0], y0 = CORNER[cur][1];
  float dx = x0 + (CORNER[cur + 1][0] - x0) * t;
  float dy = y0 + (CORNER[cur + 1][1] - y0) * t;
  side(c, p, x0, y0, dx, dy, 3.0f, p.primary);

  // Soft glow: concentric circles mixed toward the bg, then the dot.
  if (c.visible(int16_t(dy) - 16, 32)) {
    gfx::Color bg = bgAt(p, dy);
    int16_t ix = int16_t(dx + 0.5f), iy = int16_t(dy + 0.5f);
    c.fillCircle(ix, iy, 15, gfx::mix(bg, p.primary, 28));
    c.fillCircle(ix, iy, 10, gfx::mix(bg, p.primary, 80));
    c.fillCircle(ix, iy, 6, gfx::mix(bg, p.primary, 170));
    c.fillCircle(ix, iy, 4, p.primary);
  }
}

void drawIcon(gfx::Canvas& c, int16_t cx, int16_t cy, const Palette& p) {
  c.drawRect(cx - 15, cy - 15, 30, 30, p.accent);
  c.drawRect(cx - 14, cy - 14, 28, 28, p.accent);
  c.fillCircle(cx + 15, cy - 15, 4, p.accent);
}

}  // namespace

extern const Scene TRACER;
constexpr breath::Pattern TRACER_PATTERN = {
    "4-4-4-4",
    4,
    {{breath::Phase::In, 40},
     {breath::Phase::HoldIn, 40},
     {breath::Phase::Out, 40},
     {breath::Phase::HoldOut, 40}}};
const Scene TRACER = {"Tracer", "Box breathing", &TRACER_PATTERN, PALETTES, draw, drawIcon};
