# Changelog

All notable changes are documented here. The format is based on
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/); this project will use
[Semantic Versioning](https://semver.org/) from its first release.

## [Unreleased]

### Added
- Initial PlatformIO scaffold (Arduino-ESP32 3.x / pioarduino), targets
  `esp32dev` and `esp32c6`, host `native` test env.
- TWAI **normal-mode** CAN layer with read and guarded transmit (`src/can`).
- Nag logic, pure and unit-tested (`src/nag`): little-endian signal extraction,
  `DAS_status` hands-on decode, DAS-gated transmit decision, bounded
  organic-torque generator, and a `0x370` echo encoder that **refuses to build a
  frame until the layout is sourced**.
- Build-time kill switch (`OTN_TX_ENABLED`, default off) and runtime pause
  (default paused); a freshly flashed device never transmits.
- Serial CAN sniffer and `tools/can_log_summary.py` to find the Party CAN and
  confirm the gate/target frames.
- WiFi SoftAP, status web page, `/api/status` and `/api/toggle`.
- Read-only gate-candidate diagnostic (`src/nag/GateObserver.h`): watches both
  candidate `DAS_status` IDs (`0x399` DBC-cited and `0x39B` unverified HW4) and
  reports which appears on the tapped bus and what it decodes to, on
  `/api/status` and the status page — to help identify the right gate ID/bus on a
  real car. Diagnostic only; does not drive transmission.
- GitHub Actions CI (native tests + esp32dev/esp32c6 builds + merged images),
  Pages workflow, issue/PR templates, full docs and the project site.

### Notes
- **Nothing is validated on a car**, and the firmware **cannot suppress a nag
  yet**: the `0x370 EPAS3P_sysStatus` byte layout is not present in the cited DBC
  and is not sourced. See `docs/can-mapping.md`.
