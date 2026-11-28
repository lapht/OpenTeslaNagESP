# CLAUDE.md

Instructions for Claude (and other AI agents) working in this repository. Humans: see [CONTRIBUTING.md](CONTRIBUTING.md), the rules are the same.

## What this is

ESP32 firmware (Arduino-ESP32 3.x on PlatformIO, pioarduino platform) that suppresses the Tesla Model 3/Y Autopilot steering-wheel **nag** by echoing the EPAS hands-on status frame (`0x370`) on the **Party CAN** bus, **only** while the DAS is asking for hands-on torque. **Nag only — no FSD unlock, no other injection.** Targets: `esp32dev` (primary) and `esp32c6` (secondary). Docs, code comments, issues and PRs are in **English**.

This project **transmits on the CAN bus**. It is the opposite of its read-only sibling [OpenTeslaBatteryESP](https://github.com/lapht/OpenTeslaBatteryESP): the "undetectable / zero-risk / listen-only" philosophy does **not** apply here and must never be repeated. See the disclaimer below and in every user-facing surface.

## Hard rules (non-negotiable, whoever asks)

1. **Scope is only the steering nag.** No FSD/region unlock, no track mode, no boost, no other "unlocks" or extra frames. The only ID this firmware may transmit is the EPAS hands-on status frame (`OTN_ID_EPAS_SYSSTATUS`, `0x370`). More injected frames = more detectable = more risk. Reject PRs that widen the scope.
2. **Transmission is minimal and DAS-gated.** TWAI runs in normal mode (required to transmit), but a frame is queued **only when** the DAS actually requests hands-on (`NagGate`), and **nothing** extra is sent when the nag is satisfied. A build-time kill switch (`OTN_TX_ENABLED`, default 0) and a runtime pause (default paused) must both stay.
3. **Never invent CAN data.** Every ID / start bit / length / scale / offset must cite its source (DBC file + commit + the exact `SG_` line, or repo + commit) in a comment next to the decoder. If the source is unclear, **open an issue instead of guessing.** In particular, `0x370 EPAS3P_sysStatus` is **not** in the cited DBC: its byte layout is unsourced, so `SysStatusTx::build()` refuses to produce a frame and `OTN_FRAME_SYSSTATUS_SOURCED` stays 0 until a real source exists. Do not fill in guessed bit positions.
4. **Be honest about validation.** Nothing is validated on a car until a report says so (`docs/validation.md`). New signals are marked "not validated" in `docs/can-mapping.md`, README and site. Example values are labelled demo/synthetic. Never claim the device suppresses a nag, or is "safe" from detection/bans, until a report proves the specific claim.
5. **The disclaimer is mandatory and never watered down.** In README, firmware banner, site and `data/index.html`: not self-driving (driver stays responsible); CAN TX is detectable, can void warranty, can break local law, can cause VIN-level bans; may not work on camera-monitored cars (2021+) or beyond firmware 2026.14.x (injection preflight). Never remove or soften it.
6. **WiFi password is fixed** (`OTN_AP_PASSWORD`, default `teslanag`, overridable in `build_flags`, length checked by `static_assert`). Join from a phone alone: no random/per-device/serial-only passwords. SSID gets a MAC suffix (`OpenTeslaNag-XXXX`).
7. **No secrets in the repo** (tokens, keys, real VINs, raw logs with identifying data).
8. **License is MIT.** The reference implementation [flipper-tesla-fsd](https://github.com/hypery11/flipper-tesla-fsd) is **GPL-3.0**: use it as a concept/ID reference only, **never copy its code**. CAN mappings are facts and are cited from their source; code is not copied.

## Keep docs and site in sync (required)

Every change that affects behaviour, configuration, hardware, API or user-visible output must update, **in the same PR**, everything that describes it:

| If you change… | Update |
|---|---|
| Firmware behaviour, serial output, web page | `README.md` (features/status), `docs/how-the-nag-works.md`, `docs/architecture.md`, `site/index.html` if mentioned |
| A `config.h` macro / build flag | `docs/getting-started.md` configuration table, comment in `src/config.h` |
| `/api/status` or `/api/toggle` JSON | `docs/architecture.md` (HTTP API), `data/index.html` |
| A CAN signal, gate logic or the encoder | `docs/can-mapping.md`, `docs/how-the-nag-works.md`, unit tests |
| Wiring, parts, pinout, which bus | `docs/wiring.md`, `docs/hardware.md`, `docs/img/wiring.svg`, site |
| WiFi name/password, kill switch, security model | `README.md`, `docs/getting-started.md`, `SECURITY.md`, `.github/release-notes.md`, site |
| The disclaimer / risks | `README.md`, `docs/safety-and-legal.md`, firmware banner, `data/index.html`, site — **and keep them identical in substance** |
| Release / flashing / CI artifacts | `.github/release-notes.md`, `docs/getting-started.md`, `tools/README.md`, site |
| Milestones / scope | `docs/roadmap.md` |
| Anything user-visible | `CHANGELOG.md` under `[Unreleased]` |

If nothing needs updating, say so in the PR ("Docs: no user-visible change").

## Build and test

```bash
pio test -e native        # host unit tests (Unity), no hardware
pio run -e esp32dev       # firmware, classic ESP32
pio run -e esp32c6        # firmware, ESP32-C6
pio run -e esp32dev -t buildfs                 # LittleFS image from data/
pio run -e esp32dev -t flashlayout             # flash_layout.json (tools/pio_flash_layout.py)
python3 tools/merge_bin.py .pio/build/esp32dev/flash_layout.json dist/openteslanag-esp32dev.bin
```

- Keep nag logic pure and testable on the host: `src/nag/` (except nothing there needs Arduino) and `src/net/ApCredentialsFormat.h` have no Arduino/ESP-IDF headers. Hardware glue lives in `src/can/CanBus.cpp`, `src/net/ApCredentials.cpp`, `src/web/`.
- Every new pure function gets a test in `test/test_<name>/test_main.cpp`. Test payloads are synthetic: never present them as real car data.
- If PlatformIO cannot reach its registry (e.g. a sandbox), compile the native tests directly with g++ + Unity and rely on CI for the firmware builds. Say which checks ran locally and which only in CI.
- Web page changes: check them in a headless browser at phone width (390 px) with a mocked `/api/status`, including the "detector only", "nag requested" and "unreachable" states. No horizontal scroll.

## Workflow

- One issue per PR, small and focused. Branch from the latest `main`; reference the issue (`Closes #N`, or `Refs #N` when part of it needs a real car).
- Fill in `.github/pull_request_template.md`. Tick only what you actually ran.
- CI (`.github/workflows/build.yml`: native tests + both firmware builds + merged images) must be green before merge. The maintainer allows Claude to merge its own PRs once CI is green. This repository is **squash-only** (merge commits are disabled in the settings), so merge with squash. Fix red CI at the root cause; never skip or disable a test.
- Issues that need a real car or hardware (bench test, validation, measurements, sourcing the `0x370` layout on a car) cannot be closed from code alone: implement what you can, comment what is left, keep the issue open.
- Releases: pushing a `v*` tag, or running the `build` workflow manually on `main` with a `tag` input, makes CI create a **draft** release with merged images and `SHA256SUMS.txt`. Cloud sessions cannot push tags (403): use the manual run. Only the maintainer publishes it.
- GitHub Actions are pinned by commit SHA with the version in a comment; workflows default to `contents: read` and grant more only per job.

## Layout

```
src/can/      TWAI normal-mode bus (read + guarded transmit)
src/nag/      pure, tested: signal decode, DAS gate, organic torque, 0x370 encoder (gated)
src/net/      SoftAP name and password
src/web/      async web server, DNS captive portal, mDNS, /api/status, /api/toggle
data/         web page served from LittleFS
site/         public project site (GitHub Pages)
test/         host unit tests
tools/        CAN log summary, flash layout, merge_bin, ESP Web Tools manifest
docs/         user and developer documentation
```
