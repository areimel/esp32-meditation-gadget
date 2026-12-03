#pragma once
#include <Breath.h>
#include <Canvas.h>

// A scene is one exercise with its own animated world. Scenes are plain const
// data plus two draw functions, registered in Scenes.cpp.
struct Palette {
  const char* name;   // e.g. "Lagoon"
  gfx::Color bg;      // main background
  gfx::Color bg2;     // secondary background / gradient end
  gfx::Color primary;
  gfx::Color secondary;
  gfx::Color accent;  // also used by the shell for this exercise's buttons and swatch
  gfx::Color ink;     // overlay text colour (phase word, count); must contrast with bg
};

constexpr uint8_t PALETTE_COUNT = 3;

struct Scene {
  const char* title;     // scene name, e.g. "Tide"
  const char* exercise;  // e.g. "4-7-8 relaxing"
  const breath::Pattern* pattern;
  const Palette* palettes;  // PALETTE_COUNT entries
  // Full-screen animation frame. Draw the whole 240x320 world; the shared player
  // overlay draws the phase word/count in the band y 220..300 afterwards, so keep
  // that band calm (no busy detail behind text). nowMs drives idle motion
  // (shimmer, flicker) and stops mattering when state.paused.
  void (*draw)(gfx::Canvas& c, const breath::BreathState& state, const Palette& p, uint32_t nowMs);
  // Static menu icon centred on (cx, cy), fits in a 36x36 box, drawn over theme::PANEL.
  void (*drawIcon)(gfx::Canvas& c, int16_t cx, int16_t cy, const Palette& p);
};

namespace scenes {
constexpr uint8_t COUNT = 5;
const Scene& at(uint8_t index);  // index < COUNT, menu order
}  // namespace scenes
