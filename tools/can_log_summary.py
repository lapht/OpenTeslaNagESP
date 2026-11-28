#!/usr/bin/env python3
"""Summarise a serial CAN sniffer log to find the Party CAN and the nag frames.

Capture the serial output with OTN_SERIAL_SNIFFER=1 (one frame per line:
"<ms> <ID hex> [<dlc>] <bytes...>") and pipe or pass the file:

    pio device monitor | tee logs/capture.txt
    python3 tools/can_log_summary.py logs/capture.txt

It prints, per CAN ID: frame count, average period, DLC and the last payload,
and flags the gate (0x399/0x39B DAS_status) and target (0x370 EPAS3P_sysStatus)
IDs so you can confirm they are present on the bus you tapped. It decodes
nothing beyond that: byte layouts are not invented here (see docs/can-mapping.md).
"""

import re
import sys
from collections import defaultdict

LINE = re.compile(r"^\s*(\d+)\s+([0-9A-Fa-f]{1,3})\s+\[(\d)\]\s*(.*)$")

# IDs of interest. The gate ID/bus and the HW4 variant are unconfirmed.
GATE_IDS = {0x399: "DAS_status (model3dbc, ChassisBus)",
            0x39B: "DAS_status (flipper-tesla-fsd, HW4)"}
TARGET_IDS = {0x370: "EPAS3P_sysStatus (flipper-tesla-fsd; NOT in model3dbc)"}


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    counts = defaultdict(int)
    first_ms, last_ms, last_payload, dlc = {}, {}, {}, {}
    with open(argv[1]) as fh:
        for line in fh:
            m = LINE.match(line)
            if not m:
                continue
            ms, cid, d, payload = int(m.group(1)), int(m.group(2), 16), int(m.group(3)), m.group(4).strip()
            counts[cid] += 1
            first_ms.setdefault(cid, ms)
            last_ms[cid] = ms
            last_payload[cid] = payload
            dlc[cid] = d

    if not counts:
        print("No frames parsed. Expected lines like: 12345 370 [8] 11 22 33 ...")
        return 1

    print("%-6s %7s %9s %4s  %s" % ("ID", "count", "period", "dlc", "last payload"))
    for cid in sorted(counts):
        n = counts[cid]
        span = last_ms[cid] - first_ms[cid]
        period = ("%.1fms" % (span / (n - 1))) if n > 1 and span else "-"
        print("0x%03X %7d %9s %4d  %s" % (cid, n, period, dlc[cid], last_payload[cid]))

    print()
    for cid, name in {**GATE_IDS, **TARGET_IDS}.items():
        tag = "GATE" if cid in GATE_IDS else "TARGET"
        print("[%s] 0x%03X %s: %s" % (tag, cid, "PRESENT" if cid in counts else "absent", name))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
