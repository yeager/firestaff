#!/usr/bin/env python3
"""Verify the bounded stage text instructions in authenticated media."""
import hashlib
import os
import subprocess
import sys


def read_user(f, offset, length, iso, jp):
    result = bytearray()
    while len(result) < length:
        sector, within = divmod(offset, 2048)
        take = min(length - len(result), 2048 - within)
        raw = offset - (224 if jp else 225) * 2048 if iso else sector * 2352 + 16 + within
        f.seek(raw)
        part = f.read(take)
        if len(part) != take:
            raise ValueError("Truncated media")
        result.extend(part)
        offset += take
    return bytes(result)


def verify(path, jp, iso, md5):
    digest = hashlib.md5()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            digest.update(chunk)
        if digest.hexdigest() != md5:
            raise ValueError("Unexpected media identity")
        base = 0x81800 if jp else 0x82000
        checks = (
            (0x6b, 0xc75c if jp else 0xc76a,
             "20 e1 5d a5 bb 20 97 5d 73 8a 20 70 c7 02 00 20 3a 5e" if jp else
             "20 e3 5d a5 bb 20 99 5d 73 8a 20 7e c7 02 00 20 60 5e"),
            (0x71, 0xa2b6 if jp else 0xa132,
             "0a 85 9b 64 9c 0a 26 9c 18 65 9b 85 9b 62 65 9c 85 9c"),
            (0x71, 0xa4bb if jp else 0xa342,
             "c6 9f ad 73 28 18 65 a4 8d 73 28 a5 9d 18 65 a4 c9 08"),
            (0x71, 0xa357 if jp else 0xa1d3,
             "85 90 49 ff 85 91 a5 9e"),
        )
        for bank, pc, expected in checks:
            expected = bytes.fromhex(expected)
            offset = base + (bank - 0x68) * 8192 + (pc & 8191)
            if read_user(f, offset, len(expected), iso, jp) != expected:
                raise ValueError(f"Source mismatch at {bank:02x}:{pc:04x}")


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
            if len(sys.argv) > 1:
                command = [sys.argv[1], path, md5]
                prefix = os.environ.get("FIRESTAFF_THERON_V1_STAGE_TEXT_TRACE_PREFIX")
                if prefix and region == "JP" and suffix == "RAW":
                    command.append(prefix)
                subprocess.run(command, check=True)
    print("PASS: stage text source" if found else "SKIP: authenticated Track 02 media unavailable")
    return 0 if found else 77


if __name__ == "__main__":
    sys.exit(main())
