#!/usr/bin/env python3
"""Locate retail STABG panels in a Ymir NBG2 dump with the captured layout."""
import argparse
import hashlib
from pathlib import Path

from verify_nexus_stabg_nbg2_maps import be16, be32


def source_panels(source):
    cursor = 32
    offsets = []
    while be32(source, cursor):
        offsets.append(be32(source, cursor))
        cursor += 4
    cursor += 4
    tiles = be32(source, 24)
    panels = []
    for index in range(1, 9):
        start = cursor + offsets[index] - 48
        if (be16(source, start), be16(source, start + 2)) != (8, 6):
            raise SystemExit("Unexpected STABG panel dimensions")
        cells = []
        for cell_index in range(48):
            cell = be16(source, start + 4 + cell_index * 2)
            address = tiles + ((cell >> 1) & 0x7ff) * 64
            tile = source[address:address + 64]
            if cell & 0x4000:
                tile = b"".join(tile[y:y + 8][::-1] for y in range(0, 64, 8))
            cells.append(tile)
        panels.append(cells)
    return panels


def inspect(source, dumps):
    vram = (dumps / "vdp2-vram.bin").read_bytes()
    cram = (dumps / "vdp2-cram.bin").read_bytes()
    regs = (dumps / "vdp2-registers.bin").read_bytes()
    for offset, value in ((0x20, 7), (0x2a, 2), (0x34, 0), (0x3a, 0),
                          (0x3c, 0), (0x48, 0x1818), (0x4a, 0x1818)):
        if be16(regs, offset) != value:
            raise SystemExit(f"Unsupported NBG2 layout at register {offset:#x}")
    if len(vram) != 0x80000 or len(cram) < 512:
        raise SystemExit("Unexpected VDP2 memory sizes")
    cells = []
    for index in range(64 * 64):
        address = 0x60000 + index * 4
        attr = be16(vram, address)
        tile_address = (be16(vram, address + 2) & 0x7fff) << 5
        if attr & 0x70:
            cells.append(None)
            continue
        rows = []
        for y in range(8):
            sy = 7 - y if attr & 0x8000 else y
            row = bytes(vram[(tile_address + sy * 8 + x) & 0x7ffff] for x in range(8))
            rows.append(row[::-1] if attr & 0x4000 else row)
        cells.append(b"".join(rows))
    palette = be32(source, 16)
    matches = []
    for index, panel in enumerate(source_panels(source), 1):
        used = set(b"".join(panel))
        if any(source[palette + i * 2:palette + i * 2 + 2][::-1] !=
               cram[i * 2:i * 2 + 2] for i in used):
            continue
        for y in range(59):
            for x in range(57):
                if all(cells[(y + j // 8) * 64 + x + j % 8] == tile
                       for j, tile in enumerate(panel)):
                    matches.append((index, x, y))
    return matches


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stabg", type=Path)
    parser.add_argument("dumps", type=Path)
    args = parser.parse_args()
    source = args.stabg.read_bytes()
    if hashlib.md5(source).hexdigest() != "e77d4dd48dd280ec299cfc8ee8851114":
        raise SystemExit("STABG source is not the catalogued retail member")
    matches = inspect(source, args.dumps)
    for index, x, y in matches:
        print(f"map={index} NBG2 cell=({x},{y})")
    print(f"Exact panel matches: {len(matches)}")


if __name__ == "__main__":
    main()
