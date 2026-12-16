#!/usr/bin/env python3
"""Check bounded live-stage source instructions and an optional private trace."""
import hashlib
import os
from pathlib import Path
import sys


def identity(path, md5):
    digest = hashlib.md5()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != md5:
        raise ValueError(f"Unexpected media identity: {path}")


def window(f, iso, base, bank, pc, n):
    user = base + (bank - 0x68) * 8192 + (pc & 8191)
    result = bytearray()
    while len(result) < n:
        sector, offset = divmod(user, 2048)
        take = min(n - len(result), 2048 - offset)
        f.seek(user - base + (base - (224 if base == 0x81800 else 225) * 2048) if iso
               else sector * 2352 + 16 + offset)
        part = f.read(take)
        if len(part) != take:
            raise ValueError("Truncated media")
        result.extend(part)
        user += take
    return bytes(result)


def verify(path, region, iso):
    jp = region == "JP"
    base = 0x81800 if jp else 0x82000
    flag = 0x6f if jp else 0x70
    low = 0x77 if jp else 0x78
    high = 0x7b if jp else 0x7c
    selector = 0x5b97 if jp else 0x5b99
    merge = 0x5ba3 if jp else 0x5ba5
    checks = [
        (0x6b, 0xc72b if jp else 0xc739,
         f"a2 00 74 b7 e4 da b0 0a bd {low:02x} 29 1d {high:02x} 29 f0 02 f6 b7 e8 e0 04 90 eb"),
        (0x6c, 0xd520, f"a9 04 9d {flag:02x} 29"),
        (0x6a, 0xce55 if jp else 0xce68,
         f"a9 5b 20 {merge & 255:02x} 5b 20"),
        (0x68, selector, "8a 1a a8 c5 db d0 03 a9 01 60"),
        (0x68, merge, f"1d {flag:02x} 29 9d {flag:02x} 29 60"),
        (0x6a, 0xda01 if jp else 0xda14,
         f"bd {flag:02x} 29 85 b9 a5 b9 d0 01 60 20 {selector & 255:02x} 5b 85 ba"),
    ]
    with open(path, "rb") as f:
        for bank, pc, hexbytes in checks:
            expected = bytes.fromhex(hexbytes)
            if window(f, iso, base, bank, pc, len(expected)) != expected:
                raise ValueError(f"{region} source mismatch at {bank:02x}:{pc:04x}")


def check_trace(path):
    rows = []
    for line in Path(path).read_text().splitlines():
        rows.append(dict(item.split("=", 1) for item in line.split()))
    def one(pc):
        matches = [r for r in rows if r["pc"] == pc]
        if len(matches) != 1:
            raise ValueError(f"Expected one {pc} trace event")
        return matches[0]
    assert one("d4e4")["flags"] == "00000000"
    assert one("c807")["flags"] == "04000000"
    assert one("c742")["vis"] == "01000000"
    assert one("c742")["da"] == "01"
    assert one("c742")["low"] == "af000000"
    assert one("c742")["high"] == "00000000"
    assert one("c772")["vis"] == "01000000"
    assert one("5ba3")["a"] == "5b" and one("5ba3")["flags"] == "04000000"
    assert one("5ba9")["flags"] == "5f000000"
    assert one("da01")["flags"] == "5f000000"
    assert one("da0e")["a"] == "00"
    assert one("da22")["x"] == "00"
    assert int(one("c772")["seq"]) < int(one("5ba3")["seq"]) < int(one("da22")["seq"])


def main():
    found = False
    for region, suffix, md5 in (
        ("JP", "RAW", "b7afb338ad31be1025b53f9aff12d73a"),
        ("US", "RAW", "f23601102138f87c33025877767ebf76"),
        ("JP", "ISO", "62a39bbf43415c9739c41c2481080a49"),
        ("US", "ISO", "ceb02343868f80cec899e9b239aff2da"),
    ):
        path = os.environ.get(f"FIRESTAFF_THERON_TRACK02_{region}_{suffix}")
        if path:
            found = True
            identity(path, md5)
            verify(path, region, suffix == "ISO")
    if not found:
        print("SKIP: authenticated Track 02 media unavailable")
        return 77
    trace = os.environ.get("FIRESTAFF_THERON_V1_LIVE_STAGES_TRACE")
    if trace:
        check_trace(trace)
    print("PASS: live stage source")
    return 0


if __name__ == "__main__":
    sys.exit(main())
