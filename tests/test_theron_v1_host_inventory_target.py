#!/usr/bin/env python3
"""Check bounded inventory projection against authenticated original images."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

JP_ISO_SHA = "9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5"
JP_RAW_SHA = "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"
US_RAW_SHA = "f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565"
WINDOWS = {
    "jp": ("b3c8ff9c03580af0d21cd45eff7e6118f16a90075b024224c176dbb03b365868",
           "f34d98a99c6c67e775760b7b41f5e02b353a1d73115d5bf2829dff2481216e22"),
    "us": ("7ae81e7d948a572d7992854dae194a8f06942353966e87530356f32e6da4cb81",
           "9caee659001c8f74b382dae5a4e97cf559a47b23cc2ce4ac2a989ab0c97a82a7"),
}


def main():
    variants = [
        ("jp", "FIRESTAFF_THERON_TRACK02_JP_ISO", JP_ISO_SHA, True),
        ("jp", "FIRESTAFF_THERON_TRACK02_JP_RAW", JP_RAW_SHA, False),
        ("us", "FIRESTAFF_THERON_TRACK02_US_RAW", US_RAW_SHA, False),
    ]
    ran = False
    for region, env, digest, iso in variants:
        path = os.environ.get(env)
        if not path:
            continue
        data = Path(path).read_bytes()
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError(f"Unexpected {region} Track 02 identity")
        if not iso:
            if len(data) % 2352:
                raise ValueError("Invalid raw sector size")
            data = b"".join(data[i + 16:i + 2064] for i in range(0, len(data), 2352))
        # Addresses use the source's 2048-byte user-data coordinate system.
        base = (0x81800 if region == "jp" else 0x82000) + 3 * 8192
        lut = 0x77ce if region == "jp" else 0x77dc
        windows = []
        for mode, expected in zip((0x0f, 0x10), WINDOWS[region]):
            offset = base + ((lut + 2 * mode) & 8191)
            if iso:
                offset -= 224 * 2048
            pointer = int.from_bytes(data[offset:offset + 2], "little")
            if not 0x6000 <= pointer <= 0x7f00:
                raise ValueError("Invalid inventory table pointer")
            offset = base + (pointer & 8191)
            if iso:
                offset -= 224 * 2048
            window = data[offset:offset + 128]
            if len(window) != 128 or hashlib.sha256(window).hexdigest() != expected:
                raise ValueError(f"Unexpected {region} inventory table")
            windows.append(window)
        subprocess.run([sys.argv[1], region], input=b"".join(windows), check=True)
        ran = True
    if not ran:
        print("SKIP: authenticated private Track 02 unavailable")
        return 77
    return 0


if __name__ == "__main__":
    sys.exit(main())
