#pragma once
#include <stdint.h>

// Generates a slowly varying, bounded "organic" steering torque value, so an
// echoed hands-on frame does not carry a constant (obviously synthetic) torque.
// Concept reference: hypery11/flipper-tesla-fsd (GPL-3.0) describes a random
// walk with periodic impulses. This is an independent, clean-room implementation
// of that *idea* in milli-newton-metres; no code is copied from that project.
//
// Honesty note: a varying value is harder to spot than a constant one, but this
// does NOT make the device undetectable. The output unit is abstract torque; how
// (or whether) it maps into the 0x370 payload is unresolved (see SysStatusTx.h).
//
// Pure and deterministic given a seed, so it is unit-tested on the host.

namespace otn {

class OrganicTorque {
 public:
  static constexpr int32_t kCapMilliNm = 1800;       // |torque| <= 1.8 Nm
  static constexpr int32_t kWalkStepMilliNm = 120;   // max change per update
  static constexpr uint32_t kImpulseMinMs = 5000;    // impulse every 5..9 s
  static constexpr uint32_t kImpulseMaxMs = 9000;
  static constexpr int32_t kImpulseMilliNm = 600;    // extra kick on an impulse

  explicit OrganicTorque(uint32_t seed = 0xA5A5A5A5u) : rng_(seed ? seed : 1u) {}

  // Advance to time `nowMs` and return the current torque in milli-Nm.
  int32_t update(uint32_t nowMs) {
    if (!started_) {
      started_ = true;
      lastMs_ = nowMs;
      nextImpulseMs_ = nowMs + impulseInterval();
      return value_;
    }
    if (nowMs == lastMs_) return value_;
    lastMs_ = nowMs;

    // Small signed random-walk step.
    int32_t step = (int32_t)(next() % (2 * kWalkStepMilliNm + 1)) - kWalkStepMilliNm;
    value_ += step;

    // Periodic impulse: a larger kick, with a random sign.
    if ((int32_t)(nowMs - nextImpulseMs_) >= 0) {
      int32_t kick = (next() & 1) ? kImpulseMilliNm : -kImpulseMilliNm;
      value_ += kick;
      nextImpulseMs_ = nowMs + impulseInterval();
    }

    if (value_ > kCapMilliNm) value_ = kCapMilliNm;
    if (value_ < -kCapMilliNm) value_ = -kCapMilliNm;
    return value_;
  }

  int32_t value() const { return value_; }

 private:
  // Small xorshift PRNG: deterministic, no <random>, host- and MCU-identical.
  uint32_t next() {
    uint32_t x = rng_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_ = x;
    return x;
  }
  uint32_t impulseInterval() {
    uint32_t span = kImpulseMaxMs - kImpulseMinMs + 1;
    return kImpulseMinMs + (next() % span);
  }

  uint32_t rng_;
  int32_t value_ = 0;
  uint32_t lastMs_ = 0;
  uint32_t nextImpulseMs_ = 0;
  bool started_ = false;
};

}  // namespace otn
