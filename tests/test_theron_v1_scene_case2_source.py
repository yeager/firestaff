#!/usr/bin/env python3
"""Verify the JP and US case 2 dispatcher and ordered source calls."""
import hashlib
import os
from pathlib import Path
import sys

REGIONS = {
    "JP": (
        "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb",
        0x87227, "a5baf011a6bba90220dd452c0e",
        0x85900, "a95b20a35b20fb d9 2065cb2073cb a90085ba a6bb209cd6 e6ba a5ba c91e 90f3 20c543207e43ee2629200a4260",
        0x82675, "c002d008a68b2000c1",
    ),
    "US": (
        "f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565",
        0x87a3a, "a5baf011a6bba90220e345310e",
        0x86100, "a95b20a55b200eda2078cb2086cb a90085ba a6bb20afd6 e6ba a5ba c91e 90f3 20c843208143ee2629200d4260",
        0x82e7a, "c002d008a68b2000c1",
    ),
}


def main():
    checked = 0
    for region, entry in REGIONS.items():
        variable = "FIRESTAFF_THERON_TRACK02_JP_RAW" if region == "JP" else "FIRESTAFF_THERON_TRACK02_RAW"
        path = os.environ.get(variable)
        if not path:
            print(f"SKIP {region}: private Track 02 is not staged")
            continue
        digest, dispatch, dbytes, body, bbytes, call, cbytes = entry
        raw = Path(path).read_bytes()
        if len(raw) % 2352 or hashlib.sha256(raw).hexdigest() != digest:
            raise ValueError(f"Unexpected {region} Track 02 identity")
        payload = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))
        for offset, text in ((dispatch, dbytes), (body, bbytes), (call, cbytes)):
            expected = bytes.fromhex(text)
            if payload[offset:offset + len(expected)] != expected:
                raise ValueError(f"Unexpected {region} payload at {offset:#x}")
        checked += 1
        print(f"PASS: {region} case 2 source")
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
