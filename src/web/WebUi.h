#pragma once
#include <functional>

#include "../nag/NagSnapshot.h"

// SoftAP + async HTTP server + DNS (friendly name / captive portal) + mDNS.
//   GET  /            -> data/index.html (LittleFS)
//   GET  /api/status  -> JSON snapshot (control state, gate, target, CAN stats)
//   POST /api/toggle  -> flip the runtime pause switch, returns {"active":bool}
class WebUi {
 public:
  using Snapshot = std::function<NagSnapshot()>;
  using TogglePause = std::function<bool()>;  // returns new active (unpaused) state
  bool begin(Snapshot snapshot, TogglePause toggle);
};
