#!/usr/bin/env python3
"""Compare private original PC34 D1C partial captures with source panel pixels.

Arguments are diagnostic files created locally; no original artwork is stored
in the repository. Requires Pillow. The captured pose/state must be established
separately by the input route and the source raw-square receipt.
"""

import argparse
from PIL import Image, ImageChops

PALETTE_LIGHT0 = (
    (0, 0, 0), (109, 109, 109), (146, 146, 146), (109, 36, 0),
    (0, 219, 219), (146, 73, 0), (0, 146, 0), (0, 219, 0),
    (255, 0, 0), (255, 182, 0), (219, 146, 109), (255, 255, 0),
    (73, 73, 73), (182, 182, 182), (0, 0, 255), (255, 255, 255),
)


def opaque_match(panel, frame, source_y, height):
    # C696 D1C parent C138=(64,15,96,87); F0635 type-4 vertical
    # state 3 selects source y21..87 (67 rows), state 1 y65..87 (23).
    opaque = match = 0
    for y in range(height):
        for x in range(96):
            rgb = panel.getpixel((x, source_y + y))
            if rgb != PALETTE_LIGHT0[10]:
                opaque += 1
                match += frame.getpixel((64 + x, 33 + 15 + y)) == rgb
    return match, opaque


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("panel_ppm", help="private fixture source-d1.ppm")
    parser.add_argument("state3_png", help="original DOSBox-X D1C state-3 frame")
    parser.add_argument("state1_png", help="original DOSBox-X D1C state-1 frame")
    parser.add_argument("open_png", help="original DOSBox-X open-door frame")
    parser.add_argument("classic_pgm", help="same-state Firestaff indexed frame")
    args = parser.parse_args()
    panel = Image.open(args.panel_ppm).convert("RGB")
    state3 = Image.open(args.state3_png).convert("RGB")
    state1 = Image.open(args.state1_png).convert("RGB")
    opened = Image.open(args.open_png).convert("RGB")
    classic_indexed = Image.open(args.classic_pgm).convert("L")
    if panel.size != (96, 88) or any(image.size != (320, 200) for image in
                                     (state3, state1, opened, classic_indexed)):
        raise SystemExit("unexpected source/capture dimensions")
    for name, image, source_y, height, expected in (
        ("state3", state3, 21, 67, 3339),
        ("state1", state1, 65, 23, 1015),
    ):
        matched, opaque = opaque_match(panel, image, source_y, height)
        print(f"{name} authenticated opaque source pixels: {matched}/{opaque}")
        if matched != expected or opaque != expected:
            raise SystemExit(f"{name} source-panel mismatch")
    changed = ImageChops.difference(state1, opened).getbbox()
    print(f"state1 to open changed bounds: {changed}")
    if changed != (64, 48, 160, 71):
        raise SystemExit("unexpected opening change bounds")
    classic = Image.new("RGB", classic_indexed.size)
    classic.putdata([PALETTE_LIGHT0[value & 15]
                     for value in classic_indexed.tobytes()])
    viewport = (0, 33, 224, 169)
    classic_bytes = classic.crop(viewport).tobytes()
    original_bytes = state3.crop(viewport).tobytes()
    differing = sum(classic_bytes[offset:offset+3] !=
                    original_bytes[offset:offset+3]
                    for offset in range(0, len(classic_bytes), 3))
    print(f"same-state classic/original viewport differing pixels: {differing}/30464")
    if differing:
        raise SystemExit("classic/original viewport mismatch")


if __name__ == "__main__":
    main()
