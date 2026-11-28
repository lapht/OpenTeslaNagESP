#!/usr/bin/env python3
"""Write an ESP Web Tools manifest for the merged release images.

    python3 tools/make_manifest.py <dir-with-bins> <version>

Expects openteslanag-esp32dev.bin and/or openteslanag-esp32c6.bin in <dir>;
writes <dir>/manifest.json. Each image is a full flash image at 0x0.
"""

import json
import os
import sys

BUILDS = [
    ("ESP32", "openteslanag-esp32dev.bin"),
    ("ESP32-C6", "openteslanag-esp32c6.bin"),
]


def main(argv):
    if len(argv) != 3:
        print(__doc__)
        return 2
    out_dir, version = argv[1], argv[2]
    builds = [
        {"chipFamily": chip, "parts": [{"path": name, "offset": 0}]}
        for chip, name in BUILDS
        if os.path.isfile(os.path.join(out_dir, name))
    ]
    if not builds:
        print("No firmware images found in %s" % out_dir)
        return 1
    manifest = {
        "name": "OpenTeslaNagESP",
        "version": version,
        "new_install_prompt_erase": True,
        "builds": builds,
    }
    out = os.path.join(out_dir, "manifest.json")
    with open(out, "w") as fh:
        json.dump(manifest, fh, indent=2)
    print("Wrote %s (%d build(s))" % (out, len(builds)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
