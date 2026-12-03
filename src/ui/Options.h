#pragma once
#include <stdint.h>

// Session length and pace choices, shared by Setup, Player and Prefs.
namespace options {

constexpr uint8_t COUNT = 4;

constexpr uint8_t MINUTES[COUNT] = {1, 3, 5, 10};
constexpr const char* LENGTH_LABELS[COUNT] = {"1", "3", "5", "10"};

constexpr uint8_t PACE_PCT[COUNT] = {75, 100, 125, 150};
constexpr const char* PACE_LABELS[COUNT] = {"0.75x", "1x", "1.25x", "1.5x"};

constexpr uint32_t lengthMs(uint8_t i) { return uint32_t(MINUTES[i]) * 60000u; }
constexpr float pace(uint8_t i) { return PACE_PCT[i] / 100.0f; }

// Index of value in table, or fallback if it is not an option.
constexpr uint8_t indexOf(const uint8_t (&table)[COUNT], uint8_t value, uint8_t fallback) {
  for (uint8_t i = 0; i < COUNT; i++)
    if (table[i] == value) return i;
  return fallback;
}

}  // namespace options
