#!/usr/bin/env python3
"""Check a private PC34 D2 vertical state-2 capture against G247/C696."""

import argparse
from PIL import Image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source_panel_ppm", help="private decoded G247 panel")
    parser.add_argument("emulator_viewport_png", help="private 224x136 DOSBox-X crop")
    args = parser.parse_args()
    panel = Image.open(args.source_panel_ppm).convert("RGB")
    viewport = Image.open(args.emulator_viewport_png).convert("RGB")
    if panel.size != (64, 61) or viewport.size != (224, 136):
        raise SystemExit("unexpected PC34 D2 source or viewport dimensions")
    # Authenticated C696 D2C vertical state 2: parent x80,y24,w64,h59;
    # F0635 bottom-anchors 64x61 G247 at y=-5 and clips source y29..60.
    opaque = matched = 0
    for y in range(32):
        for x in range(64):
            rgb = panel.getpixel((x, 29 + y))
            if rgb == (219, 146, 109):
                continue  # PC34 transparent palette index 10.
            opaque += 1
            matched += viewport.getpixel((80 + x, 24 + y)) == rgb
    print(f"D2 vertical state-2 opaque source pixels: {matched}/{opaque}")
    if matched != 1032 or opaque != 1032:
        raise SystemExit("D2 original viewport is not the authenticated state-2 panel")


if __name__ == "__main__":
    main()
