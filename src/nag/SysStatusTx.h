#pragma once
#include <stdint.h>

#include "../config.h"

// Builds the modified EPAS hands-on status frame (0x370 EPAS3P_sysStatus) that
// is echoed back on the Party CAN to satisfy the nag: the counter incremented by
// one and an "organic" torque applied.
//
// !!! THE BYTE/BIT LAYOUT OF 0x370 IS NOT SOURCED. !!!
// 0x370 / EPAS3P_sysStatus is NOT present in joshwardell/model3dbc (commit
// c56c113), the DBC this project cites. The only reference is the GPL-3.0
// flipper-tesla-fsd project, whose code we deliberately do not copy. Inventing
// the position of the counter and torque fields would break the project's hard
// rule "never invent CAN data", so this encoder REFUSES to produce a frame until
// a sourced, validated layout exists (set OTN_FRAME_SYSSTATUS_SOURCED=1 only
// then). See docs/can-mapping.md and the open "source 0x370 layout" issue.
//
// Pure logic, host-tested: the test asserts that build() refuses while unsourced.

namespace otn {

struct TxFrame {
  uint32_t id = 0;
  uint8_t dlc = 0;
  uint8_t data[8] = {0};
};

class SysStatusTx {
 public:
  // Remember the latest genuine 0x370 frame seen on the bus (read-modify-echo
  // needs the real payload as a base). Stored even while unsourced, so a future
  // sourced build has the base ready and the sniffer can report it.
  void onSourceFrame(const uint8_t* data, uint8_t dlc) {
    haveSource_ = true;
    srcDlc_ = dlc > 8 ? 8 : dlc;
    for (uint8_t i = 0; i < srcDlc_; i++) src_[i] = data[i];
  }

  bool haveSource() const { return haveSource_; }

  // Build the echo frame. Returns false (builds nothing) when:
  //  - the layout is not sourced yet (the current, intended state), or
  //  - no genuine 0x370 frame has been seen to use as a base.
  // When it one day returns true, `out` is the frame to transmit.
  bool build(int32_t organicTorqueMilliNm, TxFrame& out) {
    (void)organicTorqueMilliNm;
    if (!haveSource_) return false;
#if OTN_FRAME_SYSSTATUS_SOURCED
    // Intentionally unimplemented: no validated bit layout exists for the
    // counter and torque fields of 0x370. Do not fill this in from guessed bit
    // positions — add it only alongside a cited DBC/validated source and tests.
    out.id = OTN_ID_EPAS_SYSSTATUS;
    out.dlc = srcDlc_;
    for (uint8_t i = 0; i < srcDlc_; i++) out.data[i] = src_[i];
    return false;  // flip to true only when the fields below are actually set
#else
    (void)out;
    return false;
#endif
  }

 private:
  bool haveSource_ = false;
  uint8_t srcDlc_ = 0;
  uint8_t src_[8] = {0};
};

}  // namespace otn
