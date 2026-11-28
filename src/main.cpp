// OpenTeslaNagESP - suppresses the Tesla Autopilot steering-wheel nag by
// echoing the EPAS hands-on status frame (0x370) on the Party CAN, only while
// the DAS requests hands-on. Nag only. No FSD unlock.
//
// Read docs/safety-and-legal.md: this transmits on the bus, which is
// detectable, can void the warranty, can break local law and can lead to
// VIN-level bans. It is NOT self-driving; the driver stays responsible.
//
// Current state: the firmware builds, reads the bus, decodes the DAS gate and
// runs the DAS-gated decision logic, but it DOES NOT suppress any nag yet,
// because the 0x370 payload layout is not sourced (SysStatusTx refuses to build
// a frame). In this build it is a nag/bus DETECTOR plus a serial sniffer.

#include <Arduino.h>

#include "can/CanBus.h"
#include "config.h"
#include "nag/HandsOnState.h"
#include "nag/NagGate.h"
#include "nag/NagSnapshot.h"
#include "nag/OrganicTorque.h"
#include "nag/SysStatusTx.h"
#include "web/WebUi.h"

static CanBus can;
static otn::NagGate gate;
static otn::OrganicTorque torque;
static otn::SysStatusTx encoder;
static WebUi web;
static portMUX_TYPE stateLock = portMUX_INITIALIZER_UNLOCKED;

// Runtime pause switch: starts PAUSED so a freshly flashed device never
// transmits until someone turns it on from the web page. (With TX not compiled
// in or the layout unsourced, it cannot transmit regardless.)
static volatile bool runtimePaused = true;

// Observed-frame bookkeeping, read under stateLock for the web snapshot.
static uint32_t gateFrames = 0, lastGateMs = 0;
static uint32_t targetFrames = 0, lastTargetMs = 0;
static bool transmittingNow = false;

static bool txAllowed() {
#if OTN_TX_ENABLED && OTN_FRAME_SYSSTATUS_SOURCED
  return !runtimePaused;
#else
  return false;
#endif
}

static void canTask(void*) {
  CanFrame f;
  for (;;) {
    if (!can.read(f, 100)) continue;

#if OTN_SERIAL_SNIFFER
    Serial.printf("%10lu %03lX [%u]", (unsigned long)f.timestampMs, (unsigned long)f.id, f.dlc);
    for (uint8_t i = 0; i < f.dlc; i++) Serial.printf(" %02X", f.data[i]);
    Serial.println();
#endif

    if (f.id == OTN_ID_DAS_STATUS) {
      otn::HandsOnState s = otn::decodeHandsOn(f.data, f.dlc);
      portENTER_CRITICAL(&stateLock);
      gate.onGateFrame(s, f.timestampMs);
      gateFrames++;
      lastGateMs = f.timestampMs;
      portEXIT_CRITICAL(&stateLock);
    } else if (f.id == OTN_ID_EPAS_SYSSTATUS) {
      portENTER_CRITICAL(&stateLock);
      encoder.onSourceFrame(f.data, f.dlc);
      targetFrames++;
      lastTargetMs = f.timestampMs;
      portEXIT_CRITICAL(&stateLock);
    }

    // DAS-gated transmission. Every guard must pass; today build() returns false
    // (layout unsourced), so nothing is ever queued.
    bool sent = false;
    if (txAllowed()) {
      uint32_t now = millis();
      bool wantTx;
      otn::TxFrame out;
      portENTER_CRITICAL(&stateLock);
      wantTx = gate.shouldTransmit(now);
      bool built = wantTx && encoder.build(torque.update(now), out);
      portEXIT_CRITICAL(&stateLock);
      if (built) sent = can.transmit(out.id, out.data, out.dlc);
    }
    portENTER_CRITICAL(&stateLock);
    transmittingNow = sent;
    portEXIT_CRITICAL(&stateLock);
  }
}

static NagSnapshot buildSnapshot() {
  NagSnapshot s{};
  uint32_t now = millis();
  portENTER_CRITICAL(&stateLock);
  otn::HandsOnState hs = gate.lastState();
  s.gateSeen = gate.gateSeen();
  s.nagRequested = otn::nagIsRequested(hs);
  s.gateFrames = gateFrames;
  s.lastGateAgeMs = gateFrames ? (now - lastGateMs) : 0;
  s.targetSeen = targetFrames > 0;
  s.targetFrames = targetFrames;
  s.lastTargetAgeMs = targetFrames ? (now - lastTargetMs) : 0;
  s.transmittingNow = transmittingNow;
  s.can = can.stats();
  portEXIT_CRITICAL(&stateLock);

  s.handsOnState = otn::handsOnName(hs);
  s.txCompiledIn = (OTN_TX_ENABLED != 0);
  s.layoutSourced = (OTN_FRAME_SYSSTATUS_SOURCED != 0);
  s.runtimePaused = runtimePaused;
  s.lastFrameAgeMs = s.can.received ? (now - s.can.lastFrameMs) : 0;
  s.staleMs = OTN_STALE_MS;
  s.uptimeMs = now;
  return s;
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nOpenTeslaNagESP - TWAI normal mode (transmit-capable)");
  Serial.printf("[tx] compiled-in=%d layout-sourced=%d -> %s\n", OTN_TX_ENABLED,
                OTN_FRAME_SYSSTATUS_SOURCED,
                (OTN_TX_ENABLED && OTN_FRAME_SYSSTATUS_SOURCED)
                    ? "TX possible when unpaused and DAS asks"
                    : "TX DISABLED (detector/sniffer only)");

  if (!can.begin(OTN_CAN_TX_PIN, OTN_CAN_RX_PIN)) {
    Serial.println("[can] TWAI init failed");
  } else {
    Serial.printf("[can] normal mode @500k, TX=%d RX=%d\n", OTN_CAN_TX_PIN, OTN_CAN_RX_PIN);
    Serial.printf("[can] gate ID=0x%03X target ID=0x%03X\n", OTN_ID_DAS_STATUS,
                  OTN_ID_EPAS_SYSSTATUS);
    xTaskCreate(canTask, "can", 4096, nullptr, 6, nullptr);
  }

  web.begin(buildSnapshot, []() { runtimePaused = !runtimePaused; return !runtimePaused; });
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last > 5000) {
    last = millis();
    CanStats s = can.stats();
    Serial.printf("[can] rx=%lu tx=%lu txerr=%lu gate=%lu target=%lu paused=%d\n",
                  (unsigned long)s.received, (unsigned long)s.transmitted,
                  (unsigned long)s.txErrors, (unsigned long)gateFrames,
                  (unsigned long)targetFrames, runtimePaused ? 1 : 0);
  }
  delay(50);
}
