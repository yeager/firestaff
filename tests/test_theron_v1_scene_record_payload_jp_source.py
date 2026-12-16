#!/usr/bin/env python3
"""Verify the JP map-to-text caller and optional cold trace."""
import hashlib
import os
from pathlib import Path
import sys

RAW_SHA = "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"
TRACE_SHA = "882eaeb62b38110da1e622ed74060dc8a3baab270e136bf0440c8730f6f174a4"


def main():
    raw_path = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    if not raw_path:
        print("SKIP: private JP Track 02 not staged")
        return 77
    raw = Path(raw_path).read_bytes()
    if len(raw) % 2352 or hashlib.sha256(raw).hexdigest() != RAW_SHA:
        raise ValueError("Unexpected JP Track 02 identity")
    payload = b"".join(raw[i+16:i+2064] for i in range(0, len(raw), 2352))
    windows = [
        (0x6a, 0xcb9a, 95, "830e920ac17ce73635f19b1a1ac812b529b7fc0413a9cc05f4f6ccd963550770"),
        (0x68, 0x5034, 28, "a4808662a1073bdef1978770ea5b7713a0317362f944a024f2a6c1698ef4b794"),
        (0x68, 0x510c, 7, "c11bb3c942e5ae226752f03ee1134ec32427ef812d677644b4f7839db3e78f91"),
    ]
    for bank, address, length, digest in windows:
        start = 0x81800 + (bank - 0x68) * 8192 + (address & 8191)
        if hashlib.sha256(payload[start:start+length]).hexdigest() != digest:
            raise ValueError(f"Unexpected JP source at {address:04x}")
    trace_path = os.environ.get("FIRESTAFF_THERON_V1_MAP_TEXT_TRACE")
    if trace_path:
        trace = Path(trace_path).read_bytes()
        if hashlib.sha256(trace).hexdigest() != TRACE_SHA:
            raise ValueError("Unexpected private map-to-text trace")
        events = [dict(part.split("=", 1) for part in line.split())
                  for line in trace.decode("ascii").splitlines()]
        expected = [("cbc4", None), ("cbc8", None), ("cbcb", "0004"),
                    ("cbde", "0004"), ("cbcb", "0008"), ("cbe4", "0008"),
                    ("da6d", "0008"), ("d5dd", "0008")]
        cursor = 0
        for pc, ref in expected:
            while cursor < len(events) and events[cursor]["pc"] != pc:
                cursor += 1
            if cursor == len(events):
                raise ValueError(f"Missing ordered event {pc}")
            event = events[cursor]
            if ((ref and event["ref"] != ref) or event["pos"] != "010000" or
                event["gate"] != "01010000" or event["da"] != "00"):
                raise ValueError(f"Unexpected source inputs at {pc}")
            cursor += 1
    print("PASS: JP map-to-text caller")
    return 0


if __name__ == "__main__":
    sys.exit(main())
