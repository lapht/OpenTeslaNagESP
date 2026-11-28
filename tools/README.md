# Tools

| Script | What it does |
|---|---|
| `can_log_summary.py` | Summarise a serial sniffer log: per-ID counts, period, last payload, and whether the gate (`0x399`/`0x39B`) and target (`0x370`) frames are present. Decodes nothing beyond that. |
| `pio_flash_layout.py` | PlatformIO extra script: `pio run -e <env> -t flashlayout` writes `flash_layout.json` describing the full image (bootloader + partitions + app + LittleFS) at offset 0. |
| `merge_bin.py` | Turn a `flash_layout.json` into one flashable image at `0x0` (needs `esptool`). |
| `make_manifest.py` | Write an ESP Web Tools `manifest.json` for the release images (browser flashing). |

Typical sniffer run:

```bash
pio device monitor | tee logs/capture.txt    # with -DOTN_SERIAL_SNIFFER=1
python3 tools/can_log_summary.py logs/capture.txt
```

Typical merged-image build:

```bash
pio run -e esp32dev && pio run -e esp32dev -t buildfs && pio run -e esp32dev -t flashlayout
python3 tools/merge_bin.py .pio/build/esp32dev/flash_layout.json dist/openteslanag-esp32dev.bin
```
