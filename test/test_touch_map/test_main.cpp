#include <unity.h>
// The native env lib_ignores `board`, so include by relative path.
#include "../../lib/board/src/TouchMap.h"

void setUp() {}
void tearDown() {}

using touchmap::Calib;

static void mapTo(const Calib& c, int rx, int ry, int& x, int& y) {
  int16_t ox, oy;
  touchmap::map(c, rx, ry, ox, oy);
  x = ox;
  y = oy;
}

void test_identity_endpoints() {
  Calib c = {0, 239, 0, 319, false, false, false};
  int x, y;
  mapTo(c, 0, 0, x, y);
  TEST_ASSERT_EQUAL(0, x);
  TEST_ASSERT_EQUAL(0, y);
  mapTo(c, 239, 319, x, y);
  TEST_ASSERT_EQUAL(239, x);
  TEST_ASSERT_EQUAL(319, y);
}

void test_scales_raw_range() {
  Calib c = {200, 3800, 200, 3800, false, false, false};
  int x, y;
  mapTo(c, 200, 3800, x, y);
  TEST_ASSERT_EQUAL(0, x);
  TEST_ASSERT_EQUAL(319, y);
  mapTo(c, 2000, 2000, x, y);
  TEST_ASSERT_INT_WITHIN(1, 119, x);
  TEST_ASSERT_INT_WITHIN(1, 159, y);
}

void test_clamps_out_of_range() {
  Calib c = {200, 3800, 200, 3800, false, false, false};
  int x, y;
  mapTo(c, -50, 9000, x, y);
  TEST_ASSERT_EQUAL(0, x);
  TEST_ASSERT_EQUAL(319, y);
  mapTo(c, 9000, 0, x, y);
  TEST_ASSERT_EQUAL(239, x);
  TEST_ASSERT_EQUAL(0, y);
}

void test_reversed_min_max() {
  Calib c = {3800, 200, 3800, 200, false, false, false};
  int x, y;
  mapTo(c, 3800, 3800, x, y);
  TEST_ASSERT_EQUAL(0, x);
  TEST_ASSERT_EQUAL(0, y);
  mapTo(c, 200, 200, x, y);
  TEST_ASSERT_EQUAL(239, x);
  TEST_ASSERT_EQUAL(319, y);
}

void test_invert() {
  Calib c = {0, 239, 0, 319, false, true, true};
  int x, y;
  mapTo(c, 0, 0, x, y);
  TEST_ASSERT_EQUAL(239, x);
  TEST_ASSERT_EQUAL(319, y);
  mapTo(c, 239, 319, x, y);
  TEST_ASSERT_EQUAL(0, x);
  TEST_ASSERT_EQUAL(0, y);
}

void test_swap_xy_before_ranges() {
  // Raw x spans the screen height after the swap.
  Calib c = {0, 239, 0, 319, true, false, false};
  int x, y;
  mapTo(c, 319, 0, x, y);  // raw (319,0) -> swapped (0,319)
  TEST_ASSERT_EQUAL(0, x);
  TEST_ASSERT_EQUAL(319, y);
  mapTo(c, 0, 239, x, y);
  TEST_ASSERT_EQUAL(239, x);
  TEST_ASSERT_EQUAL(0, y);
}

void test_degenerate_range_is_safe() {
  Calib c = {100, 100, 100, 100, false, false, false};
  int x, y;
  mapTo(c, 500, 500, x, y);
  TEST_ASSERT_EQUAL(0, x);
  TEST_ASSERT_EQUAL(0, y);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_identity_endpoints);
  RUN_TEST(test_scales_raw_range);
  RUN_TEST(test_clamps_out_of_range);
  RUN_TEST(test_reversed_min_max);
  RUN_TEST(test_invert);
  RUN_TEST(test_swap_xy_before_ranges);
  RUN_TEST(test_degenerate_range_is_safe);
  return UNITY_END();
}
