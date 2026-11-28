# Roadmap

Milestones mirror the GitHub [milestones](https://github.com/lapht/OpenTeslaNagESP/milestones).
Nothing is validated on a car yet.

## MVP v0.1 — suppress the nag, and ship it
TWAI 500k normal mode on the Party CAN; serial sniffer + log summary to find the
bus; decode `DAS_status` gate; DAS-gated transmit decision; organic-torque
generator; **`0x370` echo encoder** (blocked on sourcing the layout); kill switch
+ runtime pause; status page. Plus the public release path: the project site and
**browser flashing** (ESP Web Tools). Validated on a real Model 3/Y (firmware
stated).

Released via **pre-releases** first, like
[OpenTeslaBatteryESP](https://github.com/lapht/OpenTeslaBatteryESP): `-alpha` /
`-beta` draft releases for bench and early testers (the nag suppression is not
car-validated yet), promoted to a normal release once a validation report backs
it. A pre-release tag (e.g. `v0.1.0-alpha.1`) becomes a GitHub pre-release
automatically.

## v0.2
Torque tuning; nag-level handling; live nag telemetry (WebSocket); effectiveness
measurement (nags suppressed vs passed through).

## v0.3
Automatic bus/pin detection; explicit warning when the car appears to use camera
monitoring (torque echo ineffective).

## v1.0 — stable
Deep sleep / 12 V management; config persistence; confirmed support across
several Model 3/Y builds. The first non-pre-release.

## Future
Dedicated PCB.
