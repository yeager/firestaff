#!/usr/bin/env python3
"""Check STABG leader variants against the retained Ymir screenshots (Pillow)."""
import argparse
import hashlib
from pathlib import Path

from PIL import Image

from inspect_nexus_stabg_nbg2_panels import source_panels, be32


CAPTURES = (
    ("leader-after-right.png", "1d254c3ac7fb298fa9e545d40c07db4cfe2616c35710b08f3561a6738600bd8e", (1, 6, 7, 8)),
    ("leader-after-left.png", "4d70608e5a3ef430762cef824b434b833cae16c2c7518783f80e2548e16b446c", (5, 6, 7, 4)),
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stabg", type=Path)
    parser.add_argument("screenshots", type=Path)
    args = parser.parse_args()
    source = args.stabg.read_bytes()
    if hashlib.md5(source).hexdigest() != "e77d4dd48dd280ec299cfc8ee8851114":
        raise SystemExit("Unexpected STABG source")
    panels = source_panels(source)
    offset = be32(source, 16)
    palette = [tuple(((int.from_bytes(source[offset + i * 2:offset + i * 2 + 2],
                                      "little") >> shift) & 31) << 3
                     for shift in (0, 5, 10)) for i in range(256)]
    for name, digest, expected in CAPTURES:
        path = args.screenshots / name
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise SystemExit(f"Unexpected screenshot: {name}")
        with Image.open(path) as image:
            image = image.convert("RGB")
            for slot, expected_map in enumerate(expected):
                scores = []
                for panel in panels:
                    matches = total = 0
                    for y in range(48):
                        for x in range(64):
                            index = panel[(y // 8) * 8 + x // 8][(y % 8) * 8 + x % 8]
                            if not index:
                                continue
                            # Calibrated to the retained 1280x800 window captures.
                            sx = int(132.137 + (8 + slot * 64 + x + 0.5) * 3.16941)
                            sy = int(81.392 + (y + 0.5) * 3.36881)
                            matches += image.getpixel((sx, sy)) == palette[index]
                            total += 1
                    scores.append(matches / total if total else 0)
                ranked = sorted(range(8), key=scores.__getitem__, reverse=True)
                if ranked[0] + 1 != expected_map or scores[ranked[0]] < 0.70 or \
                        scores[ranked[0]] - scores[ranked[1]] < 0.10:
                    raise SystemExit(f"{name} slot {slot}: ambiguous matches {scores}")
                print(f"PASS {name} slot={slot} map={expected_map} match={scores[ranked[0]]:.3f}")
    print("The captures establish the first and fourth leader variants.")


if __name__ == "__main__":
    main()
