#pragma once
#include <stdint.h>

// CYD hardware abstraction, selected at build time by boards/boards.yaml
// (BOARD_TOUCH_XPT2046 or BOARD_TOUCH_CST820). The only place that touches the
// panel, touch controller and backlight pins. Nothing here blocks on USB serial.
namespace board {

struct Point {
  int16_t x, y;  // screen pixels, portrait 240x320, origin top-left
};

void begin(uint8_t brightness);    // panel init (portrait, black), touch init, backlight PWM
void setBrightness(uint8_t level);  // 0..255 backlight PWM duty
// Polls the touch controller. Returns true while touched and writes the
// calibrated, clamped point. Returns false when not touched (p untouched).
bool touch(Point& p);
// The TFT_eSPI instance as an opaque pointer (TFT_eSPI*), used by Frame to
// create its sprite. Opaque so this header stays free of TFT_eSPI includes.
void* tft();

}  // namespace board
