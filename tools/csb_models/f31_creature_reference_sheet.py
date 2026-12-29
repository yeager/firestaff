#!/usr/bin/env python3
"""Create private contact sheets from locally supplied F31 original graphics."""
import argparse
import json
from pathlib import Path
import subprocess

from PIL import Image, ImageDraw

# DUNVIEW.C G0219, DEFS.H M618. Views are in front, side, rear,
# attack order. A None entry denotes a view absent from the source.
CREATURES = [
    ("Scorpion", 0, 4, 13), ("Slime Devil", 4, 2, 11),
    ("Giggler", 6, 3, 11), ("Flying Eye", 10, 2, 4),
    ("Hellhound", 12, 4, 4), ("Ruster", 16, 3, 8),
    ("Screamer", 19, 2, 13), ("Rockpile", 21, 2, 4),
    ("Rive", 23, 2, 4), ("Stone Golem", 25, 4, 4),
    ("Mummy", 29, 4, 4), ("Black Flame", 33, 2, 4),
    ("Skeleton", 35, 4, 4), ("Couatl", 39, 4, 13),
    ("Vexirk", 43, 4, 4), ("Magenta Worm", 47, 4, 4),
    ("Trolin", 51, 4, 4), ("Giant Wasp", 55, 4, 4),
    ("Animated Armour", 59, 4, 4), ("Zytaz", 63, 4, 13),
    ("Water Elemental", 67, 2, 4), ("Oitu", 69, 4, 4),
    ("Demon", 73, 4, 4), ("Lord Chaos", 77, 4, 4),
    ("Red Dragon", 81, 4, 4), ("Lord Order", 85, 0, 4),
    ("Grey Lord", 86, 1, 4),
]

# Fixed owners used by the controlled Modern review fixture. F0093 is
# map dependent, so these are not universal creature palettes.
REVIEW_F0093 = {20: (0, 4, 5), 24: (0, 10, 11)}


def read_pam(path):
    header, pixels = path.read_bytes().split(b"ENDHDR\n", 1)
    fields = dict(line.split(maxsplit=1) for line in header.splitlines()[1:]
                  if b" " in line)
    width, height = int(fields[b"WIDTH"]), int(fields[b"HEIGHT"])
    if fields[b"DEPTH"] != b"4" or fields[b"MAXVAL"] != b"255":
        raise ValueError("Expected 8-bit RGBA PAM")
    return Image.frombytes("RGBA", (width, height), pixels)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--decoder", required=True, type=Path)
    parser.add_argument("--graphics", required=True, type=Path)
    parser.add_argument("--executable", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path,
                        help="Private directory outside the repository")
    parser.add_argument("--review-f0093", action="store_true",
                        help="Apply the controlled review's known map owners")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    manifest = []
    labels = ["Front", "Side", "Rear", "Attack"]
    for start in range(0, len(CREATURES), 9):
        sheet = Image.new("RGB", (880, 9 * 150 + 30), (24, 26, 30))
        draw = ImageDraw.Draw(sheet)
        for col, label in enumerate(labels):
            draw.text((160 + col * 180, 8), label, fill="white")
        for row, (name, offset, count, transparent) in enumerate(
                CREATURES[start:start + 9]):
            creature = start + row
            ids = [584 + offset + i for i in range(count)]
            if creature in (1, 3, 6, 7, 8, 11, 20):
                views = [ids[0], None, None, ids[1]]
            elif creature in (2, 5):
                views = [ids[0], ids[1], ids[2], None]
            elif count == 4:
                views = ids
            else:
                views = (ids + [None] * 4)[:4]
            record = {"type": creature, "name": name, "views": views,
                      "transparent_ink": transparent, "empty_records": []}
            replacement = REVIEW_F0093.get(creature) if args.review_f0093 else None
            if replacement:
                record["palette_replacement"] = list(replacement)
            manifest.append(record)
            y = 30 + row * 150
            draw.text((8, y + 8), f"C{creature:02d}", fill="white")
            draw.text((8, y + 25), name, fill="white")
            for col, graphic in enumerate(views):
                x = 155 + col * 180
                if graphic is None:
                    draw.text((x + 5, y + 10), "No native view", fill="gray")
                    continue
                path = args.output / f"G{graphic:03d}.pam"
                command = [str(args.decoder.resolve()), str(args.graphics),
                           str(args.executable), str(graphic),
                           str(transparent), str(path)]
                if replacement:
                    command.extend(["--f0093", *map(str, replacement)])
                subprocess.run(command, check=True)
                image = read_pam(path)
                if image.getchannel("A").getbbox() is None:
                    record["empty_records"].append(graphic)
                    draw.text((x + 5, y + 10), f"G{graphic:03d} empty", fill="gray")
                    continue
                scale = min(160 / image.width, 125 / image.height)
                image = image.resize((max(1, round(image.width * scale)),
                                      max(1, round(image.height * scale))),
                                     Image.Resampling.NEAREST)
                sheet.paste(image, (x + (170 - image.width) // 2, y + 17), image)
                draw.text((x + 5, y + 2), f"G{graphic:03d}", fill="silver")
        sheet.save(args.output / f"references-C{start:02d}.png")
    (args.output / "references.json").write_text(json.dumps({
        "palette": ("F31 light row 0, selected controlled F0093 owners"
                    if args.review_f0093 else
                    "F31 base DAC, light row 0, no map replacements"),
        "source": "DUNVIEW.C G0219 and DEFS.H M618",
        "creatures": manifest}, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
