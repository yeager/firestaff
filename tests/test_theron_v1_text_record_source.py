#!/usr/bin/env python3
"""Check packed text-record selection and the optional distinct-handle trace."""
import hashlib
import os
from pathlib import Path
import re
import sys


def main():
    path = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    if not path:
        print("SKIP: private JP Track 02 is not staged")
        return 77
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.sha256(raw).hexdigest() != (
        "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"
    ):
        raise ValueError("Unexpected JP Track 02 identity")
    payload = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))
    windows = (
        (0x68, 0x5341, "a90420c551207454a002b114aac8b114a860"),
        (0x68, 0x5353, "a002b13a290160a002b13a29f885c4c8b13a4a66c44a66c44a66c4a8a6c460"),
        (0x6d, 0xdaa6, "205a538a1869d885b798697185b8a90d20e744"),
        (0x74, 0x774f, "feff0000"),
        (0x75, 0x71d8, "544845524f4e0a0a0a4d0a41414b50"),
    )
    for bank, address, text in windows:
        expected = bytes.fromhex(text)
        offset = 0x81800 + (bank - 0x68) * 0x2000 + (address & 0x1fff)
        if payload[offset:offset + len(expected)] != expected:
            raise ValueError(f"Unexpected JP bank {bank:02x} address {address:04x}")
    trace = os.environ.get("FIRESTAFF_THERON_V1_TEXT_RECORD_FLOW")
    if trace:
        data = Path(trace).read_bytes()
        if hashlib.sha256(data).hexdigest() != (
            "19e376868a4fe5fa4407fd370f636efd0c62a0323304af8074222730cbc3643f"
        ):
            raise ValueError("Unexpected text-record trace identity")
        rows = [dict(re.findall(rb"(\w+)=(\w+)", l)) for l in data.splitlines()]
        expected = (
            (158, b"da6d", b"0800", None),
            (159, b"512a", b"0800", None),
            (161, b"da79", b"0800", b"774f0c"),
            (162, b"5353", b"0800", b"774f0c"),
            (166, b"535a", b"0800", b"774f0c"),
            (167, b"daa9", b"0800", b"774f0c"),
            (168, b"dadb", b"0800", b"774f0c"),
            (170, b"d5a1", b"0800", b"774f0c"),
            (259, b"da22", b"cc02", None),
        )
        for index, pc, handle, obj in expected:
            row = rows[index]
            if row[b"pc"] != pc or row[b"handle"] != handle or (obj and row[b"obj"] != obj):
                raise ValueError(f"Unexpected text-record chain at row {index}")
        if (rows[168][b"src"] != b"71d8" or rows[170][b"a"] != b"af" or
                rows[259][b"bounds"] != b"00af" or rows[259][b"frame"] != b"4235"):
            raise ValueError("Unexpected observed source or later bounds")
    print("PASS: authentic JP packed text record" + (" and distinct-handle trace" if trace else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
