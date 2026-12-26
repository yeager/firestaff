#!/usr/bin/env python3
"""Build a linear PFM lighting study from the generated dungeon panorama."""
from pathlib import Path
import math
import struct
import sys

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets-v2/environment/shared-dungeon-hdri-v1"
WIDTH, HEIGHT = 256, 128


def linear(value):
    x = value / 255.0
    return x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4


def build():
    with Image.open(PACK / "dungeon-panorama.png") as source:
        image = source.convert("RGB").resize((WIDTH, HEIGHT), Image.Resampling.LANCZOS)
    pixels = []
    for r, g, b in image.getdata():
        # Warm, bright pixels receive an artistic emissive boost. These are
        # estimated radiances, not measurements of a real light source.
        warmth = max(0.0, min(1.0, (r - b - 20) / 95.0))
        brightness = max(0.0, min(1.0, (max(r, g, b) - 100) / 130.0))
        gain = 1.0 + 31.0 * warmth ** 2 * brightness ** 2
        pixels.append([linear(c) * gain for c in (r, g, b)])
    # Blend longitude boundaries in linear light for repeat addressing.
    for y in range(HEIGHT):
        for x in range(8):
            a, b = y * WIDTH + x, y * WIDTH + WIDTH - 1 - x
            weight = (1 + math.cos(math.pi * x / 8)) / 4
            left, right = pixels[a][:], pixels[b][:]
            pixels[a] = [l * (1 - weight) + r * weight for l, r in zip(left, right)]
            pixels[b] = [r * (1 - weight) + l * weight for l, r in zip(left, right)]
    output = bytearray(b"PF\n256 128\n-1.0\n")
    for y in range(HEIGHT - 1, -1, -1):
        for x in range(WIDTH):
            output.extend(struct.pack("<fff", *pixels[y * WIDTH + x]))
    return bytes(output)


if __name__ == "__main__":
    data = build()
    path = PACK / "dungeon-light.pfm"
    if "--verify" in sys.argv[1:]:
        if path.read_bytes() != data:
            raise SystemExit("HDR lighting output differs")
        print("Shared dungeon HDR lighting verified.")
    else:
        path.write_bytes(data)
