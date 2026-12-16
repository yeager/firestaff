#!/usr/bin/env python3
"""Check the destination instruction projection against private Track 02 media."""
import hashlib
import os
from pathlib import Path

EDITIONS = (
    ("JP", "FIRESTAFF_THERON_TRACK02_JP_RAW",
     "b7afb338ad31be1025b53f9aff12d73a", 0x930A9, 0x82042, 0x4842),
    ("US", "FIRESTAFF_THERON_TRACK02_RAW",
     "f23601102138f87c33025877767ebf76", 0x9392C, 0x82848, 0x4848),
)


def verify(path, digest, code_offset, table_offset, table_address):
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != digest:
        raise ValueError(f"Unexpected Track 02 identity: {path}")
    data = b"".join(raw[i+16:i+2064] for i in range(0, len(raw), 2352))
    t = table_address
    code = bytes.fromhex(
        "a5 aa 18 65 b2 85 aa a5 ab 65 b3 85 ab 60 "
        "a5 b4 18 69 10 85 b4 90 02 e6 b5 60 "
        "a5 07 0a 0a 0a 85 b6 aa bd") + t.to_bytes(2, "little") + bytes.fromhex(
        "64 b3 0a 26 b3 0a 26 b3 0a 26 b3 0a 26 b3 85 b2 60 "
        "a6 b6 bd") + (t+2).to_bytes(2, "little") + bytes.fromhex(
        "85 aa bd") + (t+3).to_bytes(2, "little") + bytes.fromhex(
        "85 ab a5 ba 4a 4a 4a a8 f0 05 44 b4 88 d0 fb "
        "73 aa 20 b4 20 02 00 a5 bb 4a 4a 4a a8 f0 0c "
        "44 ae 88 d0 fb 73 b4 20 aa 20 02 00 "
        "a5 ba 29 07 85 ba a5 bb 29 07 85 bb 60")
    if data[code_offset:code_offset+len(code)] != code:
        raise ValueError("Unexpected destination producer instructions")
    # Verify both the regional table projection and the observed cold entries.
    for index, expected in ((8, "0c 04 00 52"), (10, "0c 06 c0 5b")):
        offset = table_offset + ((index << 3) & 255)
        if data[offset:offset+4] != bytes.fromhex(expected):
            raise ValueError(f"Unexpected table entry at {offset:#x}")


def main():
    checked = 0
    for name, env, digest, code, table, address in EDITIONS:
        path = os.environ.get(env)
        if path:
            verify(path, digest, code, table, address)
            print(f"PASS: {name} destination producer and table")
            checked += 1
    if not checked:
        print("SKIP: private Track 02 BINs unavailable")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
