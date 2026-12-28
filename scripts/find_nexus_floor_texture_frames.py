#!/usr/bin/env python3
"""Locate live floor texture and procedural slots in the Nexus scene window.

The caller supplies the matching retail DGN and captured high work RAM.
Reported slots establish placement only, not visibility or pixel parity.
"""
import argparse
import hashlib
import json
from pathlib import Path

BASE = 0x06000000


def number(data, offset, width):
    if offset < 0 or offset + width > len(data):
        raise ValueError("Read outside input")
    return int.from_bytes(data[offset:offset + width], "big")


def ram_offset(address, length):
    offset = address - BASE
    if offset < 0 or offset + length > 0x100000 or address & 3:
        raise ValueError("Invalid work RAM pointer")
    return offset


def inspect(dgn, ram):
    if len(ram) != 0x100000:
        raise ValueError("Expected 1 MiB high work RAM")
    w = lambda p: number(dgn, p, 2)
    l = lambda p: number(dgn, p, 4)
    r = lambda p: number(ram, p, 4)
    start, length = w(12) * 2048, l(16)
    if not start or length < 0x38 or start + length > len(dgn) or dgn[start + 2:start + 4] != b"\x40\x40":
        raise ValueError("Invalid DGN section")
    table, grid = l(start + 0x34), l(start + 0x14)
    if table + 16 > length or grid + 32768 > length:
        raise ValueError("Invalid DGN tables")
    counts = [w(start + table + 4 + 2 * i) for i in range(3)]
    cursor = table + 16
    floor_start = cursor + counts[0] * 8
    procedural_start = floor_start + counts[1] * 12
    for group, stride in enumerate((8, 12, 16)):
        if cursor + counts[group] * stride > length:
            raise ValueError("Invalid DGN record span")
        for i in range(counts[group]):
            if dgn[start + cursor + i * stride] != 0x10 + group:
                raise ValueError("Invalid DGN record family")
        cursor += counts[group] * stride
    context = ram_offset(r(0x6457c), 0x2c)
    slots = ram_offset(r(context + 0x28), sum(counts) * 20)
    rows = ram_offset(r(context + 0x24), 128)
    live_grid = ram_offset(r(context + 0x14), 32768)
    x, z, width, height = (r(p) for p in (0x64640, 0x64644, 0x64648, 0x6464c))
    if x >= 64 or z >= 64 or not 0 < width <= 64 - x or not 0 < height <= 64 - z:
        raise ValueError("Invalid scene window")
    seen, textures, procedural = set(), [], []
    for row in range(64):
        index = number(ram, rows + row * 2, 2)
        previous, previous_x = 0xffff, -1
        while index != 0xffff:
            if index >= sum(counts) or index in seen:
                raise ValueError("Invalid slot chain")
            seen.add(index)
            p = slots + index * 20
            sx, sz = ram[p + 2:p + 4]
            family = 0x10 if index < counts[0] else 0x11 if index < sum(counts[:2]) else 0x12
            if (ram[p] != family or sx >= 64 or sx < previous_x or sz != row or
                    number(ram, p + 18, 2) != previous):
                raise ValueError("Invalid slot ownership")
            if family == 0x11 and ram[p + 1] == 0x82 and ram[p + 8] and ram[p + 9]:
                record = index - counts[0]
                source = start + floor_start + record * 12
                if dgn[source + 7] != 0x82 or not dgn[source + 8] or not dgn[source + 9]:
                    raise ValueError("Live texture has no matching DGN record")
                inside = x <= sx < x + width and z <= sz < z + height
                textures.append({"record": record, "x": sx, "z": sz,
                                 "image": ram[p + 6], "in_window": inside})
            if family == 0x12:
                record = index - counts[0] - counts[1]
                source = start + procedural_start + record * 16
                if dgn[source] != 0x12:
                    raise ValueError("Live procedural slot has no matching DGN record")
                kind = (ram[p + 9] & 0x60) >> 5
                selector = ram[p + (7 if ram[p + 9] & 8 else 6)]
                procedural.append({"record": record, "x": sx, "z": sz, "kind": kind,
                                   "selector": selector,
                                   "in_window": x <= sx < x + width and z <= sz < z + height})
            previous, previous_x = index, sx
            index = number(ram, p + 16, 2)
    if len(seen) != sum(counts):
        raise ValueError("Unlinked live slots")
    differences = sum(a != b for a, b in zip(dgn[start + grid:start + grid + 32768],
                                           ram[live_grid:live_grid + 32768]))
    return {"window": [x, z, width, height], "grid_byte_differences": differences,
            "textures": textures, "in_window": sum(t["in_window"] for t in textures),
            "procedural": procedural,
            "procedural_in_window": sum(t["in_window"] for t in procedural)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dgn", type=Path, required=True)
    parser.add_argument("ram", type=Path, nargs="+")
    args = parser.parse_args()
    dgn = args.dgn.read_bytes()
    for path in args.ram:
        ram = path.read_bytes()
        result = inspect(dgn, ram)
        result.update(path=str(path), ram_sha256=hashlib.sha256(ram).hexdigest(),
                      dgn_sha256=hashlib.sha256(dgn).hexdigest())
        print(json.dumps(result, separators=(",", ":")))


if __name__ == "__main__":
    main()
