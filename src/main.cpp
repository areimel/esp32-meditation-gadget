// Wiring only: board touch -> gesture -> app -> strip frame renderer.
#include <Arduino.h>

#include "App.h"
#include "Board.h"
#include "Frame.h"
#include "Gesture.h"
#include "Log.h"
#include "generated_config.h"

namespace {
constexpr uint32_t kFrameMs = 33;  // cap at ~30 fps; strips usually take longer anyway

App app;
Frame frame;
bool frameReady = false;
// Taps fire on release, when the panel no longer reports a position, so the
// last pressed point is kept for hit testing.
Gesture touchGesture{AppConfig::DEBOUNCE_MS, AppConfig::DOUBLE_CLICK_MS, AppConfig::LONG_PRESS_MS};
board::Point lastPoint{0, 0};
uint32_t lastFrameAt = 0;

void handleTouch(uint32_t now) {
  board::Point p;
  const bool down = board::touch(p);
  if (down) lastPoint = p;
  switch (touchGesture.update(down, now)) {
    case GestureEvent::SINGLE:
      app.onTap(lastPoint.x, lastPoint.y, now);
      break;
    case GestureEvent::HOLD:
      app.onLongPress(lastPoint.x, lastPoint.y, now);
      break;
    default:
      break;
  }
}
}  // namespace

void setup() {
  Serial.begin(115200);  // never waits for a host
  board::begin(AppConfig::DISPLAY_BRIGHTNESS);
  frameReady = frame.begin(board::tft());
  if (!frameReady) LOG_E("frame buffer allocation failed; display disabled");
  touchGesture.setAssigned(/*dbl=*/false, /*hold=*/true);  // instant taps, long press ends a session
  app.begin(millis());
  LOG_I("%s %s on %s", AppConfig::PROJECT_NAME, FIRMWARE_VERSION, BOARD_LABEL);
}

void loop() {
  const uint32_t now = millis();
  handleTouch(now);
  app.tick(now);
  if (frameReady && app.wantsFrame() && now - lastFrameAt >= kFrameMs) {
    lastFrameAt = now;
    frame.render([now](gfx::Canvas& c) { app.draw(c, now); });
    app.frameDrawn();
  }
  delay(1);
}
