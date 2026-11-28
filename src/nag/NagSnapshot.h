#pragma once
#include <stdint.h>

#include "../can/CanBus.h"

// Immutable snapshot of the nag state for the web page / JSON API. Filled under
// a lock in main.cpp and copied out, so the HTTP handler never touches live
// state. Pure data.

struct NagSnapshot {
  // Control.
  bool txCompiledIn;     // OTN_TX_ENABLED at build time
  bool layoutSourced;    // OTN_FRAME_SYSSTATUS_SOURCED (0x370 layout known)
  bool runtimePaused;    // runtime pause switch (defaults to paused)
  bool transmittingNow;  // an echo frame was queued on the most recent tick

  // Gate (DAS_status) view.
  bool gateSeen;
  const char* handsOnState;   // human-readable DAS_autopilotHandsOnState
  bool nagRequested;          // car is actively asking for hands-on torque
  uint32_t gateFrames;        // count of DAS_status frames decoded
  uint32_t lastGateAgeMs;     // age of last gate frame (0 if none)

  // Target (0x370) view.
  bool targetSeen;            // at least one 0x370 frame observed
  uint32_t targetFrames;      // count of 0x370 frames observed
  uint32_t lastTargetAgeMs;   // age of last 0x370 frame (0 if none)

  // Gate candidates (read-only diagnostic): which candidate DAS_status ID is
  // actually present on the tapped bus, and what it decodes to. Helps identify
  // the right gate ID/bus on a real car without driving transmission.
  struct GateCandidateView {
    uint32_t id;
    bool dbcCited;            // true = layout cited from a DBC; false = assumption
    bool seen;
    uint32_t frames;
    uint32_t lastAgeMs;       // age of its last frame (0 if none)
    const char* handsOnState; // decoded DAS_autopilotHandsOnState
    bool nagRequested;
  };
  GateCandidateView gateCandidates[3];
  uint8_t gateCandidateCount;

  // Bus.
  CanStats can;
  uint32_t lastFrameAgeMs;    // age of any last received frame (0 if none)
  uint32_t staleMs;
  uint32_t uptimeMs;
};
