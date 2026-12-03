// Placeholder entry point; the app wiring replaces it.
#include <Arduino.h>

#include "Log.h"
#include "generated_config.h"

void setup() {
  Serial.begin(115200);
  LOG_I("board: %s", BOARD_LABEL);
}

void loop() { delay(10); }
