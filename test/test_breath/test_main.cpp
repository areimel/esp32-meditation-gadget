#include <unity.h>
#include "Breath.h"

using namespace breath;

void setUp() {}
void tearDown() {}

static const Pattern BOX = {"4-4-4-4", 4,
    {{Phase::In, 40}, {Phase::HoldIn, 40}, {Phase::Out, 40}, {Phase::HoldOut, 40}}};
static const Pattern P478 = {"4-7-8", 3,
    {{Phase::In, 40}, {Phase::HoldIn, 70}, {Phase::Out, 80}, {}}};
static const Pattern COH = {"coherent", 2, {{Phase::In, 55}, {Phase::Out, 55}, {}, {}}};

static Session run(const Pattern& p, uint32_t len, float pace = 1.0f, uint32_t t0 = 0) {
  Session s;
  s.start(p, len, pace, t0);
  return s;
}

void test_ease_endpoints_and_mid() {
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, easeInOut(0.0f));
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.5f, easeInOut(0.5f));
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, easeInOut(1.0f));
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, easeInOut(-3.0f));
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, easeInOut(7.0f));
}

void test_step_and_cycle_ms() {
  TEST_ASSERT_EQUAL_UINT32(4000, stepMs(BOX.steps[0], 1.0f));
  TEST_ASSERT_EQUAL_UINT32(6000, stepMs(BOX.steps[0], 1.5f));
  TEST_ASSERT_EQUAL_UINT32(5500, stepMs(COH.steps[0], 1.0f));
  TEST_ASSERT_EQUAL_UINT32(19000, cycleMs(P478, 1.0f));
  TEST_ASSERT_EQUAL_UINT32(11000, cycleMs(COH, 1.0f));
}

void test_box_phases() {
  Session s = run(BOX, 64000);
  BreathState a = s.state(0);
  TEST_ASSERT_EQUAL(Phase::In, a.phase);
  TEST_ASSERT_EQUAL_UINT8(0, a.step);
  TEST_ASSERT_EQUAL(Phase::In, s.state(3999).phase);
  TEST_ASSERT_EQUAL(Phase::HoldIn, s.state(4000).phase);
  TEST_ASSERT_EQUAL(Phase::Out, s.state(8000).phase);
  TEST_ASSERT_EQUAL(Phase::HoldOut, s.state(12000).phase);
  BreathState c = s.state(16000);
  TEST_ASSERT_EQUAL(Phase::In, c.phase);
  TEST_ASSERT_EQUAL_UINT16(1, c.cycle);
}

void test_total_rounding() {
  Session s = run(P478, 60000);
  BreathState st = s.state(0);
  TEST_ASSERT_EQUAL_UINT32(76000, st.totalMs);
  TEST_ASSERT_EQUAL_UINT32(76000, st.remainingMs);
  TEST_ASSERT_EQUAL_UINT32(16000, run(BOX, 1).state(0).totalMs);
  TEST_ASSERT_EQUAL_UINT32(16000, run(BOX, 0).state(0).totalMs);
  TEST_ASSERT_EQUAL_UINT32(32000, run(BOX, 32000).state(0).totalMs);
}

void test_coherent() {
  Session s = run(COH, 60000);
  TEST_ASSERT_EQUAL_UINT32(66000, s.state(0).totalMs);
  TEST_ASSERT_EQUAL(Phase::In, s.state(5499).phase);
  TEST_ASSERT_EQUAL(Phase::Out, s.state(5500).phase);
  BreathState b = s.state(11000);
  TEST_ASSERT_EQUAL(Phase::In, b.phase);
  TEST_ASSERT_EQUAL_UINT16(1, b.cycle);
}

void test_pace_scaling() {
  Session s = run(BOX, 60000, 1.5f);
  TEST_ASSERT_EQUAL_UINT32(72000, s.state(0).totalMs);
  TEST_ASSERT_EQUAL(Phase::In, s.state(5999).phase);
  TEST_ASSERT_EQUAL(Phase::HoldIn, s.state(6000).phase);
}

void test_levels() {
  Session s = run(BOX, 16000);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, s.state(0).level);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.5f, s.state(2000).level);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 1.0f, s.state(4000).level);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 1.0f, s.state(6000).level);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 1.0f, s.state(8000).level);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.5f, s.state(10000).level);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, s.state(12000).level);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.5f, s.state(1000).progress * 2.0f);
}

