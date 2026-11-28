#pragma once
#include <stddef.h>
#include <stdint.h>

#include "HandsOnState.h"

// Read-only diagnostic: watches the *candidate* gate frame IDs at once and, for
// each, records whether it is present and what hands-on state it decodes to.
// This does NOT transmit and does NOT drive the nag gate (that stays on the one
// configured OTN_ID_DAS_STATUS). Its only job is to answer, on a real car,
// "which ID / bus actually carries the hands-on request?" — the open question in
// the gate-ID issue. Pure logic, host-tested.
//
// Candidates and their provenance (see docs/can-mapping.md):
//   0x399  DAS_status, DBC-cited (joshwardell/model3dbc c56c113, ChassisBus)
//   0x39B  DAS_status on HW4 per flipper-tesla-fsd — UNVERIFIED, decoded with the
//          same 42|4 layout on the assumption it matches; label it as such.

namespace otn {

struct GateCandidate {
  uint32_t id = 0;
  bool dbcCited = false;    // true = layout cited from a DBC; false = assumption
  bool seen = false;
  uint32_t frames = 0;
  uint32_t lastMs = 0;
  HandsOnState state = HandsOnState::Unknown;
};

template <size_t N>
class GateObserver {
 public:
  // ids/cited: parallel arrays, length n (<= N). Order is preserved.
  void configure(const uint32_t* ids, const bool* cited, size_t n) {
    count_ = n < N ? n : N;
    for (size_t i = 0; i < count_; i++) {
      cand_[i] = GateCandidate{};
      cand_[i].id = ids[i];
      cand_[i].dbcCited = cited[i];
    }
  }

  // Feed every received frame; only matching candidate IDs are recorded.
  void observe(uint32_t id, const uint8_t* data, uint8_t dlc, uint32_t nowMs) {
    for (size_t i = 0; i < count_; i++) {
      if (cand_[i].id != id) continue;
      cand_[i].seen = true;
      cand_[i].frames++;
      cand_[i].lastMs = nowMs;
      cand_[i].state = decodeHandsOn(data, dlc);
      return;
    }
  }

  size_t count() const { return count_; }
  const GateCandidate& at(size_t i) const { return cand_[i]; }

 private:
  GateCandidate cand_[N]{};
  size_t count_ = 0;
};

}  // namespace otn
