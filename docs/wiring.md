# Wiring

> ⚠️ The **wrong bus is the number-one reason this fails.** The `0x370` frame is
> on the **Party CAN**, not the Vehicle CAN. Confirm before you trust anything.

## Pins (default, override in `platformio.ini`)

| ESP32 GPIO | SN65HVD230 | |
|---|---|---|
| `OTN_CAN_TX_PIN` (default 5) | D (TXD) | |
| `OTN_CAN_RX_PIN` (default 4) | R (RXD) | |
| 3V3 | VCC | 3.3 V only |
| GND | GND | common ground with the car |
| | CANH / CANL | to Party CAN H / L |

![wiring](img/wiring.svg)

## Finding the Party CAN

- Typical tap: **X179 pin 2/3** on Model 3/Y. The pin→bus map **varies by
  harness** — verify in **Service Mode → CAN Port**.
- **OBD-II** exposes the Party CAN on some builds, but it can go **silent in
  Drive** on others.
- **Do not** tap the **Chassis CAN**: injecting there can trip the firmware
  2026.14.x preflight.
- **Bitrate** is 500 kbit/s on Model 3/Y buses, but **confirm** it on your Party
  CAN before trusting decodes.

## Confirm with the sniffer

Build with `-DOTN_SERIAL_SNIFFER=1`, capture the serial output, and run
`tools/can_log_summary.py` on it. You want to see the gate frame
(`0x399`/`0x39B` `DAS_status`) and ideally the target (`0x370`) in the list. If
you see neither, you are probably on the wrong bus.
