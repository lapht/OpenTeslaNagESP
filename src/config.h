#pragma once
// Build-time configuration. Override via build_flags in platformio.ini.
//
// Read docs/safety-and-legal.md before changing any of the TX settings below.
// This firmware transmits on the CAN bus: that is detectable, can void the
// warranty, can break local law and can lead to VIN-level bans.

// ---------------------------------------------------------------------------
// CAN transceiver pins (ESP32 GPIO -> SN65HVD230 D/R, or an integrated CAN board)
// Defaults are placeholders: confirm against your own wiring (docs/wiring.md).
#ifndef OTN_CAN_TX_PIN
#define OTN_CAN_TX_PIN 5
#endif
#ifndef OTN_CAN_RX_PIN
#define OTN_CAN_RX_PIN 4
#endif

// ---------------------------------------------------------------------------
// Transmission master switch (the "kill switch").
//
// 0 (default) = the firmware NEVER transmits. The CAN controller still runs in
//   normal mode (it ACKs, as any bus node must), but no 0x370 frame is ever
//   queued. In this state the device is a nag *detector*, not a nag killer.
// 1 = transmission is compiled in and allowed, but still only happens when the
//   DAS gate requests hands-on AND the target frame layout is sourced
//   (OTN_FRAME_SYSSTATUS_SOURCED, see below). Set this yourself, on purpose.
//
// There is also a runtime switch exposed on the web page and /api/status that
// can pause TX without reflashing; it defaults to paused.
#ifndef OTN_TX_ENABLED
#define OTN_TX_ENABLED 0
#endif

// The byte/bit layout of the EPAS hands-on status frame (0x370 EPAS3P_sysStatus)
// is NOT present in any DBC we cite (see docs/can-mapping.md and issue tracker).
// Until a sourced, validated layout exists, the encoder refuses to build a frame
// and the firmware cannot suppress a nag. Do not set this to 1 with invented
// bit positions: that violates the project's "never invent CAN data" rule.
#ifndef OTN_FRAME_SYSSTATUS_SOURCED
#define OTN_FRAME_SYSSTATUS_SOURCED 0
#endif

// CAN IDs. Defaults are the best available references; both need validation.
//   Gate (RX): DAS_status. model3dbc calls it 0x399 (ID399, ChassisBus); the
//   flipper-tesla-fsd reference uses 0x39B on HW4. Confirm which ID/bus carries
//   the hands-on request on YOUR Party CAN before trusting it.
#ifndef OTN_ID_DAS_STATUS
#define OTN_ID_DAS_STATUS 0x399
#endif
//   Target (TX): EPAS hands-on status frame to echo. 0x370 per the
//   flipper-tesla-fsd README (concept reference only; not in model3dbc).
#ifndef OTN_ID_EPAS_SYSSTATUS
#define OTN_ID_EPAS_SYSSTATUS 0x370
#endif

// ---------------------------------------------------------------------------
// SoftAP settings.
// SSID: define OTN_AP_SSID to force a fixed name. By default the name is
// OTN_AP_SSID_BASE + "-XXXX" (last two bytes of the MAC), e.g. "OpenTeslaNag-3FA2".
#ifndef OTN_AP_SSID_BASE
#define OTN_AP_SSID_BASE "OpenTeslaNag"
#endif
// Password: fixed, so you can join from a phone without reading anything off a PC.
// The default is public (it is in this repo): set your own at build time, e.g.
//   build_flags = ${env.build_flags} '-DOTN_AP_PASSWORD="my-own-secret"'
#define OTN_AP_PASSWORD_DEFAULT "teslanag"
#ifndef OTN_AP_PASSWORD
#define OTN_AP_PASSWORD OTN_AP_PASSWORD_DEFAULT
#endif
// WiFi.softAP() silently fails with a shorter/longer passphrase: catch it at build time.
static_assert(sizeof(OTN_AP_PASSWORD) - 1 >= 8 && sizeof(OTN_AP_PASSWORD) - 1 <= 63,
              "OTN_AP_PASSWORD must be 8-63 characters (WPA2)");

// Friendly name for the web UI, in addition to http://192.168.4.1/.
#ifndef OTN_DNS_NAME
#define OTN_DNS_NAME "tesla.lan"
#endif
// mDNS host name (without ".local"): http://tesla.local/ on clients with mDNS.
#ifndef OTN_MDNS_NAME
#define OTN_MDNS_NAME "tesla"
#endif
// 1 = captive portal: DNS answers every name with the ESP's IP so phones open
// the page on their own. 0 = answer only OTN_DNS_NAME, no redirect.
#ifndef OTN_CAPTIVE_PORTAL
#define OTN_CAPTIVE_PORTAL 1
#endif

// ---------------------------------------------------------------------------
// Print every received frame to serial (sniffer mode, to find the Party CAN and
// verify that the gate/target IDs are present). Does not affect TX.
#ifndef OTN_SERIAL_SNIFFER
#define OTN_SERIAL_SNIFFER 0
#endif

// A value / frame is considered stale if not seen for this long (ms).
#ifndef OTN_STALE_MS
#define OTN_STALE_MS 3000
#endif
