#include "generated_config.h"
#if BOARD_TOUCH_CST820
#include <Arduino.h>
#include <Wire.h>
#include "TouchInternal.h"
#include "TouchMap.h"

// UNVERIFIED on hardware: the pins come from boards.yaml and the panel
// orientation is assumed to match the display (identity calibration).
namespace board::detail {
namespace {
constexpr uint8_t kAddr = 0x15;
constexpr uint8_t kRegFingers = 0x02;  // then XH, XL, YH, YL
constexpr touchmap::Calib kCalib = {0, touchmap::kWidth - 1, 0, touchmap::kHeight - 1,
                                    false, false, false};
}  // namespace

void touchBegin() {
  pinMode(BOARD_TOUCH_RST, OUTPUT);
  digitalWrite(BOARD_TOUCH_RST, LOW);
  delay(10);
  digitalWrite(BOARD_TOUCH_RST, HIGH);
  delay(50);  // controller needs time to boot after reset
  Wire.begin(BOARD_TOUCH_SDA, BOARD_TOUCH_SCL, 400000);
  // Disable auto-standby (reg 0xFE = 0xFF): otherwise the chip may NAK reads after
  // a few idle seconds and drop the first touch. Unverified on hardware.
  Wire.beginTransmission(kAddr);
  Wire.write(0xFE);
  Wire.write(0xFF);
  Wire.endTransmission();
}

bool touchRead(Point& p) {
  Wire.beginTransmission(kAddr);
  Wire.write(kRegFingers);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(static_cast<int>(kAddr), 5) != 5) return false;
  uint8_t fingers = Wire.read();
  uint8_t xh = Wire.read(), xl = Wire.read(), yh = Wire.read(), yl = Wire.read();
  if (fingers == 0) return false;
  int rx = ((xh & 0x0F) << 8) | xl;
  int ry = ((yh & 0x0F) << 8) | yl;
  touchmap::map(kCalib, rx, ry, p.x, p.y);
  return true;
}

}  // namespace board::detail
#endif
