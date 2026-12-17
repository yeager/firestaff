#!/usr/bin/env python3
"""Identify STABG panels in a 640x448 Ymir screenshot (requires Pillow)."""
import argparse
import hashlib
from pathlib import Path

from PIL import Image

from inspect_nexus_stabg_nbg2_panels import be32, source_panels


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stabg", type=Path)
    parser.add_argument("screenshot", type=Path)
    parser.add_argument("--sha256", required=True, help="Expected screenshot SHA-256")
    parser.add_argument("--maps", help="Expected comma-separated map numbers in slot order")
    args = parser.parse_args()
    source = args.stabg.read_bytes()
    if hashlib.md5(source).hexdigest() != "e77d4dd48dd280ec299cfc8ee8851114":
        raise SystemExit("Unexpected STABG source")
    if hashlib.sha256(args.screenshot.read_bytes()).hexdigest() != args.sha256.lower():
        raise SystemExit("Unexpected screenshot SHA-256")
    panels = source_panels(source)
    offset = be32(source, 16)
    palette = [tuple(((int.from_bytes(source[offset + 2*i:offset + 2*i + 2], "little")
                       >> shift) & 31) << 3 for shift in (0, 5, 10)) for i in range(256)]
    selected = []
    with Image.open(args.screenshot) as image:
        if image.size != (640, 448):
            raise SystemExit("Expected a native 2x Ymir screenshot")
        image = image.convert("RGB")
        for slot in range(4):
            scores = []
            for panel in panels:
                matches = total = 0
                for y in range(48):
                    for x in range(64):
                        index = panel[(y // 8) * 8 + x // 8][(y % 8) * 8 + x % 8]
                        if index:
                            total += 1
                            matches += image.getpixel((2 * (8 + slot * 64 + x) + 1,
                                                       2 * y + 1)) == palette[index]
                scores.append(matches / total if total else 0)
            ranked = sorted(range(8), key=scores.__getitem__, reverse=True)
            best, second = ranked[:2]
            if scores[best] < 0.70 or scores[best] - scores[second] < 0.10:
                raise SystemExit(f"Ambiguous panel at slot {slot}: {scores}")
            selected.append(best + 1)
            print(f"slot={slot} map={best + 1} match={scores[best]:.3f}")
    if args.maps and selected != [int(value) for value in args.maps.split(",")]:
        raise SystemExit(f"Unexpected panel maps: {selected}")


if __name__ == "__main__":
    main()
