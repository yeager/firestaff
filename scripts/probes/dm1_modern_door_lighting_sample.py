#!/usr/bin/env python3
"""Diagnostic source-color sampling through the optional GL door fixture."""

import argparse
import math
from PIL import Image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source_panel_ppm")
    parser.add_argument("gpu_panel_ppm")
    parser.add_argument("--state3", action="store_true",
                        help="sample PC34 D1C vertical state 3 instead of closed")
    args = parser.parse_args()
    source = Image.open(args.source_panel_ppm).convert("RGB")
    gpu = Image.open(args.gpu_panel_ppm).convert("RGB")
    if source.size != (96, 88) or gpu.size != (448, 272):
        raise SystemExit("expected D1 G248 source and 448x272 GL fixture")
    # tests/test_dm1_modern_door_panel_gl.c: camera x4.5,z9.5, yaw0,
    # FOV1.1. dm1_modern_gl.c: door quad x5.5, u=.13..87, y=-.43..34.
    tan_half = math.tan(1.1 / 2)
    aspect = 448 / 272
    x_left = 224 * (1 - 0.37 / tan_half)
    x_right = 224 * (1 + 0.37 / tan_half)
    if args.state3:
        # C696 D1C closed y16..102; state3 clips source y21..87 to
        # viewport y15..81. The GL preview uses the same relative crop.
        world_top = 0.34 - 0.77 * (15 - 16) / 87
        world_bottom = 0.34 - 0.77 * (82 - 16) / 87
        source_y0, source_h = 21, 67
    else:
        world_top, world_bottom = 0.34, -0.43
        source_y0, source_h = 0, 88
    y_top = 136 * (1 - world_top * aspect / tan_half)
    y_bottom = 136 * (1 - world_bottom * aspect / tan_half)
    for color in ((146, 146, 146), (73, 73, 73)):
        samples = []
        for y in range(source_y0, source_y0 + source_h):
            for x in range(96):
                if source.getpixel((x, y)) != color:
                    continue
                gx = int(x_left + (x + .5) * (x_right - x_left) / 96)
                gy = int(y_top + (y - source_y0 + .5) *
                         (y_bottom - y_top) / source_h)
                if 0 <= gx < 448 and 0 <= gy < 272:
                    samples.append(gpu.getpixel((gx, gy)))
        if not samples:
            raise SystemExit(f"no samples for source color {color}")
        samples.sort(key=sum)
        print(f"source {color}: {len(samples)} projected samples, "
              f"GPU displayed median {samples[len(samples) // 2]}")


if __name__ == "__main__":
    main()
