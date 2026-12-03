#pragma once
#include "Canvas.h"

// Shell palette ("porcelain sky") for menu, setup and done screens. Colour
// accents come from the selected exercise's palette, not from here.
namespace theme {
constexpr gfx::Color BG = gfx::hex(0xE9EFF5);
constexpr gfx::Color PANEL = gfx::hex(0xFFFFFF);
constexpr gfx::Color INK = gfx::hex(0x1F2B45);
constexpr gfx::Color MUTED = gfx::hex(0x71819C);
constexpr gfx::Color LINE = gfx::hex(0xC9D3E0);

constexpr int16_t PAD = 12;       // outer screen margin
constexpr int16_t RADIUS = 10;    // panel / button corner radius
constexpr int16_t ROW_H = 52;     // menu row height
constexpr int16_t BUTTON_H = 44;  // minimum touch target height
}  // namespace theme
