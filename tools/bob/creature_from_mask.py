#!/usr/bin/env python3
"""Generate a Bob volume study from a locally supplied transparent creature PNG.

The input must already have the correct source palette and transparency.
This authoring tool never downloads or embeds game data in the repository.
"""
import argparse
import json
from collections import Counter
from pathlib import Path

from PIL import Image


def contours(mask, width, height):
    edges = set()
    for y in range(height):
        for x in range(width):
            if not mask[y * width + x]:
                continue
            if y == 0 or not mask[(y - 1) * width + x]:
                edges.add(((x, y), (x + 1, y)))
            if x == width - 1 or not mask[y * width + x + 1]:
                edges.add(((x + 1, y), (x + 1, y + 1)))
            if y == height - 1 or not mask[(y + 1) * width + x]:
                edges.add(((x + 1, y + 1), (x, y + 1)))
            if x == 0 or not mask[y * width + x - 1]:
                edges.add(((x, y + 1), (x, y)))
    loops = []
    while edges:
        start, point = min(edges)
        edges.remove((start, point))
        loop = [start]
        previous = start
        while point != start:
            loop.append(point)
            direction = (point[0] - previous[0], point[1] - previous[1])
            candidates = [b for a, b in edges if a == point]
            if not candidates:
                raise ValueError("Open silhouette contour")
            # At diagonal contacts, keep the occupied pixel on the right.
            def turn(b):
                dx, dy = b[0] - point[0], b[1] - point[1]
                cross = direction[0] * dy - direction[1] * dx
                dot = direction[0] * dx + direction[1] * dy
                return (0 if cross > 0 else 1 if dot > 0 else 2 if cross < 0 else 3, b)
            following = min(candidates, key=turn)
            edges.remove((point, following))
            previous, point = point, following
        simple = []
        for i, p in enumerate(loop):
            a, b = loop[i - 1], loop[(i + 1) % len(loop)]
            if (p[0] - a[0]) * (b[1] - p[1]) != (p[1] - a[1]) * (b[0] - p[0]):
                simple.append(p)
        if len(simple) >= 3:
            loops.append(simple)
    return loops


def area(loop):
    return sum(a[0] * b[1] - b[0] * a[1]
               for a, b in zip(loop, loop[1:] + loop[:1])) * 0.5


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("image", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--height", type=float, default=0.9)
    parser.add_argument("--depth", type=float, default=0.18)
    args = parser.parse_args()
    if args.height <= 0 or args.depth <= 0:
        parser.error("Height and depth must be positive")
    image = Image.open(args.image).convert("RGBA")
    width, height = image.size
    if width > 1024 or height > 1024:
        parser.error("Use a source frame no larger than 1024 pixels per side")
    mask = [pixel[3] >= 128 for pixel in (image.get_flattened_data()
            if hasattr(image, "get_flattened_data") else image.getdata())]
    loops = contours(mask, width, height)
    outer = [loop for loop in loops if area(loop) > 0]
    if not outer:
        parser.error("The image has no opaque silhouette")
    # Bob interprets nested loops as holes and disconnected loops as solids.
    scale = args.height / height
    def sketch_for(selected):
        loops = contours(selected, width, height)
        sketches = []
        for loop in sorted(loops, key=lambda x: abs(area(x)), reverse=True):
            sketches.append([[round((x - width / 2) * scale, 6),
                              round((height - y) * scale, 6)]
                             for x, y in reversed(loop)])
        return json.dumps(sketches)

    lines = ["# Local source silhouette study. Z is up in Bob."]
    half = args.depth / 2
    lines.append(f"_body = extrude2d({sketch_for(mask)}, {-half}, {half})"
                 ' | rot(90, 0, 0) | mat("clay", color=(0.12, 0.09, 0.06), roughness=0.8)')
    pixels = list(image.get_flattened_data() if hasattr(image, "get_flattened_data")
                  else image.getdata())
    colors = Counter(pixel[:3] for pixel, occupied in zip(pixels, mask) if occupied)
    if len(colors) > 64:
        parser.error("Use a source palette with at most 64 opaque colors")
    parts = ["_body"]
    for i, (color, _) in enumerate(colors.most_common()):
        selected = [occupied and pixel[:3] == color
                    for pixel, occupied in zip(pixels, mask)]
        name = f"color_{i}"
        rgb = tuple(round(c / 255, 5) for c in color)
        lines.append(f"{name} = extrude2d({sketch_for(selected)}, {half}, {half + 0.001})"
                     f' | rot(90, 0, 0) | mat("clay", color={rgb}, roughness=0.8)')
        parts.append(name)
    lines.append("creature = join([" + ", ".join(parts) + "])")
    lines.append("camera((1.5, -2, 1.3), (0, 0, 0.45), fov=35)")
    args.output.write_text("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
