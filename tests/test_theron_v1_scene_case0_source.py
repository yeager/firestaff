#!/usr/bin/env python3
"""Verify the JP and US case 0 rectangle command."""
import hashlib
import os
from pathlib import Path
import sys

REGIONS = {
    "JP": ("d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb",
           0x8262c, "858a868b8a1869038507a901200545a48ad00a20a848000000481d8035"),
    "US": ("f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565",
           0x82e31, "858a868b8a1869038507a901200b45a48ad00a20ae48000000481d8035"),
}


def main():
    checked = 0
    for region, (digest, offset, code) in REGIONS.items():
        variable = "FIRESTAFF_THERON_TRACK02_JP_RAW" if region == "JP" else "FIRESTAFF_THERON_TRACK02_RAW"
        path = os.environ.get(variable)
        if not path:
            print(f"SKIP {region}: private Track 02 is not staged")
            continue
        raw = Path(path).read_bytes()
        if len(raw) % 2352 or hashlib.sha256(raw).hexdigest() != digest:
            raise ValueError(f"Unexpected {region} Track 02 identity")
        payload = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))
        expected = bytes.fromhex(code)
        if payload[offset:offset + len(expected)] != expected:
            raise ValueError(f"Unexpected {region} case 0 source")
        checked += 1
        print(f"PASS: {region} case 0 source")
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
