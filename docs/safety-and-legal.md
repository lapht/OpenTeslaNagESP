# Safety and legal

Read this before building, flashing or connecting the device. This project is
the opposite of its read-only sibling: it **transmits on the CAN bus**, so none
of the "undetectable / zero-risk" reasoning applies.

## 1. It is not self-driving

Suppressing the nag removes a **warning**, not the need to drive. Autopilot and
FSD (Supervised) remain driver-assist systems: you are driving. Keep your eyes
on the road and your hands ready on the wheel at all times. The steering nag
exists as a driver-attention safeguard — **defeating it increases risk**, and
you remain fully responsible for the vehicle, legally and practically.

## 2. It is detectable

The firmware runs the TWAI controller in **normal mode** because it must
transmit. A normal-mode node also sends ACK bits for every valid frame it
receives — that is required to sit on a CAN bus and **cannot be turned off while
still transmitting**. The kill switch (`OTN_TX_ENABLED`, and the runtime pause)
stops *this firmware's own* `0x370` frames; it does not make the device
invisible. **There is no silent way to transmit on a CAN bus.**

## 3. Legal

In many jurisdictions, disabling or circumventing driver-monitoring systems, or
modifying a vehicle's systems, is prohibited and can invalidate the vehicle's
type approval/registration. Whether you may use this is **entirely your
responsibility**. We make no claim that it is legal where you are.

## 4. Warranty and bans

- Transmitting on the bus can **void your warranty**.
- Tesla has issued **VIN-level bans** (server-side) for CAN-bus tampering. The
  public reports (see flipper-tesla-fsd issue #18) are mostly tied to **FSD
  unlock**, not nag-only use, and the maintainer there says there is **no
  confirmed ban for nag-only** — but also that "no reported case ≠ safe". A
  VIN-level ban can persist across a change of ownership. **We never promise
  this is safe from detection or bans.**

## 5. It may not work

- **Cabin-camera monitoring (2021+).** Tesla shifted driver monitoring from
  steering torque toward the **cabin camera** (gaze/eyes). A torque echo over
  CAN does **not** defeat camera monitoring. On such cars this does little or
  nothing.
- **Firmware 2026.14.x preflight.** Newer firmware blocks Autopilot/TACC
  engagement if it detects active CAN injection. There is an unconfirmed
  possibility of active tamper detection while driving.
- **Wrong bus = failure.** `0x370` is on the **Party CAN**, not the Vehicle CAN.
  OBD-II may go silent in Drive on some builds, and injecting on the **Chassis
  CAN** can trip the 2026.14.x preflight. See [wiring](wiring.md).

## 6. Electrical

- Use a 3.3 V transceiver (SN65HVD230) or match logic levels to the ESP32.
- Do not short CAN-H/CAN-L to 12 V or ground.
- The diagnostic/Party CAN tap can keep the car awake. **Unplug the device after
  use** to avoid draining the 12 V battery (deep-sleep is planned, v0.4).
- Do not leave a bare dev board loose in the car: use an enclosure.

## 7. Data accuracy and privacy

- Signal definitions come from community reverse engineering, are **not** an
  official Tesla source, and may be wrong or change with car software. In
  particular the `0x370` layout is **not yet sourced** (see
  [can-mapping.md](can-mapping.md)).
- The firmware does not connect to the internet; data stays on the device's
  access point. The CAN bus can carry identifying data (such as the VIN):
  **remove it before sharing any log.**

## 8. Trademarks and warranty of the software

Independent open-source project, not affiliated with, endorsed or sponsored by
Tesla, Inc. Tesla, Model 3, Model Y, Model S and Model X are trademarks of
Tesla, Inc. The software is provided "as is", without warranty of any kind (see
[LICENSE](../LICENSE)).
