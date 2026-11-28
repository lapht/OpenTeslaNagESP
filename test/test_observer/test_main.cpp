#include <unity.h>

#include "nag/GateObserver.h"

using namespace otn;

void setUp() {}
void tearDown() {}

static void gatePayload(uint8_t raw, uint8_t out[8]) {
  for (int i = 0; i < 8; i++) out[i] = 0;
  out[5] = (uint8_t)((raw & 0x0F) << 2);  // DAS_autopilotHandsOnState 42|4
}

static GateObserver<3> make() {
  GateObserver<3> o;
  const uint32_t ids[] = {0x399, 0x39B};
  const bool cited[] = {true, false};
  o.configure(ids, cited, 2);
  return o;
}

void test_configure_sets_candidates() {
  GateObserver<3> o = make();
  TEST_ASSERT_EQUAL_UINT(2, o.count());
  TEST_ASSERT_EQUAL_HEX32(0x399, o.at(0).id);
  TEST_ASSERT_TRUE(o.at(0).dbcCited);
  TEST_ASSERT_EQUAL_HEX32(0x39B, o.at(1).id);
  TEST_ASSERT_FALSE(o.at(1).dbcCited);
  TEST_ASSERT_FALSE(o.at(0).seen);
}

void test_observe_records_matching_id_only() {
  GateObserver<3> o = make();
  uint8_t p[8];
  gatePayload(3, p);                 // REQD_VISUAL
  o.observe(0x399, p, 8, 1000);
  o.observe(0x129, p, 8, 1000);      // not a candidate: ignored
  TEST_ASSERT_TRUE(o.at(0).seen);
  TEST_ASSERT_EQUAL_UINT(1, o.at(0).frames);
  TEST_ASSERT_EQUAL(HandsOnState::RequiredVisual, o.at(0).state);
  TEST_ASSERT_FALSE(o.at(1).seen);   // 0x39B never arrived
}

void test_observe_tracks_each_candidate_independently() {
  GateObserver<3> o = make();
  uint8_t a[8], b[8];
  gatePayload(0, a);                 // NOT_REQD on 0x399
  gatePayload(4, b);                 // CHIME_1 on 0x39B
  o.observe(0x399, a, 8, 1000);
  o.observe(0x39B, b, 8, 1100);
  o.observe(0x39B, b, 8, 1200);
  TEST_ASSERT_EQUAL(HandsOnState::NotRequired, o.at(0).state);
  TEST_ASSERT_EQUAL_UINT(1, o.at(0).frames);
  TEST_ASSERT_EQUAL(HandsOnState::RequiredChime1, o.at(1).state);
  TEST_ASSERT_EQUAL_UINT(2, o.at(1).frames);
  TEST_ASSERT_EQUAL_UINT32(1200, o.at(1).lastMs);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_configure_sets_candidates);
  RUN_TEST(test_observe_records_matching_id_only);
  RUN_TEST(test_observe_tracks_each_candidate_independently);
  return UNITY_END();
}
