#!/usr/bin/env python3
"""Verify the JP projection and optional independently captured run-2 writes."""
import hashlib
import os
from pathlib import Path
import re
import sys


def verified_file(env, digest):
    path = os.environ.get(env)
    if not path:
        return None
    data = Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Unexpected {env} identity")
    return data


def main():
    raw = verified_file("FIRESTAFF_THERON_TRACK02_JP_RAW",
                        "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb")
    if raw is None:
        print("SKIP: private JP Track 02 not staged")
        return 77
    if len(raw) % 2352:
        raise ValueError("Incomplete raw sectors")
    payload = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))

    def window(bank, address, length):
        offset = 0x81800 + (bank - 0x68) * 0x2000 + (address & 0x1fff)
        return payload[offset:offset + length]

    if window(0x74, 0x774f, 4) != bytes.fromhex("feff0000"):
        raise ValueError("Unexpected record")
    source = window(0x75, 0x71d8, 32)
    if hashlib.sha256(source).hexdigest() != "2ac514f43d3c1945d6ddc37ddc4a22fbc73540616d4c5131ef5d25c26a8b8c9f":
        raise ValueError("Unexpected source")
    for x, expected in ((0x0b, 0x00af), (0x0f, 0x05dc), (0x13, 0x0032)):
        value = 0
        for byte in source[x:x + 4]:
            value = ((value << 4) + ((byte - 0x41) & 255)) & 65535
        if value != expected:
            raise ValueError("Unexpected bounds projection")

    writes = verified_file("FIRESTAFF_THERON_V1_TEXT_COPY_WRITES",
                           "5b2b7bd62952b27ab1f79d9b60f988b17ac47956e306e81b2f6913f64bb3bc26")
    if writes is not None:
        rows = [dict(re.findall(rb"(\w+)=(\w+)", l)) for l in writes.splitlines()]
        selected = [r for r in rows if r[b"frame"] == b"4232" and r[b"pc"] == b"dad5"][:32]
        if len(selected) != len(source):
            raise ValueError("Incomplete write trace")
        for i, row in enumerate(selected):
            if (int(row[b"address"], 16), int(row[b"value"], 16)) != (0x27f3 + i, source[i]):
                raise ValueError("Observed write differs from projected source")

    bounds = verified_file("FIRESTAFF_THERON_V1_BOUNDS_FLOW",
                           "abb16b566679e08b6e48d0873c2cf58ae09f16196a9a8311eb4900253e8187f3")
    if bounds is not None:
        rows = [dict(re.findall(rb"(\w+)=(\w+)", l)) for l in bounds.splitlines()]
        for index, x, value in ((0, 0x0b, 0x00af), (3, 0x0f, 0x05dc), (5, 0x13, 0x0032)):
            before, after = rows[index:index + 2]
            if (before[b"pc"] != b"d4ba" or after[b"pc"] != b"d4e3" or
                    int(before[b"x"], 16) != x or before[b"y"] != b"04" or
                    bytes.fromhex(before[b"digits"].decode())[x:x + 4] != source[x:x + 4] or
                    int(after[b"result"], 16) != value):
                raise ValueError("Observed bounds differ from source projection")
    print("PASS: authentic JP text chain projection" +
          (" with copy writes" if writes else "") + (" and bounds trace" if bounds else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
