#!/usr/bin/env python3
"""Verify the bounded inline command sequence against private Track 02."""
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


def window(f, iso, jp, bank, pc, n):
    base = 0x81800 if jp else 0x82000
    user = base + (bank - 0x68) * 8192 + (pc & 8191)
    result = bytearray()
    while len(result) < n:
        sector, offset = divmod(user, 2048)
        take = min(n - len(result), 2048 - offset)
        f.seek(user - (224 if jp else 225) * 2048 if iso else sector * 2352 + 16 + offset)
        part = f.read(take)
        if len(part) != take:
            raise ValueError("Truncated media")
        result.extend(part)
        user += take
    return bytes(result)


def verify(path, jp, iso):
    # The inline pointer operands address mutable bytes in the original code.
    checks = [
        (0x6b, 0xc81e if jp else 0xc82c,
         "20 3a 45 02 85 bb da 0a 85 ba 0a 65 ba 69 60 85 ba a9 08 a2 80" if jp else
         "20 40 45 02 85 bb da 0a 85 ba 0a 65 ba 69 60 85 ba a9 08 a2 80"),
        (0x6b, 0xc83e if jp else 0xc84c,
         "a5 ba 8d 5b c8 e6 ba 20 3a 5e 0f 0c 5b c8 ad 48 c8 18 69 0e 8d 48 c8" if jp else
         "a5 ba 8d 69 c8 e6 ba 20 60 5e 0f 0c 69 c8 ad 56 c8 18 69 0e 8d 56 c8"),
        (0x6b, 0xc86f if jp else 0xc87d,
         "20 20 b9 00 0a 16 45 09 64 ba a9 0f 8d 94 c8 a6 bb a5 ba c9 04 b0 1f 20 8d 5b b9 fb 2c f0 17 8d a6 c8 20 3a 5e 11 18 a6 c8 e6 ba ad 94 c8 18 69 09 8d 94 c8 80 d9 60" if jp else
         "20 a3 b9 00 0a 16 45 09 64 ba a9 0f 8d a2 c8 a6 bb a5 ba c9 04 b0 1f 20 8f 5b b9 fc 2c f0 17 8d b4 c8 20 60 5e 11 18 b4 c8 e6 ba ad a2 c8 18 69 09 8d a2 c8 80 d9 60"),
        (0x68, 0x5b8d if jp else 0x5b8f,
         "0a 0a 85 8a 8a 18 65 8a a8 60"),
    ]
    with open(path, "rb") as f:
        for bank, pc, text in checks:
            expected = bytes.fromhex(text)
            if window(f, iso, jp, bank, pc, len(expected)) != expected:
                raise ValueError(f"Source mismatch at {bank:02x}:{pc:04x}")


def trace(path):
    rows = [dict(item.split("=", 1) for item in line.split())
            for line in Path(path).read_text().splitlines()]
    start = next(i for i, r in enumerate(rows) if r["pc"] == "c81e")
    end = next(i for i, r in enumerate(rows[start:], start) if r["pc"] == "c85d")
    calls = [r for r in rows[start:end] if r["pc"] == "5e3a"]
    assert len(calls) == 6
    assert [int(r["a"], 16) for r in calls] == list(range(0x60, 0x66))
    loops = [r for r in rows[start:end] if r["pc"] == "c83d"]
    assert [int(r["a"], 16) for r in loops] == [15 + 14*i for i in range(6)]
    assert [int(r["x"], 16) for r in loops] == [6, 5, 4, 3, 2, 1]
    assert any(r["pc"] == "c879" for r in rows[end:])
    assert any(r["pc"] == "c8a5" for r in rows[end:])
    assert not any(r["pc"] == "5e3a" for r in rows[end:])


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
            verify(path, region == "JP", suffix == "ISO")
    if not found:
        print("SKIP: authenticated Track 02 media unavailable")
        return 77
    path = os.environ.get("FIRESTAFF_THERON_V1_INTERVENING_TRACE")
    if path:
        trace(path)
    print("PASS: intervening scene source")
    return 0


if __name__ == "__main__":
    sys.exit(main())
