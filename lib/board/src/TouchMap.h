#pragma once
#include <stdint.h>

// Pure raw-touch to screen-pixel mapping, host-tested.
// Order: swap_xy first, so min/max describe the screen-oriented axes (x spans
// the 240 px width, y the 320 px height). A min greater than max is fine and
// means the axis runs backwards. invert_* then flips the result.
namespace touchmap {

constexpr int kWidth = 240;
constexpr int kHeight = 320;

struct Calib {
  int xMin, xMax, yMin, yMax;
  bool swapXy, invertX, invertY;
};

constexpr int scaleAxis(int v, int lo, int hi, int size) {
  if (lo == hi) return 0;
  // 32-bit is enough: raw values are 12-bit and size <= 320.
  long p = (static_cast<long>(v) - lo) * (size - 1) / (hi - lo);
  if (p < 0) p = 0;
  if (p > size - 1) p = size - 1;
  return static_cast<int>(p);
}

inline void map(const Calib& c, int rawX, int rawY, int16_t& outX, int16_t& outY) {
  if (c.swapXy) {
    int t = rawX;
    rawX = rawY;
    rawY = t;
  }
  int x = scaleAxis(rawX, c.xMin, c.xMax, kWidth);
  int y = scaleAxis(rawY, c.yMin, c.yMax, kHeight);
  if (c.invertX) x = kWidth - 1 - x;
  if (c.invertY) y = kHeight - 1 - y;
  outX = static_cast<int16_t>(x);
  outY = static_cast<int16_t>(y);
}

}  // namespace touchmap
