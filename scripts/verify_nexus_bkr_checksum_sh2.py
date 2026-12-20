#!/usr/bin/env python3
"""Verify the retail Nexus checksum against SH-2 bytes and the BKR corpus."""

import argparse
import hashlib
from pathlib import Path

from make_nexus_bkr_stat_probe import payload_offsets

DM_SHA256 = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
GATE = bytes.fromhex("2fe64f22b00d6e43630d85e1600d33008b03e0014f26000b6ef6e0004f26000b6ef6")
PAYLOADS = {
    "3d60856119df55ffa4937d13b5dc7487157c7c6b131a999a2e61683316679634": (1076, 0xb54a),
    "d9c86de3b0c668f9961a16529b1d5fd72f3e095823f8f0021cf8db8bfba48e9b": (1300, 0xd164),
    "87d041baecca76a629b18b34e13b47adca1d5995a69bcac769aaca54c8f34035": (1524, 0xee7e),
    "319ed84080a90eaeafb1bfa85ca4405a0153f4c85fda76ee7c557b34ac276867": (1524, 0xec73),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("bkr_directory", type=Path)
    args = parser.parse_args()
    try:
        dm = args.dm.read_bytes()
        if hashlib.sha256(dm).hexdigest() != DM_SHA256:
            raise ValueError("Unrecognized DM.BIN")
        # FUN_06022668 and the beginning of FUN_0602268a.
        if dm[0x12668:0x1268a] != GATE:
            raise ValueError("Checksum gate instructions differ")
        # mov r4,r5; mov.w @(10,r4),r0; add #4,r5; extu.w r0,r0;
        # mov r0,r6; add #-4,r6; branch to the byte-sum loop.
        if dm[0x1268a:0x126aa] != bytes.fromhex(
                "654385457504600d660376fca003e4006354633c343c26688ffa76ff000b6043"):
            raise ValueError("Checksum sum instructions differ")
        seen = set()
        for path in args.bkr_directory.glob("*.bkr"):
            image = path.read_bytes()
            digest = hashlib.sha256(image).hexdigest()
            if digest not in PAYLOADS:
                continue
            payload = bytes(image[i] for i in payload_offsets(image))
            length = int.from_bytes(payload[10:12], "big")
            stored = int.from_bytes(payload[2:4], "big")
            if (length, stored) != PAYLOADS[digest] or sum(payload[4:length]) & 0xffff != stored:
                raise ValueError(f"Checksum mismatch: {path}")
            seen.add(digest)
        if seen != set(PAYLOADS):
            raise ValueError("The four pinned retail BKR images are required")
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")
    print("PASS: SH-2 checksum gate and four retail payloads")


if __name__ == "__main__":
    main()
