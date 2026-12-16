#!/usr/bin/env python3
"""Verify the JP decoder and its stores against privately staged source."""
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
        (0x6c, 0xd4ba, "648c648dbdf32738e94118658c858c9002e68de888f012068c268d068c268d068c268d068c268d80db60"),
        (0x6c, 0xd59f, "a58c997729997f29a58d997b29998329a00420bad4a4bba58c998729998f29a58d998b29999329a00420bad4a4bba58c999729999f29a58d999b2999a329e8"),
        (0x6d, 0xdacc, "c90ad005ee7628a5b99df327e880e0"),
    )
    for bank, address, hex_bytes in windows:
        expected = bytes.fromhex(hex_bytes)
        offset = 0x81800 + (bank - 0x68) * 0x2000 + (address & 0x1fff)
        if payload[offset:offset + len(expected)] != expected:
            raise ValueError(f"Unexpected JP bank {bank:02x} address {address:04x}")
    trace = os.environ.get("FIRESTAFF_THERON_V1_BOUNDS_FLOW")
    if trace:
        data = Path(trace).read_bytes()
        if hashlib.sha256(data).hexdigest() != "abb16b566679e08b6e48d0873c2cf58ae09f16196a9a8311eb4900253e8187f3":
            raise ValueError("Unexpected bounds trace identity")
        rows = [dict(re.findall(rb"(\w+)=(\w+)", l)) for l in data.splitlines()]
        for before, after in zip(rows, rows[1:]):
            if before[b"pc"] != b"d4ba" or after[b"pc"] != b"d4e3" or before[b"y"] != b"04":
                continue
            start = int(before[b"x"], 16)
            digits = bytes.fromhex(before[b"digits"].decode())[start:start + 4]
            if len(digits) != 4:
                raise ValueError("Incomplete source bytes")
            value = 0
            for byte in digits:
                value = ((value << 4) + ((byte - 0x41) & 255)) & 65535
            if value != int(after[b"result"], 16):
                raise ValueError("Source decode differs from live result")
        if rows[1][b"result"] != b"00af" or rows[4][b"result"] != b"05dc" or rows[6][b"result"] != b"0032":
            raise ValueError("Unexpected observed source results")
    print("PASS: authentic JP bounds decoder and store layout" + (" with live trace" if trace else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
