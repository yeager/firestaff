#!/usr/bin/env python3
"""Verify the cold boot comparison projection against private original media."""
import argparse
import hashlib
from pathlib import Path

TRACKS = {
    "b7afb338ad31be1025b53f9aff12d73a": (2352, 224 * 2352 + 16),
    "f23601102138f87c33025877767ebf76": (2352, 225 * 2352 + 16),
    "62a39bbf43415c9739c41c2481080a49": (2048, 0),
    "ceb02343868f80cec899e9b239aff2da": (2048, 0),
}
CARD_MD5 = "ff1a674273fe3540ccef576376407d1d"
TAIL_SHA256 = "066e90b8809621294763b2ef9a050c4d0249e4ce93485797e6b6df83118efb21"
REFERENCE_SHA256 = "79b6d5b46fc114f2908a1352fa9381fc0e84c8c659f8ef9c0fbc14bc7d139e97"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--syscard", type=Path, required=True)
    parser.add_argument("--track", type=Path, action="append", required=True)
    args = parser.parse_args()
    card = args.syscard.read_bytes()
    if len(card) != 262656 or hashlib.md5(card).hexdigest() != CARD_MD5:
        raise SystemExit("Unrecognized System Card image")
    # $2C58..$2C7C add the mapped $FFF5 byte to the disc's
    # bank selectors. The System Card value equals the CD RAM bank base.
    if card[512 + 0x1FF5] != 0x80:
        raise SystemExit("System Card CD RAM bank base mismatch")
    offset = 512 + 31 * 8192 + 0x1AE1
    reference = card[offset:offset + 0x4D5]
    if hashlib.sha256(reference).hexdigest() != REFERENCE_SHA256:
        raise SystemExit("System Card reference mismatch")
    tail = card[offset + 0x4D5:offset + 0x51F]
    if hashlib.sha256(tail).hexdigest() != TAIL_SHA256:
        raise SystemExit("System Card tail mismatch")
    for path in args.track:
        data = path.read_bytes()
        digest = hashlib.md5(data).hexdigest()
        if digest not in TRACKS:
            raise SystemExit(f"Unrecognized Track 02: {path}")
        width, start = TRACKS[digest]
        if data[start:start + len(reference)] != reference:
            raise SystemExit(f"Track 02 boot comparison mismatch: {path}")
        tail_start = start + width + 0x20
        if data[tail_start:tail_start + len(tail)] != tail:
            raise SystemExit(f"Track 02 boot tail mismatch: {path}")
        print(f"Verified {digest}")


if __name__ == "__main__":
    main()
