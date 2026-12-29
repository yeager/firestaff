#!/usr/bin/env python3
"""Compare locally rendered creature silhouettes with original pose images."""

import argparse
import json
from pathlib import Path

from PIL import Image, ImageChops

VIEWS = ("front", "side", "rear", "attack")


def decode_rgba(image, palette=None):
    """Apply an explicitly supplied edition palette to indexed source pixels."""
    if palette is None:
        return image.convert("RGBA")
    if image.mode != "P" or palette.mode != "P" or palette.getpalette() is None:
        raise ValueError("Palette overrides require indexed source and palette PNGs")
    indexed = image.copy()
    indexed.putpalette(palette.getpalette())
    return indexed.convert("RGBA")


def silhouette(image, threshold):
    return image.getchannel("A").point(
        lambda alpha: 255 if alpha >= threshold else 0)


def color_error(original, rendered, threshold):
    """Mean linear RGB error on overlapping pixels of aligned unlit images."""
    if original.size != rendered.size:
        raise ValueError("Color frames must have the same dimensions")
    def linear(channel):
        value = channel / 255
        return value / 12.92 if value <= 0.04045 else ((value + 0.055) / 1.055) ** 2.4
    table = [linear(value) for value in range(256)]
    error, count = 0.0, 0
    def pixels(image):
        return image.get_flattened_data() if hasattr(image, "get_flattened_data") else image.getdata()
    for a, b in zip(pixels(original), pixels(rendered)):
        if a[3] < threshold or b[3] < threshold:
            continue
        error += sum(abs(table[a[c]] - table[b[c]]) for c in range(3))
        count += 1
    return {"linear_rgb_mae": error / (3 * count) if count else None,
            "overlap_pixels": count}


def compare(original, rendered):
    if original.size != rendered.size:
        raise ValueError(f"Frame sizes differ {original.size} and {rendered.size}")
    count = lambda mask: mask.histogram()[255]
    source = count(original)
    if not source:
        raise ValueError("Original silhouette is empty")
    overlap = count(ImageChops.darker(original, rendered))
    rendered_count = count(rendered)
    union = source + rendered_count - overlap
    return {"iou": overlap / union, "source_pixels": source,
            "missing_pixels": source - overlap,
            "extra_pixels": rendered_count - overlap}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--view", action="append", nargs=3, default=[],
                        metavar=("VIEW", "ORIGINAL", "RENDER"))
    parser.add_argument("--unavailable", action="append", choices=VIEWS, default=[])
    parser.add_argument("--alpha-threshold", type=int, default=128)
    parser.add_argument("--min-iou", type=float)
    parser.add_argument("--color", action="store_true", help="compare aligned unlit RGB")
    parser.add_argument("--palette", action="append", nargs=2, default=[],
                        metavar=("VIEW", "INDEXED_PALETTE_PNG"))
    args = parser.parse_args()
    if not 1 <= args.alpha_threshold <= 255:
        parser.error("Alpha threshold must be between 1 and 255")
    if args.min_iou is not None and not 0 <= args.min_iou <= 1:
        parser.error("Minimum IoU must be between 0 and 1")
    names = [view for view, _, _ in args.view] + args.unavailable
    if set(names) != set(VIEWS) or len(names) != len(VIEWS):
        parser.error("Account for each view once using --view or --unavailable")
    if "front" in args.unavailable:
        parser.error("A front reference is required")
    palettes = dict(args.palette)
    if len(palettes) != len(args.palette) or not set(palettes) <= {v for v, _, _ in args.view}:
        parser.error("Palette overrides must name distinct supplied views")
    if palettes and not args.color:
        parser.error("Palette overrides require --color")
    results = {view: {"status": "unavailable"} for view in args.unavailable}
    try:
        for view, original, rendered in args.view:
            with Image.open(Path(original)) as source, Image.open(Path(rendered)) as target:
                if view in palettes:
                    with Image.open(palettes[view]) as palette:
                        source_rgba = decode_rgba(source, palette)
                else:
                    source_rgba = decode_rgba(source)
                target_rgba = decode_rgba(target)
            results[view] = compare(silhouette(source_rgba, args.alpha_threshold),
                                    silhouette(target_rgba, args.alpha_threshold))
            if args.color:
                results[view].update(color_error(source_rgba, target_rgba, args.alpha_threshold))
    except (OSError, ValueError) as error:
        parser.error(str(error))
    print(json.dumps({view: results[view] for view in VIEWS}, indent=2))
    if args.min_iou is not None and any(
            results[view]["iou"] < args.min_iou for view, _, _ in args.view):
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
