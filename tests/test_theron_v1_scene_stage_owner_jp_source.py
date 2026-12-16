#!/usr/bin/env python3
"""Verify the bounded JP stage owner against source and optional private trace."""
import hashlib
import os
from pathlib import Path
import sys

RAW_SHA = "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"
TRACE_SHA = "f26130553381f974afcdcf5d2a25fe7a9aa56e0bc3cdf12460a6fd9287bd4933"


def main():
    path = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    if not path:
        print("SKIP: private JP Track 02 not staged")
        return 77
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.sha256(raw).hexdigest() != RAW_SHA:
        raise ValueError("Unexpected JP Track 02 identity")
    payload = b"".join(raw[i+16:i+2064] for i in range(0, len(raw), 2352))
    windows = [
        (0x6c, 0xd3d7, 31, "b84bf5026e7e34c62c368f5eef9ea3786c57fc863f2a6fcda46fe720480f1c26"),
        (0x6a, 0xcb9a, 104, "a928ebc9957a3b130baadfdb0142a4b6ec25338b8f909ff945afb2279c12ba3e"),
        (0x68, 0x4245, 44, "db1c2b9d4465dc29dc91fd39b78aac90c82f94d0cd982cd547b11dec3d826aba"),
    ]
    for bank, address, length, digest in windows:
        start = 0x81800 + (bank - 0x68) * 8192 + (address & 8191)
        if hashlib.sha256(payload[start:start+length]).hexdigest() != digest:
            raise ValueError(f"Unexpected JP source at {address:04x}")
    trace_path = os.environ.get("FIRESTAFF_THERON_V1_STAGE_OWNER_TRACE")
    if trace_path:
        raw_trace = Path(trace_path).read_bytes()
        if hashlib.sha256(raw_trace).hexdigest() != TRACE_SHA:
            raise ValueError("Unexpected private stage owner trace")
        events = [dict(p.split("=", 1) for p in line.split())
                  for line in raw_trace.decode("ascii").splitlines()]
        expected = ["cb9a", "cbb1", "d3d7", "d4e4", "d55f", "d5dd",
                    "d6a9", "cbf7", "4245", "cbfa", "cbfd", "cc00", "cc02"]
        if [event["pc"] for event in events[:13]] != expected:
            raise ValueError("Unexpected stage owner order")
        by_pc = {event["pc"]: event for event in events}
        if (by_pc["d4e4"]["da"] != "00" or by_pc["d55f"]["seed"] != "1a62" or
            by_pc["4245"]["override"] != "00000000000000" or
            by_pc["cc02"]["da"] != "01" or by_pc["cc02"]["gate"] != "010101"):
            raise ValueError("Unexpected stage owner state")
    print("PASS: JP stage allocation and override source")
    return 0


if __name__ == "__main__":
    sys.exit(main())
