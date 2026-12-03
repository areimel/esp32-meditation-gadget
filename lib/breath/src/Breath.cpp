#include "Breath.h"
#include <math.h>

namespace breath {

namespace {
constexpr float PI_F = 3.14159265358979f;

// Level at the start (end=false) or end (end=true) of a step's phase.
float edgeLevel(Phase p, bool end) {
  switch (p) {
    case Phase::In: return end ? 1.0f : 0.0f;
    case Phase::HoldIn: return 1.0f;
    case Phase::Out: return end ? 0.0f : 1.0f;
    default: return 0.0f;
  }
}

float phaseLevel(Phase p, float progress) {
  float e = easeInOut(progress);
  switch (p) {
    case Phase::In: return e;
    case Phase::HoldIn: return 1.0f;
    case Phase::Out: return 1.0f - e;
    default: return 0.0f;
  }
}
}  // namespace

uint32_t stepMs(const Step& step, float pace) {
  return (uint32_t)lroundf((float)step.tenths * 100.0f * pace);
}

uint32_t cycleMs(const Pattern& pattern, float pace) {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < pattern.count && i < MAX_STEPS; i++) sum += stepMs(pattern.steps[i], pace);
  return sum;
}

float easeInOut(float t) {
  if (t < 0.0f) t = 0.0f;
  if (t > 1.0f) t = 1.0f;
  return 0.5f - 0.5f * cosf(PI_F * t);
}

void Session::start(const Pattern& pattern, uint32_t lengthMs, float pace, uint32_t nowMs) {
  pattern_ = &pattern;
  pace_ = pace;
  uint32_t cyc = cycleMs(pattern, pace);
  if (cyc == 0) cyc = 1;
  uint32_t cycles = (lengthMs + cyc - 1) / cyc;
  if (cycles < 1) cycles = 1;
  totalMs_ = cycles * cyc;
  startMs_ = nowMs;
  pausedAt_ = 0;
  pausedTotal_ = 0;
  paused_ = false;
}

uint32_t Session::activeMs(uint32_t nowMs) const {
  uint32_t ref = paused_ ? pausedAt_ : nowMs;
  return (ref - startMs_) - pausedTotal_;
}

void Session::pause(uint32_t nowMs) {
  if (!pattern_ || paused_ || activeMs(nowMs) >= totalMs_) return;
  paused_ = true;
  pausedAt_ = nowMs;
}

void Session::resume(uint32_t nowMs) {
  if (!paused_) return;
  pausedTotal_ += nowMs - pausedAt_;
  paused_ = false;
}

BreathState Session::state(uint32_t nowMs) const {
  BreathState s = {};
  s.phase = Phase::In;
  if (!pattern_) return s;

  const Pattern& p = *pattern_;
  uint32_t cyc = cycleMs(p, pace_);
  if (cyc == 0) cyc = 1;
  uint32_t elapsed = activeMs(nowMs);
  s.paused = paused_;
  s.totalMs = totalMs_;

  if (elapsed >= totalMs_) {
    uint8_t last = p.count ? p.count - 1 : 0;
    s.done = true;
    s.elapsedMs = totalMs_;
    s.remainingMs = 0;
    s.step = last;
    s.phase = p.steps[last].phase;
    s.progress = 1.0f;
    s.level = edgeLevel(s.phase, true);
    s.stepSecsLeft = 0;
    s.cycle = (uint16_t)(totalMs_ / cyc - 1);
    return s;
  }

  s.elapsedMs = elapsed;
  s.remainingMs = totalMs_ - elapsed;
  s.cycle = (uint16_t)(elapsed / cyc);
  uint32_t pos = elapsed % cyc;
  uint8_t i = 0;
  uint32_t dur = stepMs(p.steps[0], pace_);
  while (i + 1 < p.count && pos >= dur) {
    pos -= dur;
    i++;
    dur = stepMs(p.steps[i], pace_);
  }
  if (dur == 0) dur = 1;
  s.step = i;
  s.phase = p.steps[i].phase;
  s.progress = (float)pos / (float)dur;
  s.level = phaseLevel(s.phase, s.progress);
  uint32_t left = dur - pos;
  s.stepSecsLeft = (uint16_t)((left + 999) / 1000);
  if (s.stepSecsLeft < 1) s.stepSecsLeft = 1;
  return s;
}

}  // namespace breath
