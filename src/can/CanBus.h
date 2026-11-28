#pragma once
#include <stddef.h>
#include <stdint.h>

// CAN access through the ESP32 TWAI controller, in NORMAL mode.
//
// This is the fundamental difference from the read-only sibling project
// OpenTeslaBatteryESP: to suppress the nag the device must TRANSMIT, so the
// controller runs in TWAI_MODE_NORMAL. A normal-mode node also ACKs every valid
// frame it receives — that is required to sit on the bus and cannot be switched
// off while still transmitting. The "kill switch" (OTN_TX_ENABLED / the runtime
// pause) stops THIS firmware's own frames (0x370 echoes); it does not stop ACK
// bits. There is no way to be truly invisible on the bus. See
// docs/safety-and-legal.md.

struct CanFrame {
  uint32_t id;
  uint8_t dlc;
  uint8_t data[8];
  uint32_t timestampMs;
};

struct CanStats {
  uint32_t received;
  uint32_t transmitted;   // frames THIS firmware put on the bus
  uint32_t txErrors;      // transmit failures (timeout, bus-off, etc.)
  uint32_t missed;        // RX queue overruns
  uint32_t busErrors;
  uint32_t lastFrameMs;   // meaningful only if received > 0
  uint32_t lastTxMs;      // meaningful only if transmitted > 0
};

class CanBus {
 public:
  // Bitrate fixed at 500 kbit/s (Tesla Model 3/Y buses). Normal mode.
  bool begin(int txPin, int rxPin);
  // Non-blocking read: true and fills `out` if a frame is available.
  bool read(CanFrame& out, uint32_t timeoutMs = 0);
  // Queue one standard 11-bit data frame for transmission. Returns false if the
  // controller is not running or the queue timed out. The CALLER is responsible
  // for the kill switch and DAS gate: CanBus transmits whatever it is given.
  bool transmit(uint32_t id, const uint8_t* data, uint8_t dlc, uint32_t timeoutMs = 10);
  CanStats stats() const { return stats_; }
  bool running() const { return running_; }
  void end();

 private:
  bool running_ = false;
  CanStats stats_{};
};
