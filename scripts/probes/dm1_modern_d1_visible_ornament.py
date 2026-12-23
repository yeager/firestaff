#!/usr/bin/env python3
"""Count original PC34 D3C ornament pixels visible through a D1 grate.

Inputs are private same-pose 640x400 source EPX and 448x272 GPU panel mask
captures. The source route and bitmap receipt must be authenticated separately.
"""

import argparse
from PIL import Image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source_frame")
    parser.add_argument("panel_mask")
    parser.add_argument("--ornament-mask", help="optional hidden GL fixture mask")
    args = parser.parse_args()
    source = Image.open(args.source_frame).convert("RGB")
    mask = Image.open(args.panel_mask).convert("L")
    if source.size != (640, 400) or mask.size != (448, 272):
        raise SystemExit("unexpected D1 capture dimensions")
    # Original F0118 D3C ornament G332 is placed at native screen
    # (92,72,40,22), doubled by V2.2. The source LIGHT0 dark-orange
    # palette entry is unique to this ornament in its upper 22 rows.
    visible = 0
    for y in range(144, 166):
        for x in range(184, 264):
            if source.getpixel((x, y)) == (109, 36, 0) and \
                    mask.getpixel((x, y - 66)) == 0:
                visible += 1
    print(f"source D3C ornament pixels outside D1 panel mask: {visible}")
    if visible != 281:
        raise SystemExit("D1 visible ornament receipt changed")
    if args.ornament_mask:
        ornament = Image.open(args.ornament_mask).convert("L")
        if ornament.size != mask.size:
            raise SystemExit("unexpected ornament mask dimensions")
        covered = sum(
            source.getpixel((x, y)) == (109, 36, 0) and
            mask.getpixel((x, y - 66)) == 0 and
            ornament.getpixel((x, y - 66)) != 0
            for y in range(144, 166) for x in range(184, 264)
        )
        print(f"source visible ornament pixels covered by GL: {covered}/{visible}")
        if covered != 271:
            raise SystemExit("D3C fixture ornament coverage changed")


if __name__ == "__main__":
    main()
