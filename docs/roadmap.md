# Roadmap

Milestones mirror the GitHub milestones. Nothing is validated on a car yet.

## MVP v0.1
TWAI 500k normal mode on the Party CAN; serial sniffer + log summary to find the
bus; decode `DAS_status` gate; DAS-gated transmit decision; organic-torque
generator; **`0x370` echo encoder** (blocked on sourcing the layout); kill switch
+ runtime pause; status page. Validated on a real Model 3/Y (firmware stated).

## v0.2
Torque tuning; nag-level handling; live nag telemetry (WebSocket); effectiveness
measurement (nags suppressed vs passed through).

## v0.3
Automatic bus/pin detection; explicit warning when the car appears to use camera
monitoring (torque echo ineffective).

## v0.4
Deep sleep / 12 V management; config persistence.

## v1.0
Confirmed support across several Model 3/Y builds; complete hardware docs;
project site with the disclaimer prominent; browser flashing (ESP Web Tools).

## Future
Dedicated PCB.
