#!/usr/bin/env python3
"""Create a diagnostic copy of the retail four-champion BKR for Ymir tracing."""

import argparse
import hashlib
from pathlib import Path

SOURCE_SHA256 = "87d041baecca76a629b18b34e13b47adca1d5995a69bcac769aaca54c8f34035"
BLOCK = 64


def payload_offsets(image):
    """Return physical offsets in the single retail save's logical payload."""
    if len(image) != 32768 or image[:16] != b"BackUpRam Format":
        raise ValueError("Unexpected backup image layout")
    first = 2
    base = first * BLOCK
    if image[base:base + 4] != bytes.fromhex("80000000") or \
            image[base + 4:base + 15] != b"DMNEXUS__01":
        raise ValueError("Unexpected save entry")
    size = int.from_bytes(image[base + 30:base + 34], "big")
    if size != 0x5000:
        raise ValueError("Unexpected payload size")
    refs, visited = [], {first}
    block, cursor, list_index = first, base + 34, 0
    while True:
        if cursor + 2 > (block + 1) * BLOCK:
            if list_index >= len(refs):
                raise ValueError("Incomplete block list")
            block = refs[list_index]
            list_index += 1
            if image[block * BLOCK:block * BLOCK + 4] != bytes(4):
                raise ValueError("Invalid continuation block")
            cursor = block * BLOCK + 4
        value = int.from_bytes(image[cursor:cursor + 2], "big")
        cursor += 2
        if not value:
            break
        if value < 2 or value >= len(image) // BLOCK or value in visited:
            raise ValueError("Invalid or repeated block")
        visited.add(value)
        refs.append(value)
    offsets = list(range(cursor, min((block + 1) * BLOCK, cursor + size)))
    for ref in refs[list_index:]:
        start = ref * BLOCK + 4
        offsets.extend(range(start, start + min(BLOCK - 4, size - len(offsets))))
        if len(offsets) == size:
            break
    if len(offsets) != size:
        raise ValueError("Incomplete payload")
    return offsets


def make_probe(image, slot, stat, current):
    if hashlib.sha256(image).hexdigest() != SOURCE_SHA256:
        raise ValueError("Input must be the pinned retail four-champion save")
    offsets = payload_offsets(image)
    payload = bytes(image[i] for i in offsets)
    if payload[0x62] != 4 or int.from_bytes(payload[0x54:0x58], "big") != 0x10 or \
            int.from_bytes(payload[0x58:0x5c], "big") != 0xcc:
        raise ValueError("Unexpected Nexus payload")
    # FUN_0602268a sums bytes from +4 up to the length at +0x0a.
    length = int.from_bytes(payload[0x0a:0x0c], "big")
    if not 0x11c + 4 * 0xe0 <= length <= len(payload) or \
            sum(payload[4:length]) & 0xffff != int.from_bytes(payload[2:4], "big"):
        raise ValueError("Invalid retail payload checksum")
    if not 0 <= slot < 4:
        raise ValueError("Slot must be between 0 and 3")
    field = {"health": 0x38, "stamina": 0x3c, "mana": 0x40}[stat]
    pos = 0x11c + slot * 0xe0 + field
    maximum = int.from_bytes(payload[pos + 2:pos + 4], "big", signed=True)
    if not 0 <= current <= maximum:
        raise ValueError(f"Value must be between 0 and {maximum}")
    output = bytearray(image)
    for index, value in zip(offsets[pos:pos + 2], current.to_bytes(2, "big")):
        output[index] = value
    modified = bytes(output[i] for i in offsets)
    checksum = (sum(modified[4:length]) & 0xffff).to_bytes(2, "big")
    for index, value in zip(offsets[2:4], checksum):
        output[index] = value
    return bytes(output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path, help="new diagnostic image path")
    parser.add_argument("--slot", type=int, default=0)
    parser.add_argument("--stat", choices=("health", "stamina", "mana"), required=True)
    parser.add_argument("--value", type=int, required=True)
    args = parser.parse_args()
    try:
        result = make_probe(args.source.read_bytes(), args.slot, args.stat, args.value)
        with args.output.open("xb") as output:
            output.write(result)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")
    print(f"Diagnostic image SHA-256 {hashlib.sha256(result).hexdigest()}")


if __name__ == "__main__":
    main()
