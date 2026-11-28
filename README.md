# OpenTeslaNagESP

**Suppress the Tesla Autopilot steering-wheel nag with a cheap ESP32.** Nag only — no FSD unlock. Open source, honest about every risk.

🌐 **Project site:** **https://lapht.github.io/OpenTeslaNagESP/** — overview, wiring and (from the first release) one-click browser flashing.

[![build](https://github.com/lapht/OpenTeslaNagESP/actions/workflows/build.yml/badge.svg)](https://github.com/lapht/OpenTeslaNagESP/actions/workflows/build.yml)
[![Website](https://img.shields.io/badge/website-lapht.github.io-1f6feb.svg)](https://lapht.github.io/OpenTeslaNagESP/)
[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)
[![Status: not validated on a car](https://img.shields.io/badge/status-not%20validated%20on%20a%20car-orange.svg)](docs/validation.md)
[![Scope: nag only](https://img.shields.io/badge/scope-nag%20only-blue.svg)](docs/how-the-nag-works.md)

> ## ⚠️ Read this first
> This firmware **transmits on the CAN bus**. Unlike the read-only
> [OpenTeslaBatteryESP](https://github.com/lapht/OpenTeslaBatteryESP), it is **not**
> undetectable and **not** risk-free.
>
> - **It is not self-driving.** Suppressing the nag removes a warning, not the need to pay attention. **Keep your eyes on the road and your hands ready at all times.** The nag exists as a driver-attention safeguard; defeating it increases risk.
> - **It is detectable by Tesla** (you are transmitting), **can void your warranty**, **can break local law** (defeating driver-monitoring or modifying vehicle systems is illegal in many places), and has been associated with **VIN-level bans** (server-side, documented mostly for FSD unlock; no confirmed case for nag-only, but no guarantee).
> - **It may simply not work.** Cars from ~2021 monitor the driver with a **cabin camera** that a CAN torque echo does **not** defeat, and firmware **2026.14.x** adds a preflight that blocks Autopilot if it detects active CAN injection.
>
> Full detail: [docs/safety-and-legal.md](docs/safety-and-legal.md). Use at your own risk.

## Status

**Early development — nothing is validated on a car, and the firmware cannot suppress a nag yet.**

The byte layout of the frame it would need to echo (`0x370 EPAS3P_sysStatus`) is **not in any DBC we cite**, so the encoder deliberately refuses to build a frame (see [the "never invent CAN data" rule](CLAUDE.md)). In this build the device is a **nag/bus detector and serial sniffer**: it finds the Party CAN, confirms the gate and target frames are present, and runs the DAS-gated decision logic — everything except the one unsourced step. See the [open milestones](https://github.com/lapht/OpenTeslaNagESP/milestones).

## What it does (and will do)

The firmware taps a Model 3/Y **Party CAN** bus, reads the `DAS_status` frame to know when Autopilot is asking for hands-on torque, and — only in that window — echoes a modified `EPAS3P_sysStatus` (`0x370`) frame with the counter incremented and a small, varying ("organic") torque, so the Autosteer nag logic stays satisfied. When the car is not asking, it sends nothing.

| | Status |
|---|---|
| TWAI **normal mode** at 500 kbit/s (transmit-capable) | implemented |
| Serial CAN sniffer + log summary tool to find the Party CAN | implemented |
| Decode `DAS_status` hands-on request (the nag gate) | implemented, untested on car |
| DAS-gated transmit decision (only while the nag is requested) | implemented + unit-tested |
| "Organic" torque generator (bounded random walk) | implemented + unit-tested |
| `0x370` echo frame encoder | **blocked: layout not sourced** ([issue](https://github.com/lapht/OpenTeslaNagESP/issues)) |
| Build-time kill switch + runtime pause (default off) | implemented |
| WiFi SoftAP + mobile status page + `/api/status` JSON | implemented |
| [Project site](https://lapht.github.io/OpenTeslaNagESP/) + browser flashing (ESP Web Tools) | site live; one-click flashing activates with the first release |
| Automatic bus/pin detection; camera-monitoring warning | planned (v0.3) |
| Deep sleep / 12 V management | planned (v1.0) |

## How it works

```
Party CAN (e.g. X179 2/3) ──► SN65HVD230 ──► ESP32 TWAI (normal mode, 500k)
                                                   │
                      read DAS_status → is the car asking for hands-on? (DAS-gated)
                                                   │
          only if yes: echo 0x370 with counter+1 and an "organic" torque (encoder gated)
                                                   │
                      WiFi SoftAP ──► async web server ──► status page on your phone
                                      (nag state, TX count, big OFF switch, disclaimer)
```

Details: [docs/how-the-nag-works.md](docs/how-the-nag-works.md) and [docs/architecture.md](docs/architecture.md).

## Hardware

- ESP32 DevKitC (classic) or ESP32-C6 DevKitC-1
- **SN65HVD230** CAN transceiver (3.3 V) — must be able to **transmit**; some ESP32 "CAN" boards integrate one. MCP2515 (SPI) is a documented alternative.
- A tap onto the **Party CAN** (typically X179 pin 2/3 — **verify in Service Mode → CAN Port**, it varies by harness). The frame is **not** on the Vehicle CAN.
- 12 V → 5 V supply or USB power bank

See [docs/hardware.md](docs/hardware.md) and [docs/wiring.md](docs/wiring.md). The wrong bus is the number-one reason this fails.

## Quick start

```bash
pip install platformio
git clone https://github.com/lapht/OpenTeslaNagESP.git
cd OpenTeslaNagESP
pio run -e esp32dev -t upload      # firmware
pio run -e esp32dev -t uploadfs    # web page (LittleFS)
pio device monitor                 # watch it find the bus
```

Join WiFi `OpenTeslaNag-XXXX` (default password `teslanag`, set your own with `OTN_AP_PASSWORD`) and open **`http://tesla.lan/`** (or `http://192.168.4.1/`). To run the serial sniffer, build with `-DOTN_SERIAL_SNIFFER=1` and pipe the monitor through `tools/can_log_summary.py`.

Full guide: [docs/getting-started.md](docs/getting-started.md).

## Documentation

- [How the nag works](docs/how-the-nag-works.md): the gate, the echo, why it may not work
- [Safety and legal](docs/safety-and-legal.md): **read before using**
- [CAN mapping](docs/can-mapping.md): every signal and its source (and what is unsourced)
- [Architecture](docs/architecture.md): firmware design and HTTP API
- [Hardware](docs/hardware.md) · [Wiring](docs/wiring.md) · [Getting started](docs/getting-started.md)
- [Validation](docs/validation.md): how claims get proven on real cars
- [Roadmap](docs/roadmap.md) · [Promotion plan](docs/promotion.md)

## Scope: nag only

This firmware transmits exactly one frame ID (`0x370`), only when the car asks for hands-on. No FSD unlock, no track mode, no boost, no other injection — on purpose. The more you inject, the more detectable and risky you are. Pull requests that widen the scope will be declined. See [CONTRIBUTING.md](CONTRIBUTING.md).

## Help wanted

Have a Model 3/Y and a CAN tap? The most useful thing right now is a [car validation report](https://github.com/lapht/OpenTeslaNagESP/issues/new?template=car_validation.yml): which bus carried the frames, whether `0x370`/`DAS_status` are present, and (once an encoder exists) whether the nag was actually suppressed. Sourcing the `0x370` layout from a validated capture is the key blocker.

## Credits

- [hypery11/flipper-tesla-fsd](https://github.com/hypery11/flipper-tesla-fsd) (**GPL-3.0**): concept and frame IDs for the nag mechanism. Referenced, **not** copied.
- [joshwardell/model3dbc](https://github.com/joshwardell/model3dbc): DBC signal definitions (the `DAS_status` gate).
- [commaai/opendbc](https://github.com/commaai/opendbc), [onyx-m2/onyx-m2-dbc](https://github.com/onyx-m2/onyx-m2-dbc): cross-check DBCs.

## Disclaimer

Independent project, not affiliated with or endorsed by Tesla, Inc. Tesla, Model 3, Model Y are trademarks of Tesla, Inc. Signal definitions come from community reverse engineering, not official Tesla documentation. See [docs/safety-and-legal.md](docs/safety-and-legal.md).

## License

[MIT](LICENSE). The GPL-3.0 reference projects are concept references only; their code is not included.
