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

GestureEvent pollTouch(uint32_t now) {
  board::Point p;
  const bool down = board::touch(p);
  if (down) lastPoint = p;
  return touchGesture.update(down, now);
}

void dispatch(GestureEvent event, uint32_t now) {
  if (event == GestureEvent::SINGLE) app.onTap(lastPoint.x, lastPoint.y, now);
  else if (event == GestureEvent::HOLD) app.onLongPress(lastPoint.x, lastPoint.y, now);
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
  dispatch(pollTouch(now), now);
  app.tick(now);
  if (frameReady && app.wantsFrame() && now - lastFrameAt >= kFrameMs) {
    lastFrameAt = now;
    // An animated frame takes tens of ms, long enough to miss a short tap, so touch
    // is sampled again between the strips. The event waits until the frame is done
    // so the screen never changes halfway through a frame.
    GestureEvent midFrame = GestureEvent::NONE;
    frame.render([now, &midFrame](gfx::Canvas& c) {
      if (c.stripTop() > 0) midFrame = pollTouch(millis());
      app.draw(c, now);
    });
    app.frameDrawn();
    dispatch(midFrame, millis());
  }
  delay(1);
}
