#pragma once
#include <stdint.h>

// Pure breathing-session engine: no Arduino or hardware includes, host-tested.
namespace breath {

enum class Phase : uint8_t { In, HoldIn, Out, HoldOut };

struct Step {
  Phase phase;
  uint16_t tenths;  // base duration in tenths of a second (4 s = 40)
};

constexpr uint8_t MAX_STEPS = 4;

struct Pattern {
  const char* label;  // e.g. "4-7-8"
  uint8_t count;      // 1..MAX_STEPS
  Step steps[MAX_STEPS];
};

// Pace multiplier applied to every step, e.g. 0.75 faster, 1.5 slower.
uint32_t stepMs(const Step& step, float pace);
uint32_t cycleMs(const Pattern& pattern, float pace);

// Sine ease in-out, t clamped to 0..1.
float easeInOut(float t);

struct BreathState {
  Phase phase;
  uint8_t step;            // index into pattern.steps
  float progress;          // 0..1 through the current step (linear)
  float level;             // 0..1 lung fullness: In eases 0->1, HoldIn 1, Out eases 1->0, HoldOut 0
  uint16_t stepSecsLeft;   // whole seconds left in the step, rounded up (never 0 while running)
  uint32_t elapsedMs;      // active (unpaused) time since start
  uint32_t totalMs;        // planned session length, rounded up to whole cycles
  uint32_t remainingMs;    // totalMs - elapsedMs, 0 when done
  uint16_t cycle;          // 0-based cycle number
  bool paused;
  bool done;               // true once elapsedMs >= totalMs; state then freezes at the end
};

// One session. Times are millis() values; elapsed math is wrap-safe.
// The session always ends on a cycle boundary: totalMs = ceil(lengthMs / cycle) cycles
// (at least one cycle).
class Session {
 public:
  void start(const Pattern& pattern, uint32_t lengthMs, float pace, uint32_t nowMs);
  void pause(uint32_t nowMs);   // no-op if already paused or done
  void resume(uint32_t nowMs);  // no-op if not paused
  bool paused() const { return paused_; }
  bool started() const { return pattern_ != nullptr; }
  BreathState state(uint32_t nowMs) const;

 private:
  uint32_t activeMs(uint32_t nowMs) const;
  const Pattern* pattern_ = nullptr;
  float pace_ = 1.0f;
  uint32_t totalMs_ = 0;
  uint32_t startMs_ = 0;
  uint32_t pausedAt_ = 0;
  uint32_t pausedTotal_ = 0;
  bool paused_ = false;
};

}  // namespace breath
