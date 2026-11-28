#pragma once
#include <stdint.h>

#include "CanSignal.h"

// Decodes the Autopilot "hands on the wheel" request that drives the steering
// nag, from the DAS_status frame. Pure logic, host-tested.
//
// Source: joshwardell/model3dbc, Model3CAN.dbc, commit c56c113.
//   BO_ 921 ID399DAS_status: 8 ChassisBus
//   SG_ DAS_autopilotHandsOnState : 42|4@1+ (1,0) [0|15] ""
//   VAL_ 921 DAS_autopilotHandsOnState
//     0 "LC_HANDS_ON_NOT_REQD"            1 "LC_HANDS_ON_REQD_DETECTED"
//     2 "LC_HANDS_ON_REQD_NOT_DETECTED"   3 "LC_HANDS_ON_REQD_VISUAL"
//     4 "LC_HANDS_ON_REQD_CHIME_1"        5 "LC_HANDS_ON_REQD_CHIME_2"
//     6 "LC_HANDS_ON_REQD_SLOWING"        7 "LC_HANDS_ON_REQD_STRUCK_OUT"
//     8 "LC_HANDS_ON_SUSPENDED"           9 "LC_HANDS_ON_REQD_ESCALATED_CHIME_1"
//    10 "LC_HANDS_ON_REQD_ESCALATED_CHIME_2"
//    15 "LC_HANDS_ON_SNA"
//
// NOT VALIDATED on a car. The gate ID/bus and the HW4 variant (0x39B per the
// flipper-tesla-fsd reference) are unconfirmed; see docs/can-mapping.md.

namespace otn {

enum class HandsOnState : uint8_t {
  NotRequired = 0,            // 0  wheel input not being asked for
  RequiredDetected = 1,       // 1  asked, and torque is being detected
  RequiredNotDetected = 2,    // 2  asked, nothing detected yet
  RequiredVisual = 3,         // 3  on-screen "apply light force" prompt
  RequiredChime1 = 4,         // 4  first audible chime
  RequiredChime2 = 5,         // 5  second audible chime
  RequiredSlowing = 6,        // 6  car is slowing (escalation)
  RequiredStruckOut = 7,      // 7  Autopilot locked out for the drive
  Suspended = 8,              // 8  monitoring suspended
  RequiredEscalatedChime1 = 9,
  RequiredEscalatedChime2 = 10,
  Sna = 15,                   // 15 signal not available
  Unknown = 0xFF,
};

inline HandsOnState handsOnFromRaw(uint8_t raw) {
  switch (raw) {
    case 0: case 1: case 2: case 3: case 4: case 5:
    case 6: case 7: case 8: case 9: case 10: case 15:
      return static_cast<HandsOnState>(raw);
    default:
      return HandsOnState::Unknown;
  }
}

// True when the car is actively asking for hands-on torque, i.e. the nag is on
// or imminent. "Detected" is excluded: the car already sees input, so echoing a
// frame would add bus traffic for nothing. "Struck out" is excluded: Autopilot
// is already locked out and no frame will recover it.
inline bool nagIsRequested(HandsOnState s) {
  switch (s) {
    case HandsOnState::RequiredNotDetected:
    case HandsOnState::RequiredVisual:
    case HandsOnState::RequiredChime1:
    case HandsOnState::RequiredChime2:
    case HandsOnState::RequiredSlowing:
    case HandsOnState::RequiredEscalatedChime1:
    case HandsOnState::RequiredEscalatedChime2:
      return true;
    default:
      return false;
  }
}

// Decode straight from a DAS_status payload (8 bytes).
inline HandsOnState decodeHandsOn(const uint8_t* data, uint8_t dlc) {
  // DAS_autopilotHandsOnState : 42|4, little-endian -> (data[5] >> 2) & 0x0F.
  uint32_t raw = extractUnsignedLE(data, dlc, /*startBit=*/42, /*length=*/4);
  return handsOnFromRaw(static_cast<uint8_t>(raw));
}

inline const char* handsOnName(HandsOnState s) {
  switch (s) {
    case HandsOnState::NotRequired: return "not_required";
    case HandsOnState::RequiredDetected: return "detected";
    case HandsOnState::RequiredNotDetected: return "requested";
    case HandsOnState::RequiredVisual: return "visual";
    case HandsOnState::RequiredChime1: return "chime_1";
    case HandsOnState::RequiredChime2: return "chime_2";
    case HandsOnState::RequiredSlowing: return "slowing";
    case HandsOnState::RequiredStruckOut: return "struck_out";
    case HandsOnState::Suspended: return "suspended";
    case HandsOnState::RequiredEscalatedChime1: return "escalated_1";
    case HandsOnState::RequiredEscalatedChime2: return "escalated_2";
    case HandsOnState::Sna: return "sna";
    default: return "unknown";
  }
}

}  // namespace otn
