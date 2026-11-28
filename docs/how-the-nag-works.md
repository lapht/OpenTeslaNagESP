# How the nag works (and how this suppresses it)

## The nag

When Autosteer is engaged, the car periodically asks the driver to show they are
holding the wheel: first a visual "Apply light force to the steering wheel"
prompt, then chimes, then slowing and eventually a lock-out ("struck out") for
the rest of the drive. On older cars this check is based on **steering torque**
measured by the EPAS (electric power-assisted steering). On newer cars it is
increasingly based on the **cabin camera** instead.

The car broadcasts where it is in that escalation in the **`DAS_status`** frame,
via the `DAS_autopilotHandsOnState` field (see [can-mapping.md](can-mapping.md)).

## The idea

The EPAS reports hands-on status / torque in a frame
(`EPAS3P_sysStatus`, ID `0x370`) that the Autosteer logic consumes. If a device
on the bus **echoes** that frame with the message counter advanced and a
plausible, slightly varying torque, the Autosteer logic can be kept "satisfied"
so the nag does not escalate. This is the mechanism documented by the
[flipper-tesla-fsd](https://github.com/hypery11/flipper-tesla-fsd) project
(GPL-3.0; concept reference only).

## What this firmware does

1. **Read the gate.** It decodes `DAS_status` to know, frame by frame, whether
   the car is currently asking for hands-on torque (`src/nag/HandsOnState.h`).
2. **Gate the transmission.** It only transmits while the nag is actually being
   requested, with a short hold to avoid flapping, and it stops if it loses
   sight of the gate frame or if Autopilot is locked out/suspended
   (`src/nag/NagGate.h`). When the car is not asking, the firmware sends nothing
   — no idle traffic.
3. **Make the torque "organic".** A constant torque value is an obvious
   artefact, so the echoed torque is a bounded random walk (±1.8 Nm) with
   occasional impulses (`src/nag/OrganicTorque.h`). This makes the value *vary*;
   it does **not** make the device undetectable.
4. **Echo the frame.** It takes the last genuine `0x370` frame, increments the
   counter and applies the organic torque, and transmits the result
   (`src/nag/SysStatusTx.h`).

Steps 1–3 are implemented and unit-tested. **Step 4 is deliberately blocked:**
the byte layout of `0x370` is not sourced from any DBC we can cite, so the
encoder refuses to build a frame (see
[can-mapping.md](can-mapping.md#the-target-0x370-epas3p_sysstatus--the-echoed-frame-tx-not-sourced)).
Until that is resolved, the device reads and gates but does not suppress.

## Why it may not work on your car

- **Cabin-camera monitoring (2021+):** a torque echo does not satisfy a camera
  that watches your eyes.
- **Preflight on firmware 2026.14.x:** Autopilot may refuse to engage at all if
  it detects active injection.
- **Wrong bus:** `0x370` lives on the Party CAN; tapping the wrong bus means the
  frame never arrives (and injecting on the Chassis CAN can trip the preflight).

See [safety-and-legal.md](safety-and-legal.md) for the full risk picture.
