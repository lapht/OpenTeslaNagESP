#include <unity.h>

#include "nag/HandsOnState.h"
#include "nag/NagGate.h"

using namespace otn;

void setUp() {}
void tearDown() {}

// DAS_autopilotHandsOnState sits at bit 42, length 4, little-endian, so it is
// (data[5] >> 2) & 0x0F. Build an 8-byte DAS_status payload carrying `raw`.
static void gatePayload(uint8_t raw, uint8_t out[8]) {
  for (int i = 0; i < 8; i++) out[i] = 0;
  out[5] = (uint8_t)((raw & 0x0F) << 2);
}

void test_decode_extracts_field() {
  uint8_t p[8];
  // Values defined in VAL_ 921 DAS_autopilotHandsOnState decode to themselves.
  const uint8_t defined[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 15};
  for (uint8_t raw : defined) {
    gatePayload(raw, p);
    TEST_ASSERT_EQUAL_UINT8(raw, (uint8_t)decodeHandsOn(p, 8));
  }
  // Raw values with no VAL_ entry (11..14) decode to Unknown, not invented.
  for (uint8_t raw = 11; raw <= 14; raw++) {
    gatePayload(raw, p);
    TEST_ASSERT_EQUAL(HandsOnState::Unknown, decodeHandsOn(p, 8));
  }
}

void test_decode_ignores_other_bytes() {
  uint8_t p[8];
  gatePayload(4, p);
  p[0] = 0xFF; p[1] = 0xFF; p[4] = 0xFF; p[6] = 0xFF;  // DAS_statusCounter etc.
  p[5] |= 0x03;  // low 2 bits of byte 5 belong to another signal
  TEST_ASSERT_EQUAL(HandsOnState::RequiredChime1, decodeHandsOn(p, 8));
}

void test_nag_requested_set() {
  TEST_ASSERT_FALSE(nagIsRequested(HandsOnState::NotRequired));
  TEST_ASSERT_FALSE(nagIsRequested(HandsOnState::RequiredDetected));  // already detected
  TEST_ASSERT_TRUE(nagIsRequested(HandsOnState::RequiredNotDetected));
  TEST_ASSERT_TRUE(nagIsRequested(HandsOnState::RequiredVisual));
  TEST_ASSERT_TRUE(nagIsRequested(HandsOnState::RequiredChime1));
  TEST_ASSERT_TRUE(nagIsRequested(HandsOnState::RequiredEscalatedChime2));
  TEST_ASSERT_FALSE(nagIsRequested(HandsOnState::RequiredStruckOut));  // locked out
  TEST_ASSERT_FALSE(nagIsRequested(HandsOnState::Suspended));
  TEST_ASSERT_FALSE(nagIsRequested(HandsOnState::Sna));
}

void test_gate_transmits_only_while_requested() {
  NagGate g;
  TEST_ASSERT_FALSE(g.shouldTransmit(0));  // nothing seen yet
  g.onGateFrame(HandsOnState::NotRequired, 1000);
  TEST_ASSERT_FALSE(g.shouldTransmit(1000));
  g.onGateFrame(HandsOnState::RequiredVisual, 1100);
  TEST_ASSERT_TRUE(g.shouldTransmit(1100));
}

void test_gate_holds_briefly_after_clear_then_stops() {
  NagGate g;
  g.onGateFrame(HandsOnState::RequiredChime1, 1000);
  g.onGateFrame(HandsOnState::NotRequired, 1050);
  TEST_ASSERT_TRUE(g.shouldTransmit(1100));   // within kHoldMs of last request
  TEST_ASSERT_FALSE(g.shouldTransmit(1000 + NagGate::kHoldMs + 1));
}

void test_gate_stops_when_gate_frame_goes_stale() {
  NagGate g;
  g.onGateFrame(HandsOnState::RequiredVisual, 1000);
  TEST_ASSERT_TRUE(g.shouldTransmit(1000));
  // No further gate frames: once we are blind, do not transmit.
  TEST_ASSERT_FALSE(g.shouldTransmit(1000 + NagGate::kGateStaleMs + 1));
}

void test_gate_never_transmits_when_struck_out_or_suspended() {
  NagGate g;
  g.onGateFrame(HandsOnState::RequiredStruckOut, 1000);
  TEST_ASSERT_FALSE(g.shouldTransmit(1000));
  g.onGateFrame(HandsOnState::Suspended, 1100);
  TEST_ASSERT_FALSE(g.shouldTransmit(1100));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_decode_extracts_field);
  RUN_TEST(test_decode_ignores_other_bytes);
  RUN_TEST(test_nag_requested_set);
  RUN_TEST(test_gate_transmits_only_while_requested);
  RUN_TEST(test_gate_holds_briefly_after_clear_then_stops);
  RUN_TEST(test_gate_stops_when_gate_frame_goes_stale);
  RUN_TEST(test_gate_never_transmits_when_struck_out_or_suspended);
  return UNITY_END();
}
