# Getting started

## Build and flash

```bash
pip install platformio
git clone https://github.com/lapht/OpenTeslaNagESP.git
cd OpenTeslaNagESP
pio run -e esp32dev -t upload      # or -e esp32c6
pio run -e esp32dev -t uploadfs    # web page (LittleFS)
pio device monitor
```

## First connection

Join WiFi `OpenTeslaNag-XXXX` (default password `teslanag`) and open
`http://tesla.lan/` or `http://192.168.4.1/`. Most phones offer the page as a
"sign in to network" screen.

## Find the Party CAN first

Flash with the sniffer on and capture a log:

```bash
pio run -e esp32dev -t upload   # with -DOTN_SERIAL_SNIFFER=1 in build_flags
pio device monitor | tee logs/capture.txt
python3 tools/can_log_summary.py logs/capture.txt
```

Confirm the gate (`DAS_status`) and target (`0x370`) IDs appear. See
[wiring.md](wiring.md).

## Configuration

Override in `platformio.ini` `build_flags` (all default to a **safe, non-transmitting** state):

| Macro | Default | Meaning |
|---|---|---|
| `OTN_CAN_TX_PIN` / `OTN_CAN_RX_PIN` | 5 / 4 | transceiver pins |
| `OTN_TX_ENABLED` | `0` | build-time kill switch; `0` = never transmit |
| `OTN_FRAME_SYSSTATUS_SOURCED` | `0` | `1` only when a sourced `0x370` layout exists |
| `OTN_ID_DAS_STATUS` | `0x399` | gate frame ID (use `0x39B` for HW4 if that is what your car uses) |
| `OTN_ID_EPAS_SYSSTATUS` | `0x370` | target frame ID |
| `OTN_SERIAL_SNIFFER` | `0` | `1` = print every received frame |
| `OTN_AP_SSID_BASE` | `OpenTeslaNag` | SSID prefix (`-XXXX` MAC suffix added) |
| `OTN_AP_PASSWORD` | `teslanag` | SoftAP password (8-63 chars); set your own |
| `OTN_DNS_NAME` / `OTN_MDNS_NAME` | `tesla.lan` / `tesla` | friendly URL / mDNS |
| `OTN_CAPTIVE_PORTAL` | `1` | phones auto-open the page |
| `OTN_STALE_MS` | `3000` | frame considered stale after this |

Example — your own password and the HW4 gate ID:

```ini
build_flags = ${env.build_flags} '-DOTN_AP_PASSWORD="my-own-secret"' -DOTN_ID_DAS_STATUS=0x39B
```

## Enabling transmission

You cannot, yet: `OTN_FRAME_SYSSTATUS_SOURCED` stays `0` until the `0x370`
layout is sourced and validated (see [can-mapping.md](can-mapping.md)). Even
then, you must also set `OTN_TX_ENABLED=1` and unpause from the web page, and
you must understand the risks in [safety-and-legal.md](safety-and-legal.md).
