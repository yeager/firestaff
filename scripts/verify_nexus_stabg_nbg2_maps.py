#!/usr/bin/env python3
"""Verify two STABG panel maps against the pinned Ymir frame-300 NBG2 plane."""
import argparse
import hashlib
from pathlib import Path

CAPTURE_HASHES = {
    "vdp2-vram.bin": "6a5660371b4814156efdb6d62f80b884b2515b1014b075366666aa1d071dd711",
    "vdp2-cram.bin": "faf2c8f3adbd4d89a562e28b744f772683cbbc822e0413e2088298a51a35f85a",
    "vdp2-registers.bin": "e26d0632deaad24ae9672eff670536749cf86ae34fdf39b7ad8e06999ee9d607",
}
FOUR_PANEL_HASHES = {
    "vdp2-vram.bin": "148eebc95b80465a278b7f6d9c1025ee378ec6d288563de3e52ba8af986d94cc",
    "vdp2-cram.bin": "f97f5ebf7bcfab263514895097ec40e6c5dca6dd91fe878f1691e9f204d8515d",
    "vdp2-registers.bin": "308b3c23bb1db102d3833801a836f0141540fe0870069abb37d2041e57f9b555",
}


def be16(data, offset):
    return int.from_bytes(data[offset:offset + 2], "big")


def be32(data, offset):
    return int.from_bytes(data[offset:offset + 4], "big")


def verify_capture(source, dumps, hashes, panels):
    capture = {}
    for name, expected in hashes.items():
        data = (dumps / name).read_bytes()
        if hashlib.sha256(data).hexdigest() != expected:
            raise SystemExit(f"Unexpected capture hash for {name}")
        capture[name] = data
    vram = capture["vdp2-vram.bin"]
    cram = capture["vdp2-cram.bin"]
    regs = capture["vdp2-registers.bin"]
    for offset, value in ((0x20, 7), (0x2a, 2), (0x34, 0), (0x3a, 0),
                          (0x3c, 0), (0x48, 0x1818), (0x4a, 0x1818)):
        if be16(regs, offset) != value:
            raise SystemExit(f"Unexpected NBG2 register at {offset:#x}")

    directory = 32
    offsets = []
    while be32(source, directory):
        offsets.append(be32(source, directory))
        directory += 4
    directory += 4
    palette = be32(source, 16)
    tiles = be32(source, 24)
    for map_index, cell_x, cell_y in panels:
        start = directory + offsets[map_index] - 48
        width, height = be16(source, start), be16(source, start + 2)
        if (width, height) != (8, 6):
            raise SystemExit("Unexpected panel dimensions")
        used = set()
        for y in range(height):
            for x in range(width):
                cell = be16(source, start + 4 + 2 * (y * width + x))
                tile = (cell // 2) & 0x7ff
                source_tile = tiles + tile * 64
                pnd = 0x60000 + 4 * ((cell_y + y) * 64 + cell_x + x)
                attr = be16(vram, pnd)
                address = (be16(vram, pnd + 2) & 0x7fff) << 5
                if attr & 0x70:
                    raise SystemExit("Unexpected NBG2 palette bank")
                for py in range(8):
                    for px in range(8):
                        expected = source[source_tile + py * 8 +
                                          (7 - px if cell & 0x4000 else px)]
                        actual = vram[(address + (7 - py if attr & 0x8000 else py) * 8 +
                                       (7 - px if attr & 0x4000 else px)) & 0x7ffff]
                        if actual != expected:
                            raise SystemExit(f"Map {map_index} differs at cell {x},{y}")
                        used.add(expected)
        for index in used:
            if source[palette + index * 2:palette + index * 2 + 2][::-1] != cram[index * 2:index * 2 + 2]:
                raise SystemExit(f"Map {map_index} palette entry {index} differs")
        print(f"PASS map={map_index} NBG2 cell={cell_x},{cell_y} "
              f"tiles={width * height} palette_entries={len(used)}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stabg", type=Path)
    parser.add_argument("capture_dumps", type=Path)
    parser.add_argument("--four-panel-dumps", type=Path)
    args = parser.parse_args()
    source = args.stabg.read_bytes()
    if hashlib.md5(source).hexdigest() != "e77d4dd48dd280ec299cfc8ee8851114":
        raise SystemExit("STABG source is not the catalogued retail member")
    verify_capture(source, args.capture_dumps, CAPTURE_HASHES, ((1, 1, 0), (6, 9, 0)))
    if args.four_panel_dumps:
        verify_capture(source, args.four_panel_dumps, FOUR_PANEL_HASHES,
                       ((1, 1, 0), (6, 9, 0), (7, 17, 0), (8, 25, 0)))
    print("Capture-plane join only. Live champion-slot selection remains unproven.")


if __name__ == "__main__":
    main()
