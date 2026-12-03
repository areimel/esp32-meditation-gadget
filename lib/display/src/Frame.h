#pragma once
#include "Canvas.h"

// Owns the one 240x160 sprite and renders a full 240x320 frame as two strips.
// The full frame would need 150 KB of contiguous heap, which classic ESP32
// without PSRAM does not have.
class Frame {
 public:
  static constexpr int16_t STRIP_H = 160;

  // Creates the sprite on the TFT (an opaque TFT_eSPI*). Logs and returns false if allocation fails.
  bool begin(void* tft);
  // Calls draw(Canvas&) once per strip (top 0..159, then 160..319) and pushes each.
  template <typename F>
  void render(F&& draw) {
    for (int16_t top = 0; top < gfx::H; top += STRIP_H) {
      canvas_.setStrip(top, STRIP_H);
      draw(canvas_);
      push(top);
    }
  }

 private:
  void push(int16_t top);
  void* sprite_ = nullptr;  // TFT_eSprite*
  gfx::Canvas canvas_{nullptr};
};
