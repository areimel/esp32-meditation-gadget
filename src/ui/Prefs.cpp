#include "Prefs.h"

#include <Settings.h>

#include "generated_config.h"

namespace {
constexpr const char* NS = "breathe";
const char* const THEME_KEYS[Prefs::EXERCISES] = {"theme0", "theme1", "theme2", "theme3", "theme4"};

uint8_t clamped(uint8_t v, uint8_t count) { return v < count ? v : 0; }
}  // namespace

void Prefs::load() {
  Settings s(NS);
  last = clamped(s.getU8("last", 0), EXERCISES);
  len = clamped(s.getU8("len", options::indexOf(options::MINUTES, AppConfig::SESSION_DEFAULT_MINUTES, 1)),
                options::COUNT);
  pace = clamped(s.getU8("pace", options::indexOf(options::PACE_PCT, AppConfig::SESSION_DEFAULT_PACE_PCT, 1)),
                 options::COUNT);
  for (uint8_t i = 0; i < EXERCISES; i++) theme[i] = clamped(s.getU8(THEME_KEYS[i], 0), THEMES);
}

void Prefs::save() const {
  Settings s(NS);  // putU8 skips unchanged values
  s.putU8("last", last);
  s.putU8("len", len);
  s.putU8("pace", pace);
  for (uint8_t i = 0; i < EXERCISES; i++) s.putU8(THEME_KEYS[i], theme[i]);
}
