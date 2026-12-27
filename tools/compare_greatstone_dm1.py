#!/usr/bin/env python3
"""Compare Greatstone DM1 PNGs in memory using the HTTP indexes.

Requires Pillow. This optional reference check makes one request per image.
"""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from html.parser import HTMLParser
from io import BytesIO
import re
from urllib.parse import quote
from urllib.request import urlopen

from PIL import Image


class ImageIndex(HTMLParser):
    def __init__(self):
        super().__init__()
        self.images = {}

    def handle_starttag(self, tag, attrs):
        if tag.lower() != "img":
            return
        src = dict(attrs).get("src", "")
        match = re.match(r"(\d{4})\.IMG[13]", src, re.IGNORECASE)
        if match:
            self.images[int(match[1])] = src


def fetch(url):
    with urlopen(url, timeout=30) as response:
        return response.read()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--group", choices=("creatures", "floor"), default="creatures")
    args = parser.parse_args()
    roots = [
        f"http://greatstone.free.fr/dm/db_data/{edition}/graphics.dat/"
        for edition in ("dm_pc_34", "dm_amiga_22_en", "dm_atari_12_en_stx")
    ]
    indexes = []
    for root in roots:
        index = ImageIndex()
        index.feed(fetch(root + "graphics.dat.html").decode("utf-8-sig"))
        indexes.append(index.images)
    first, last = (584, 670) if args.group == "creatures" else (498, 583)

    def load(key):
        platform, pc_id = key
        image_id = pc_id - (138 if platform else 0)
        name = indexes[platform][image_id]
        with Image.open(BytesIO(fetch(roots[platform] + quote(name, safe="")))) as image:
            rgba = image.convert("RGBA")
            return key, (rgba.size, rgba.tobytes())

    keys = [(platform, image_id) for image_id in range(first, last + 1)
            for platform in range(3)]
    with ThreadPoolExecutor(max_workers=4) as pool:
        images = dict(pool.map(load, keys))
    for platform, label in ((1, "Amiga"), (2, "Atari ST")):
        counts = Counter()
        for image_id in range(first, last + 1):
            counts["identical" if images[0, image_id] == images[platform, image_id]
                   else "different"] += 1
        print(f"PC 3.4 vs {label}: {counts['identical']} identical, "
              f"{counts['different']} different (dimensions and RGBA)")
    counts = Counter(
        "identical" if images[1, image_id] == images[2, image_id] else "different"
        for image_id in range(first, last + 1)
    )
    print(f"Amiga vs Atari ST: {counts['identical']} identical, "
          f"{counts['different']} different (dimensions and RGBA)")


if __name__ == "__main__":
    main()
