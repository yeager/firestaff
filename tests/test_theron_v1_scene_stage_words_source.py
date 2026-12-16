#!/usr/bin/env python3
"""Verify scene stage inputs and RNG code in authenticated private Track 02."""
import hashlib
import os
from pathlib import Path
import sys

REGIONS = {
    "JP": ("FIRESTAFF_THERON_TRACK02_JP_RAW",
        "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb", 0x81800, [
            (0x68, 0x41f0, "a901853f"),
            (0x68, 0x421d, "64da"),
            (0x6a, 0xcc00, "e6da"),
            (0x68, 0x4661, "adb9280aadb9282a694e493a8db9284dba2869c38dba2860"),
            (0x6c, 0xd52a, "2061461869dc9daf29a90569009db3292061461869dc9db729a90569009dbb29"),
        ]),
    "US": ("FIRESTAFF_THERON_TRACK02_RAW",
        "f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565", 0x82000, [
            (0x68, 0x41f3, "a901853f"),
            (0x68, 0x4220, "64da"),
            (0x6a, 0xcc13, "e6da"),
            (0x68, 0x4667, "adb9280aadb9282a694e493a8db9284dba2869c38dba2860"),
            (0x6c, 0xd52a, "2067461869dc9db029a90569009db4292067461869dc9db829a90569009dbc29"),
        ]),
}


def main():
    checked = 0
    for region, (env, digest, base, windows) in REGIONS.items():
        path = os.environ.get(env)
        if not path:
            print(f"SKIP {region}: private Track 02 not staged")
            continue
        raw = Path(path).read_bytes()
        if len(raw) % 2352 or hashlib.sha256(raw).hexdigest() != digest:
            raise ValueError(f"Unexpected {region} Track 02 identity")
        payload = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))
        for bank, address, code in windows:
            offset = base + (bank - 0x68) * 8192 + (address & 8191)
            expected = bytes.fromhex(code)
            if payload[offset:offset + len(expected)] != expected:
                raise ValueError(f"Unexpected {region} source at {address:04x}")
        checked += 1
        print(f"PASS: {region} scene stage inputs and RNG")
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
