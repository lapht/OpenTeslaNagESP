#include <unity.h>

#include "nag/OrganicTorque.h"
#include "nag/SysStatusTx.h"

using namespace otn;

void setUp() {}
void tearDown() {}

void test_torque_stays_within_cap() {
  OrganicTorque t(12345u);
  int32_t minV = 0, maxV = 0;
  for (uint32_t ms = 0; ms < 120000; ms += 20) {
    int32_t v = t.update(ms);
    TEST_ASSERT_TRUE(v <= OrganicTorque::kCapMilliNm);
    TEST_ASSERT_TRUE(v >= -OrganicTorque::kCapMilliNm);
    if (v < minV) minV = v;
    if (v > maxV) maxV = v;
  }
  // Over two minutes it should actually move, not sit at a constant value.
  TEST_ASSERT_TRUE(maxV - minV > OrganicTorque::kWalkStepMilliNm);
}

void test_torque_is_deterministic_for_a_seed() {
  OrganicTorque a(7u), b(7u);
  for (uint32_t ms = 0; ms < 30000; ms += 25) {
    TEST_ASSERT_EQUAL_INT32(a.update(ms), b.update(ms));
  }
}

void test_torque_differs_between_seeds() {
  OrganicTorque a(1u), b(2u);
  bool diverged = false;
  for (uint32_t ms = 0; ms < 30000; ms += 25) {
    if (a.update(ms) != b.update(ms)) diverged = true;
  }
  TEST_ASSERT_TRUE(diverged);
}

// The core honesty guarantee: with no sourced 0x370 layout, the encoder must
// never produce a frame, even when it has a genuine source frame and torque.
void test_encoder_refuses_without_sourced_layout() {
  TEST_ASSERT_EQUAL(0, OTN_FRAME_SYSSTATUS_SOURCED);  // default build state
  SysStatusTx enc;
  TxFrame out;
  TEST_ASSERT_FALSE(enc.build(500, out));          // no source frame yet
  uint8_t sample[8] = {1, 2, 3, 4, 5, 6, 7, 8};
  enc.onSourceFrame(sample, 8);
  TEST_ASSERT_TRUE(enc.haveSource());
  TEST_ASSERT_FALSE(enc.build(500, out));          // has source, still refuses
  TEST_ASSERT_FALSE(enc.build(-1800, out));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_torque_stays_within_cap);
  RUN_TEST(test_torque_is_deterministic_for_a_seed);
  RUN_TEST(test_torque_differs_between_seeds);
  RUN_TEST(test_encoder_refuses_without_sourced_layout);
  return UNITY_END();
}
