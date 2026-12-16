#!/usr/bin/env python3
"""Verify the JP and US scene dispatch prefix from authenticated Track 02."""
import hashlib
import os
from pathlib import Path
import sys

REGIONS = {
    "JP": (
        "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb",
        0x87201,
        "bd6f2985b9a5b9d0016020975b85baa5b92910f045a6bbbd77291d7b29f024"
        "a90120dd452c0ea5baf011a6bba90220dd452c0ea5b9090285b98006"
        "a5b909a385b980178a20dd4537b7",
    ),
    "US": (
        "f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565",
        0x87a14,
        "bd702985b9a5b9d0016020995b85baa5b92910f045a6bbbd78291d7c29f024"
        "a90120e345310ea5baf011a6bba90220e345310ea5b9090285b98006"
        "a5b909a385b980178a20e34537b7",
    ),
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
            raise ValueError(f"Unexpected {region} dispatch prefix")
        checked += 1
        print(f"PASS: {region} scene dispatcher prefix")
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
