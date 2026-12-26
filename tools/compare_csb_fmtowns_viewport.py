#!/usr/bin/env python3
"""Compare a native 224x136 index buffer with a Tsugaru screenshot."""

import argparse
from pathlib import Path

from PIL import Image


def dungeon_palette(executable, light):
    # F31 G8151_LIGHT0..G8156_LIGHT5, with register numbers and RGB6.
    signature = bytes.fromhex("10 00 00 00 11 1b 1b 1b 12 24 24 24 13 1b 09 00")
    row_size = 17 * 4
    for offset in range(len(executable) - 6 * row_size + 1):
        if not executable.startswith(signature, offset):
            continue
        rows = [executable[offset + i * row_size:offset + (i + 1) * row_size]
                for i in range(6)]
        valid = True
        for level, row in enumerate(rows):
            for slot in range(16):
                register = 0x18 if level == 3 and slot == 7 else 0x10 + slot
                if row[slot * 4] != register or max(row[slot * 4 + 1:slot * 4 + 4]) > 63:
                    valid = False
            if row[64:68] != b"\xff\x00\x00\x00":
                valid = False
        if valid:
            palette = [(0, 0, 0)] * 16
            for slot in range(16):
                entry = rows[light][slot * 4:slot * 4 + 4]
                # Tsugaru capture comparison uses the upper four RGB6 bits.
                palette[entry[0] - 0x10] = tuple((c >> 2) * 17 for c in entry[1:])
            return palette
    raise ValueError("Verified F31 dungeon palette table not found")


def capture_origin(layout, scale):
    # ReDMCSB C007 coordinates in the 320x200 image. Tsugaru adds a
    # 40-pixel border above the image at 2x capture scale.
    native_y = {"f31e": 33, "f31j": 31}[layout]
    return (0, (native_y + 20) * scale)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, required=True)
    parser.add_argument("--indexed", type=Path, required=True,
                        help="Raw viewport, one byte per pixel, row-major")
    parser.add_argument("--reference", type=Path, required=True)
    parser.add_argument("--light", type=int, choices=range(6), default=0)
    parser.add_argument("--capture-layout", choices=("f31e", "f31j"), default="f31e",
                        help="Tsugaru 320x200 image layout with vertical border")
    parser.add_argument("--origin", type=int, nargs=2,
                        help="Override the capture origin in pixels")
    parser.add_argument("--scale", type=int, default=2)
    args = parser.parse_args()
    if args.scale < 1:
        parser.error("scale must be positive")
    indices = args.indexed.read_bytes()
    if len(indices) != 224 * 136 or any(i > 15 for i in indices):
        parser.error("indexed input must contain 224x136 four-bit indices")
    # LIGHT3 writes register 0x18 twice and leaves 0x17 unchanged.
    # A standalone executable table cannot establish its previous value.
    if args.light == 3 and 7 in indices:
        parser.error("LIGHT3 uses register 7 without defining its previous value")
    palette = dungeon_palette(args.executable.read_bytes(), args.light)
    x, y = args.origin or capture_origin(args.capture_layout, args.scale)
    reference = Image.open(args.reference).convert("RGB")
    if x < 0 or y < 0 or x + 224 * args.scale > reference.width or y + 136 * args.scale > reference.height:
        parser.error("viewport lies outside the reference image")
    pixels = reference.load()
    mismatches = []
    for row in range(136):
        for col in range(224):
            if pixels[x + col * args.scale, y + row * args.scale] != palette[indices[row * 224 + col]]:
                mismatches.append((col, row))
    print(f"Different pixels: {len(mismatches)}/30464")
    if mismatches:
        print(f"Bounds: {min(p[0] for p in mismatches)},{min(p[1] for p in mismatches)}"
              f"..{max(p[0] for p in mismatches)},{max(p[1] for p in mismatches)}")
    return int(bool(mismatches))


if __name__ == "__main__":
    raise SystemExit(main())
