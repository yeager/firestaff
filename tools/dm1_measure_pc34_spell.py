#!/usr/bin/env python3
"""Measure PC34 spell pixels against a clean DOSBox-X Hall capture.

Supply an empty view followed by one or more matching views of a spell.
Output uses absolute 320x200 coordinates. The C regression checks the same
row-major (x, y, red, green, blue) tuples with 32-bit FNV-1a.
"""
import argparse
from pathlib import Path

from PIL import Image


def viewport(path):
    with Image.open(path) as image:
        if image.size != (640, 400):
            raise ValueError(f"{path} requires a 640x400 DOSBox-X capture")
        rgb = image.convert("RGB")
        return {(x, y): rgb.getpixel((x * 2, y * 2))
                for y in range(33, 169) for x in range(224)}


def measure(clean, frame):
    samples = [(x, y, *colour) for (x, y), colour in frame.items()
               if clean[x, y] != colour]
    if not samples:
        return "unchanged"
    checksum = 2166136261
    for sample in samples:
        for byte in sample:
            checksum = ((checksum ^ byte) * 16777619) & 0xFFFFFFFF
    xs, ys, *_ = zip(*samples)
    return (f"{len(samples)} pixels ({min(xs)},{min(ys)})-({max(xs)},{max(ys)}) "
            f"{checksum:08x}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("clean", type=Path)
    parser.add_argument("frames", nargs="+", type=Path)
    args = parser.parse_args()
    clean = viewport(args.clean)
    for path in args.frames:
        print(path.name, measure(clean, viewport(path)))


if __name__ == "__main__":
    main()
