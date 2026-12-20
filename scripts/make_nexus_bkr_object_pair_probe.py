#!/usr/bin/env python3
"""Make an isolated diagnostic card to capture the retail object-pair writer."""

import argparse
import hashlib
from pathlib import Path

from make_nexus_bkr_stat_probe import payload_offsets
from verify_nexus_bkr_level_table_trace import CARD_SHA


def make_probe(image, mode="pair"):
    if hashlib.sha256(image).hexdigest() != CARD_SHA:
        raise ValueError("Expected the pinned two-champion retail card")
    offsets = payload_offsets(image)
    payload = bytes(image[i] for i in offsets)
    level = int.from_bytes(payload[0x30:0x32], "big")
    section = payload[level:level + int.from_bytes(payload[0x32:0x34], "big")]
    part = int.from_bytes(section[0x24:0x26], "big")
    if section[part:part + 4] != bytes.fromhex("04000004"):
        raise ValueError("Unexpected object stream")
    record = level + part + 4
    output = bytearray(image)
    if mode == "pair":
        # Copy an existing source pair to observe the non-skipped stores.
        if payload[record + 8] != 0xff or payload[record + 16] == 0xff:
            raise ValueError("Unexpected source pair")
        for physical, value in zip(offsets[record + 8:record + 10], payload[record + 16:record + 18]):
            output[physical] = value
    elif mode == "flag":
        if payload[record] & 0x80:
            raise ValueError("Unexpected source flag")
        output[offsets[record]] |= 0x80
    else:
        raise ValueError("Unknown diagnostic mode")
    modified = bytes(output[i] for i in offsets)
    length = int.from_bytes(modified[0x0a:0x0c], "big")
    checksum = (sum(modified[4:length]) & 0xffff).to_bytes(2, "big")
    for physical, value in zip(offsets[2:4], checksum):
        output[physical] = value
    return bytes(output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path, help="new diagnostic card path")
    parser.add_argument("--mode", choices=("pair", "flag"), default="pair")
    args = parser.parse_args()
    try:
        result = make_probe(args.source.read_bytes(), args.mode)
        with args.output.open("xb") as output:
            output.write(result)
    except (OSError, ValueError, IndexError) as error:
        parser.exit(1, f"{error}\n")
    print(f"Diagnostic card SHA-256 {hashlib.sha256(result).hexdigest()}")


if __name__ == "__main__":
    main()
