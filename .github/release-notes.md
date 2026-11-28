> **⚠️ This firmware transmits on the CAN bus.** It is **not** self-driving, it
> is **detectable by Tesla**, it can **void your warranty**, it can **break local
> law**, and it has been associated with **VIN-level bans**. It may not work on
> cabin-camera cars (2021+) or beyond firmware 2026.14.x. The driver stays fully
> responsible. Read the project's safety-and-legal doc before flashing.
>
> **Pre-releases** (`-alpha`, `-beta`) are for bench testing and early testers.
> Nothing is validated on a car, and this build may not suppress a nag at all
> (the `0x370` layout is unsourced). Check the README for current status.

## Files

| File | Board |
|---|---|
| `openteslanag-esp32dev.bin` | ESP32 classic (DevKitC / WROOM-32) |
| `openteslanag-esp32c6.bin` | ESP32-C6 DevKitC-1 |
| `SHA256SUMS.txt` | checksums |

Each `.bin` is a complete image (bootloader, partition table, firmware, web page)
to flash at offset `0x0`.

## Flash

```bash
sha256sum -c SHA256SUMS.txt --ignore-missing
pip install esptool
# ESP32 classic
esptool.py --chip esp32 --baud 460800 write_flash 0x0 openteslanag-esp32dev.bin
# ESP32-C6
esptool.py --chip esp32c6 --baud 460800 write_flash 0x0 openteslanag-esp32c6.bin
```

Add `--port /dev/ttyUSB0` (Linux), `/dev/cu.usbserial-*` (macOS) or `COM3`
(Windows) if esptool does not find the board. Then join the WiFi
`OpenTeslaNag-XXXX` with password `teslanag`. That default is public: build from
source with `OTN_AP_PASSWORD` to use your own.

A freshly flashed device does **not** transmit (kill switch off, encoder gated):
it is a detector until you deliberately enable transmission.

Changes: see [CHANGELOG.md](https://github.com/lapht/OpenTeslaNagESP/blob/main/CHANGELOG.md).
