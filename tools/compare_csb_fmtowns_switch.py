#!/usr/bin/env python3
"""Compare a local Tsugaru switch-menu capture with the source renderer."""
import argparse
import io
import subprocess
import sys

from PIL import Image


def compare(frame, capture, origin, scale):
    """Count native pixels with any mismatching physical sample."""
    x0, y0 = origin
    if scale < 1 or x0 < 0 or y0 < 0:
        raise ValueError("origin and scale must describe a positive crop")
    width, height = frame.size
    if x0 + width * scale > capture.width or y0 + height * scale > capture.height:
        raise ValueError("capture does not contain the requested crop")
    expected = frame.convert("RGB").load()
    actual = capture.convert("RGB").load()
    count = 0
    bounds = None
    for y in range(height):
        for x in range(width):
            if any(actual[x0 + x * scale + dx, y0 + y * scale + dy] != expected[x, y]
                   for dy in range(scale) for dx in range(scale)):
                count += 1
                if bounds is None:
                    bounds = [x, y, x + 1, y + 1]
                else:
                    bounds = [min(bounds[0], x), min(bounds[1], y),
                              max(bounds[2], x + 1), max(bounds[3], y + 1)]
    return count, bounds


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", required=True, help="built switch test executable")
    parser.add_argument("--executable", required=True, help="local SWITCHTW.EXP")
    parser.add_argument("--reference", required=True, help="local lossless Tsugaru capture")
    parser.add_argument("--language", choices=("ja", "en"), required=True)
    parser.add_argument("--button", choices=("none", "0", "1", "2", "3"), required=True)
    parser.add_argument("--origin", type=int, nargs=2, default=(0, 40), metavar=("X", "Y"))
    parser.add_argument("--scale", type=int, default=2)
    args = parser.parse_args()
    try:
        result = subprocess.run([args.probe, "--dump-frame", args.executable,
                                 args.language, args.button], check=True, capture_output=True)
        with Image.open(io.BytesIO(result.stdout)) as frame, Image.open(args.reference) as capture:
            count, bounds = compare(frame, capture, args.origin, args.scale)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"comparison failed: {error}", file=sys.stderr)
        return 2
    print(f"mismatching native pixels: {count}; bounds (exclusive): {bounds}")
    return int(count != 0)


if __name__ == "__main__":
    sys.exit(main())
