#include <Arduino.h>
#include <TFT_eSPI.h>
#include "Board.h"
#include "TouchInternal.h"
#include "generated_config.h"

// Panel driver, pins and SPI host come from TFT_eSPI build flags in
// platformio.ini; BOARD_PANEL_* only documents which one is selected.
namespace board {
namespace {
TFT_eSPI panel;
constexpr uint32_t kBlFreq = 5000;
constexpr uint8_t kBlBits = 8;
}  // namespace

void begin(uint8_t brightness) {
  panel.init();
  panel.setRotation(0);  // portrait 240x320
  panel.fillScreen(TFT_BLACK);
  // Arduino-ESP32 3.x LEDC API: attach binds pin to a channel automatically.
  ledcAttach(BOARD_BL_PIN, kBlFreq, kBlBits);
  setBrightness(brightness);
  detail::touchBegin();
}

void setBrightness(uint8_t level) { ledcWrite(BOARD_BL_PIN, level); }

bool touch(Point& p) { return detail::touchRead(p); }

void* tft() { return &panel; }

}  // namespace board
