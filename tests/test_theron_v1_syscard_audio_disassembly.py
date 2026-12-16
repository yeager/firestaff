#!/usr/bin/env python3
"""Verify the CD_PLAY setup in private original Track 02 BINs."""
import hashlib
import os
from pathlib import Path

EDITIONS = {
    "JP": {
        "env": "FIRESTAFF_THERON_TRACK02_JP_RAW",
        "md5": "b7afb338ad31be1025b53f9aff12d73a",
        "setup": 0x81BF7, "setup_size": 23, "alternate": 0x81C3D,
        "hash": "752a1f8ab17fbdde9404f188db745d02ae75caae633577ceb73d1c4c79b4aa9b",
        "setup_bytes": "a9 01 a2 13 8d d6 43 a9 80 85 fb a9 83 85 ff 86 f8 e8 86 fc 20 12 e0",
        "alternate_bytes": "a9 03 a2 17 80 b8",
    },
    "US": {
        "env": "FIRESTAFF_THERON_TRACK02_RAW",
        "md5": "f23601102138f87c33025877767ebf76",
        "setup": 0x823FA, "setup_size": 24, "alternate": 0x82441,
        "hash": "01612ab8072846b530406155449aedfbf774552fbb1e91292d8bfdc84bd79b51",
        "setup_bytes": "a9 01 a2 13 a0 14 8d d9 43 a9 80 85 fb a9 83 85 ff 86 f8 84 fc 20 12 e0",
        "alternate_bytes": "a9 03 a2 17 a0 18 80 b7",
    },
}


def verify(path, edition):
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != edition["md5"]:
        raise ValueError(f"Unexpected original Track 02 identity: {path}")

    def read(offset, count):
        return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                     for i in range(offset, offset + count))

    setup = read(edition["setup"], edition["setup_size"])
    if (hashlib.sha256(setup).hexdigest() != edition["hash"] or
            setup != bytes.fromhex(edition["setup_bytes"])):
        raise ValueError("Unexpected CD_PLAY setup")
    alternate = bytes.fromhex(edition["alternate_bytes"])
    if read(edition["alternate"], len(alternate)) != alternate:
        raise ValueError("Unexpected alternate CD_PLAY setup")


def main():
    checked = 0
    for name, edition in EDITIONS.items():
        path = os.environ.get(edition["env"])
        if not path:
            continue
        verify(path, edition)
        print(f"PASS: {name} original Track 02 CD_PLAY setup")
        checked += 1
    if not checked:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
