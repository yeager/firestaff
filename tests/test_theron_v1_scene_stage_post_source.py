#!/usr/bin/env python3
"""Verify the bounded stage post-processing code against private Track 02."""
import hashlib
import os
from pathlib import Path
import sys

REGIONS = {
    "JP": ("FIRESTAFF_THERON_TRACK02_JP_RAW",
           "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb",
           0x81800, 0x5b8d,
           "ae3a06d85a5d57b866394bb7c27b1f4e5def915b47697b433e77cec21b8276d5"),
    "US": ("FIRESTAFF_THERON_TRACK02_RAW",
           "f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565",
           0x82000, 0x5b8f,
           "2bc0c2cbb55aa7047fde110b8cfe4c6879f762dbaa86e38c0f05bc639a4f26c0"),
}


def main():
    checked = 0
    for region, (env, digest, base, index_pc, post_digest) in REGIONS.items():
        path = os.environ.get(env)
        if not path:
            print(f"SKIP {region}: private Track 02 not staged")
            continue
        raw = Path(path).read_bytes()
        if len(raw) % 2352 or hashlib.sha256(raw).hexdigest() != digest:
            raise ValueError(f"Unexpected {region} Track 02 identity")
        payload = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))
        def window(bank, pc, length):
            start = base + (bank - 0x68) * 8192 + (pc & 8191)
            return payload[start:start + length]
        if hashlib.sha256(window(0x6c, 0xd5dd, 205)).hexdigest() != post_digest:
            raise ValueError(f"Unexpected {region} stage post-processing")
        if window(0x68, index_pc, 10) != bytes.fromhex("0a0a858a8a18658aa860"):
            raise ValueError(f"Unexpected {region} stage indexing")
        if window(0x6c, 0xd4ba, 8) != bytes.fromhex("648c648dbdf32738"):
            raise ValueError(f"Unexpected {region} text decoder")
        checked += 1
        print(f"PASS: {region} scene stage post-processing")
    trace = os.environ.get("FIRESTAFF_THERON_V1_STAGE_POST_TRACE")
    if trace and hashlib.sha256(Path(trace).read_bytes()).hexdigest() != (
        "974531b814be0060554d57a3b8c52ced1440d7f2ce008009d55559779333d025"
    ):
        raise ValueError("Unexpected private JP stage trace identity")
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
