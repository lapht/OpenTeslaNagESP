#pragma once
#include <stdint.h>

#include "HandsOnState.h"

// Decides WHEN the firmware may transmit: only while the car is actively asking
// for hands-on torque (DAS-gated). Pure logic, host-tested, no timers of its own
// (the caller passes millis()). Keeping transmission to exactly these windows is
// what keeps extra traffic off the bus and the detection surface small.
//
// Safety properties, all covered by tests:
//  - If no gate (DAS_status) frame has been seen for kGateStaleMs, transmission
//    stops: a device that cannot read the gate must not transmit blindly.
//  - A short hold (kHoldMs) after the request clears avoids flapping on and off
//    frame-by-frame, but transmission always ends once the hold expires.
//  - "Struck out" (Autopilot locked out) and "suspended" never transmit.

namespace otn {

struct NagGate {
  static constexpr uint32_t kGateStaleMs = 500;  // no DAS_status this long -> stop
  static constexpr uint32_t kHoldMs = 300;       // keep active this long after clear

  // Call on every decoded DAS_status frame.
  void onGateFrame(HandsOnState s, uint32_t nowMs) {
    seen_ = true;
    lastGateMs_ = nowMs;
    last_ = s;
    if (nagIsRequested(s)) lastRequestedMs_ = nowMs;
  }

  // Whether a 0x370 echo may be queued right now.
  bool shouldTransmit(uint32_t nowMs) const {
    if (!seen_) return false;
    if (nowMs - lastGateMs_ > kGateStaleMs) return false;  // blind: stop
    if (last_ == HandsOnState::RequiredStruckOut || last_ == HandsOnState::Suspended)
      return false;
    if (nagIsRequested(last_)) return true;
    // Just cleared: hold briefly to avoid on/off flapping.
    return lastRequestedMs_ != 0 && (nowMs - lastRequestedMs_) <= kHoldMs;
  }

  HandsOnState lastState() const { return seen_ ? last_ : HandsOnState::Unknown; }
  bool gateSeen() const { return seen_; }
  uint32_t lastGateMs() const { return lastGateMs_; }

 private:
  bool seen_ = false;
  HandsOnState last_ = HandsOnState::Unknown;
  uint32_t lastGateMs_ = 0;
  uint32_t lastRequestedMs_ = 0;
};

}  // namespace otn
