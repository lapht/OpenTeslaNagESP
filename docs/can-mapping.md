# CAN mapping

Bus: **Party CAN**, 500 kbit/s (to be confirmed on the target car — see
[wiring.md](wiring.md)), 11-bit IDs, little-endian (Intel, DBC `@1`).

**Rule:** every ID / start bit / length / scale / offset must cite its source
(DBC file + commit + `SG_` line, or repo + commit). If a layout is not sourced,
it is **not implemented** — we open an issue instead of guessing.

**Validation status** says whether this project has confirmed the value against a
reference on a real car. Nothing below is validated yet.

## The gate: `DAS_status` — hands-on request (RX, implemented)

Source: [joshwardell/model3dbc](https://github.com/joshwardell/model3dbc),
`Model3CAN.dbc`, commit `c56c113`.

```
BO_ 921 ID399DAS_status: 8 ChassisBus
 SG_ DAS_autopilotHandsOnState : 42|4@1+ (1,0) [0|15] ""
 SG_ DAS_statusCounter         : 52|4@1+ (1,0) [0|15] ""
 SG_ DAS_statusChecksum        : 56|8@1+ (1,0) [0|255] ""
VAL_ 921 DAS_autopilotHandsOnState
  0 NOT_REQD   1 REQD_DETECTED   2 REQD_NOT_DETECTED   3 REQD_VISUAL
  4 REQD_CHIME_1   5 REQD_CHIME_2   6 REQD_SLOWING   7 REQD_STRUCK_OUT
  8 SUSPENDED   9 REQD_ESCALATED_CHIME_1   10 REQD_ESCALATED_CHIME_2   15 SNA
```

Decoded in `src/nag/HandsOnState.h`; the transmit gate (`src/nag/NagGate.h`)
treats states 2,3,4,5,6,9,10 as "nag requested" and never transmits on
`DETECTED`, `STRUCK_OUT`, `SUSPENDED` or `SNA`.

To help identify the right ID/bus on a real car, `src/nag/GateObserver.h` also
watches **both** candidate IDs (`0x399` and `0x39B`) read-only and reports, on
`/api/status` and the status page, which one appears and what it decodes to. This
is diagnostic only; it does not drive transmission.

> **Two unconfirmed points (open issues, need a car):**
> 1. **ID / bus.** model3dbc places `DAS_status` at **`0x399` on the
>    ChassisBus**. The flipper-tesla-fsd reference reads **`0x39B`** for the nag
>    level on **HW4**, and this project assumes the gate is reachable on the
>    **Party CAN**. Which ID and which bus actually carry the hands-on request on
>    *your* car must be confirmed with the sniffer. The gate ID is configurable
>    (`OTN_ID_DAS_STATUS`, default `0x399`).
> 2. **Bit position** of `DAS_autopilotHandsOnState` across car firmware is not
>    car-validated.

## The target: `0x370 EPAS3P_sysStatus` — the echoed frame (TX, NOT sourced)

**This layout is not implemented, because it is not sourced.**

- `0x370 / EPAS3P_sysStatus` is **not present** in `Model3CAN.dbc` (commit
  `c56c113`) — the DBC this project cites. We checked: there is no `BO_ 880`.
- The only reference for it is
  [hypery11/flipper-tesla-fsd](https://github.com/hypery11/flipper-tesla-fsd),
  which is **GPL-3.0**. We use it for the concept and the ID only, and do **not**
  copy its code, so we cannot lift bit positions from it into this MIT project.

Because the position of the counter and torque fields is unknown, the encoder
`src/nag/SysStatusTx.h` **refuses to build a frame** and
`OTN_FRAME_SYSSTATUS_SOURCED` stays `0`. The DAS gate and the organic-torque
generator are implemented and tested; the encoding step is intentionally the one
missing link.

**To unblock it** (tracked issue): obtain the `0x370` layout from a DBC we can
cite under a compatible license, or reverse-engineer it from a labelled capture
on a real car, document the exact fields here with their source, add unit tests,
then set `OTN_FRAME_SYSSTATUS_SOURCED=1`. Do not fill in guessed bit positions.

## Not used

- `0x129 ID129SteeringAngle` (`SG_ SteeringAngle129 : 16|14@1+ (0.1,-819.2)`,
  model3dbc `c56c113`) — only relevant to a future "soft engage" feature, out of
  the nag-only scope.

## Adding a signal

1. Copy the `SG_` line from the DBC (with file + commit) into a comment next to
   the decoder.
2. Add a unit test with a synthetic payload.
3. Mark it **not validated** here until a
   [car validation report](https://github.com/lapht/OpenTeslaNagESP/issues/new?template=car_validation.yml)
   confirms it.
