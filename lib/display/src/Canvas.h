#pragma once
#include <stdint.h>

// Strip-rendering canvas. The whole frame is drawn in absolute 240x320 screen
// coordinates; Frame renders it twice into one 240x160 sprite (top strip, then
// bottom strip) and Canvas subtracts the strip offset. No TFT_eSPI types leak
// out of this header, so scenes and screens compile on the host for syntax checks.
namespace gfx {

constexpr int16_t W = 240;
constexpr int16_t H = 320;

using Color = uint16_t;  // RGB565

constexpr Color rgb(uint8_t r, uint8_t g, uint8_t b) {
  return Color(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
// Hex literal 0xRRGGBB to RGB565.
constexpr Color hex(uint32_t v) { return rgb((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF); }
// Blend a toward b by t (0 = a, 255 = b).
Color mix(Color a, Color b, uint8_t t);
// Scale brightness, 255 = unchanged, 0 = black.
Color dim(Color c, uint8_t level);
// Blend toward white by t (0 = unchanged, 255 = white).
inline Color lighten(Color c, uint8_t t) { return mix(c, 0xFFFF, t); }

// Small float helpers shared by the scenes.
constexpr float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
constexpr float lerp(float a, float b, float t) { return a + (b - a) * t; }

enum class Font : uint8_t {
  Small,   // FreeSans9pt
  Body,    // FreeSans12pt
  Bold,    // FreeSansBold12pt
  Title,   // FreeSerifItalic18pt, exercise names
  Serif,   // FreeSerifItalic12pt
  Count,   // FreeSansBold24pt, the big phase countdown
};
enum class Align : uint8_t { Left, Center, Right };

class Canvas {
 public:
  explicit Canvas(void* sprite) : spr_(sprite) {}
  void setStrip(int16_t top, int16_t height) { top_ = top; h_ = height; }
  int16_t stripTop() const { return top_; }
  int16_t stripBottom() const { return int16_t(top_ + h_); }
  // True if any of rows [y, y+h) fall inside the current strip: use to skip work.
  bool visible(int16_t y, int16_t h) const { return y < top_ + h_ && y + h > top_; }

  void fill(Color c);
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, Color c);
  void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, Color c);
  void fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, Color c);
  void drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, Color c);
  void fillCircle(int16_t x, int16_t y, int16_t r, Color c);          // anti-aliased edge
  void drawCircle(int16_t x, int16_t y, int16_t r, Color c);
  void fillEllipse(int16_t x, int16_t y, int16_t rx, int16_t ry, Color c);
  void fillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, Color c);
  void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, Color c);
  // Anti-aliased line of width w with round ends; bg is the colour it is blended over.
  void wideLine(float x0, float y0, float x1, float y1, float w, Color c, Color bg);
  // Anti-aliased ring segment between radii ir..r, angles in degrees, 0 = 6 o'clock, clockwise
  // (TFT_eSPI drawSmoothArc convention); bg is the colour it is blended over.
  void arc(int16_t cx, int16_t cy, int16_t r, int16_t ir, uint16_t startDeg, uint16_t endDeg,
           Color c, Color bg);
  // Vertical gradient from top colour to bottom colour.
  void vGradient(int16_t x, int16_t y, int16_t w, int16_t h, Color top, Color bottom);
  void pixel(int16_t x, int16_t y, Color c);

  // Text with y as the TOP of the line box; transparent background.
  void text(const char* s, int16_t x, int16_t y, Font f, Color c, Align a = Align::Left);
  int16_t textWidth(const char* s, Font f);
  int16_t fontHeight(Font f);

 private:
  void* spr_;
  int16_t top_ = 0;
  int16_t h_ = H;
};

}  // namespace gfx
