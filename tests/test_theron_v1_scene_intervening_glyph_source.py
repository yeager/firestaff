#!/usr/bin/env python3
"""Check the source glyph path and optional private cold capture."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys


def user_bytes(f, user, length, iso, jp):
    result = bytearray()
    while len(result) < length:
        sector, offset = divmod(user, 2048)
        take = min(length - len(result), 2048 - offset)
        f.seek(user - (224 if jp else 225) * 2048 if iso else sector * 2352 + 16 + offset)
        data = f.read(take)
        if len(data) != take:
            raise ValueError("Truncated media")
        result.extend(data)
        user += take
    return bytes(result)


def verify(path, jp, iso, md5):
    digest = hashlib.md5()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != md5:
        raise ValueError("Unexpected media identity")
    base = 0x81800 if jp else 0x82000
    checks = [
        (0xa100, "03 81 c0 e0 f0 f8 fc fe 00 00 00 7f 3f 1f 0f 07"),
        (0xa47d if jp else 0xa30a,
         "73 8e 20 2c 2f 18 00 86 9d 84 9e a5 07 80" if jp else
         "73 8e 20 09 2f 18 00 86 9d 84 9e a5 07 80"),
        (0xa48c if jp else 0xa300, "b1 01 85 99 c8 b1 01 85 9a"),
        (0xa474 if jp else 0xa2f7,
         "a9 06 85 a0 64 a3 a0 03" if jp else "a9 06 85 a0 64 a3 60"),
        (0xa41f if jp else 0xa2a2,
         "a5 07 0a 0a 0a aa bd 44 48 85 93 bd 45 48" if jp else
         "a5 07 0a 0a 0a aa bd 4a 48 85 93 bd 4b 48"),
        (0xa2b6 if jp else 0xa132, "0a 85 9b 64 9c 0a 26 9c 18 65 9b"),
        (0xa2d5 if jp else 0xa151,
         "a9 0c 20 f1 44" if jp else "a9 0c 20 f7 44"),
        (0xa357 if jp else 0xa1d3, "85 90 49 ff 85 91 a5 9e"),
    ]
    with open(path, "rb") as f:
        for pc, expected in checks:
            expected = bytes.fromhex(expected)
            user = base + (0x71 - 0x68) * 8192 + (pc & 8191)
            if user_bytes(f, user, len(expected), iso, jp) != expected:
                raise ValueError(f"Source mismatch $71:{pc:04x}")
        font = user_bytes(f, (0x99800 if jp else 0x9a000) + 0x60 * 6,
                          24 * 6, iso, jp)
        if any(byte & 3 for byte in font):
            raise ValueError("Glyph pixels extend beyond the six-pixel span")


def verify_trace(prefix):
    lines = Path(prefix + ".cpu").read_text().splitlines()
    rows = [dict(field.split("=", 1) for field in line.split()) for line in lines]
    calls = [r for r in rows if r["pc"] == "a47d"]
    assert len(calls) == 6
    assert [int(r["x"], 16) for r in calls] == [15 + 14*i for i in range(6)]
    assert all(r["y"] == "0c" and r["mpr5"] == "71" for r in calls)
    assert len(Path(prefix + ".vwr").read_text().splitlines()) == 352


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
            verify(path, region == "JP", suffix == "ISO", md5)
    if not found:
        print("SKIP: authenticated Track 02 media unavailable")
        return 77
    prefix = os.environ.get("FIRESTAFF_THERON_V1_GLYPH_TRACE_PREFIX")
    if prefix:
        verify_trace(prefix)
    binary = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("FIRESTAFF_THERON_V1_GLYPH_TEST_BINARY")
    raw = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    if binary and prefix and raw:
        subprocess.run([binary, raw, prefix], check=True)
    print("PASS: intervening glyph source")
    return 0


if __name__ == "__main__":
    sys.exit(main())
