#include "generated_config.h"
#if BOARD_TOUCH_XPT2046
#include <Arduino.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include "TouchInternal.h"
#include "TouchMap.h"

// Set -DTOUCH_DEBUG=1 to log raw readings (use them to tune the min/max in
// boards/boards.yaml). Logging never waits on the serial port.
namespace board::detail {
namespace {
constexpr int kMinPressure = 200;
constexpr touchmap::Calib kCalib = {
    BOARD_TOUCH_X_MIN, BOARD_TOUCH_X_MAX, BOARD_TOUCH_Y_MIN, BOARD_TOUCH_Y_MAX,
    BOARD_TOUCH_SWAP_XY != 0, BOARD_TOUCH_INVERT_X != 0, BOARD_TOUCH_INVERT_Y != 0};

// Touch has its own bus (VSPI); the display uses HSPI.
SPIClass touchSpi(VSPI);
XPT2046_Touchscreen ts(BOARD_TOUCH_CS, BOARD_TOUCH_IRQ);
}  // namespace

void touchBegin() {
  touchSpi.begin(BOARD_TOUCH_SCLK, BOARD_TOUCH_MISO, BOARD_TOUCH_MOSI, BOARD_TOUCH_CS);
  ts.begin(touchSpi);
  ts.setRotation(0);
}

bool touchRead(Point& p) {
  if (!ts.touched()) return false;
  TS_Point raw = ts.getPoint();
  if (raw.z < kMinPressure) return false;
#if TOUCH_DEBUG
  Serial.printf("touch raw x=%d y=%d z=%d\n", raw.x, raw.y, raw.z);
#endif
  touchmap::map(kCalib, raw.x, raw.y, p.x, p.y);
  return true;
}

}  // namespace board::detail
#endif