void test_step_secs_left() {
  Session s = run(BOX, 16000);
  TEST_ASSERT_EQUAL_UINT16(4, s.state(0).stepSecsLeft);
  TEST_ASSERT_EQUAL_UINT16(4, s.state(1).stepSecsLeft);
  TEST_ASSERT_EQUAL_UINT16(3, s.state(1000).stepSecsLeft);
  TEST_ASSERT_EQUAL_UINT16(1, s.state(3999).stepSecsLeft);
  TEST_ASSERT_EQUAL_UINT16(4, s.state(4000).stepSecsLeft);
}

void test_pause_resume() {
  Session s = run(BOX, 16000, 1.0f, 1000);
  s.pause(3000);
  TEST_ASSERT_TRUE(s.paused());
  BreathState p = s.state(50000);
  TEST_ASSERT_TRUE(p.paused);
  TEST_ASSERT_EQUAL_UINT32(2000, p.elapsedMs);
  s.pause(60000);  // no-op: pausedAt must not move
  s.resume(61000);
  TEST_ASSERT_FALSE(s.paused());
  s.resume(70000);  // no-op
  BreathState r = s.state(63000);
  TEST_ASSERT_EQUAL_UINT32(4000, r.elapsedMs);
  TEST_ASSERT_EQUAL(Phase::HoldIn, r.phase);
}

void test_done_freezes() {
  Session s = run(BOX, 16000);
  BreathState d = s.state(16000);
  TEST_ASSERT_TRUE(d.done);
  TEST_ASSERT_EQUAL_UINT32(16000, d.elapsedMs);
  TEST_ASSERT_EQUAL_UINT32(0, d.remainingMs);
  TEST_ASSERT_EQUAL(Phase::HoldOut, d.phase);
  TEST_ASSERT_EQUAL_UINT8(3, d.step);
  TEST_ASSERT_EQUAL_UINT16(0, d.cycle);  // 16 s is a single cycle
  TEST_ASSERT_EQUAL_UINT16(0, d.stepSecsLeft);
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, d.progress);
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, d.level);
  BreathState later = s.state(99999);
  TEST_ASSERT_TRUE(later.done);
  TEST_ASSERT_EQUAL_UINT32(16000, later.elapsedMs);
  TEST_ASSERT_FALSE(s.state(15999).done);
  s.pause(99999);  // no-op when done
  TEST_ASSERT_FALSE(s.paused());
  // Ending on an Out step freezes at empty lungs, on In at full.
  Session o = run(COH, 11000);
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, o.state(20000).level);
}

void test_wraparound() {
  const uint32_t t0 = 0xFFFFF000u;
  Session s = run(BOX, 16000, 1.0f, t0);
  BreathState a = s.state(t0 + 4000);  // wraps past zero
  TEST_ASSERT_EQUAL_UINT32(4000, a.elapsedMs);
  TEST_ASSERT_EQUAL(Phase::HoldIn, a.phase);
  s.pause(t0 + 1000);
  s.resume(t0 + 6000);
  TEST_ASSERT_EQUAL_UINT32(1000, s.state(t0 + 6000).elapsedMs);
}

void test_unstarted() {
  Session s;
  TEST_ASSERT_FALSE(s.started());
  BreathState z = s.state(12345);
  TEST_ASSERT_EQUAL(Phase::In, z.phase);
  TEST_ASSERT_FALSE(z.done);
  TEST_ASSERT_EQUAL_UINT32(0, z.totalMs);
  s.pause(1);
  s.resume(2);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_ease_endpoints_and_mid);
  RUN_TEST(test_step_and_cycle_ms);
  RUN_TEST(test_box_phases);
  RUN_TEST(test_total_rounding);
  RUN_TEST(test_coherent);
  RUN_TEST(test_pace_scaling);
  RUN_TEST(test_levels);
  RUN_TEST(test_step_secs_left);
  RUN_TEST(test_pause_resume);
  RUN_TEST(test_done_freezes);
  RUN_TEST(test_wraparound);
  RUN_TEST(test_unstarted);
  return UNITY_END();
}
