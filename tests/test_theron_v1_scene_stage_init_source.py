#!/usr/bin/env python3
"""Check the two source routines against private authenticated Track 02."""
import hashlib
import os
from pathlib import Path
import sys

REGIONS = {
    "JP": ("FIRESTAFF_THERON_TRACK02_JP_RAW",
           "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb",
           0x81800, 0x5b40,
           "4329c29818653f290320405b3005c8c00490f09818653f29039d4729a9049d6f29a53f9d5b",
           "da858aa6daca3014bd4729c58ad0f6bd77291d7b29f0058afa29ff60faa9ff60"),
    "US": ("FIRESTAFF_THERON_TRACK02_RAW",
           "f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565",
           0x82000, 0x5b42,
           "4429c29818653f290320425b3005c8c00490f09818653f29039d4829a9049d7029a53f9d5c",
           "da858aa6daca3014bd4829c58ad0f6bd78291d7c29f0058afa29ff60faa9ff60"),
}


def main():
    checked = 0
    for region, (env, digest, base, search, init_hex, search_hex) in REGIONS.items():
        path = os.environ.get(env)
        if not path:
            print(f"SKIP {region}: private Track 02 not staged")
            continue
        raw = Path(path).read_bytes()
        if len(raw) % 2352 or hashlib.sha256(raw).hexdigest() != digest:
            raise ValueError(f"Unexpected {region} Track 02 identity")
        payload = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))
        for bank, address, expected in ((0x6c, 0xd504, init_hex),
                                       (0x68, search, search_hex)):
            offset = base + (bank - 0x68) * 8192 + (address & 8191)
            code = bytes.fromhex(expected)
            if payload[offset:offset + len(code)] != code:
                raise ValueError(f"Unexpected {region} source at {address:04x}")
        checked += 1
        print(f"PASS: {region} scene stage direction initialization")
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
