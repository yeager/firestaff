#!/usr/bin/env python3
"""Combine private F31 references and live Modern viewport captures for review."""
import argparse
import json
from pathlib import Path
import runpy

from PIL import Image, ImageDraw


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--references", required=True, type=Path,
                        help="F31 reference directory containing references.json and PAMs")
    parser.add_argument("--captures", required=True, type=Path,
                        help="Directory from FIRESTAFF_CSB_PRIVATE_ALL_CAPTURE")
    parser.add_argument("--output", required=True, type=Path,
                        help="Private output directory outside the repository")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    source = runpy.run_path(str(Path(__file__).with_name("f31_creature_reference_sheet.py")))
    read_pam, creatures = source["read_pam"], source["CREATURES"]
    manifest = json.loads((args.references / "references.json").read_text())["creatures"]
    for start in range(0, 27, 3):
        sheet = Image.new("RGB", (1120, 1110), (22, 24, 28))
        draw = ImageDraw.Draw(sheet)
        for row, t in enumerate(range(start, start + 3)):
            y = row * 370
            replacement = manifest[t].get("palette_replacement")
            palette = (f"F31 row {replacement[0]} F0093 {replacement[1]}/{replacement[2]}"
                       if replacement else "F31 base DAC")
            draw.text((8, y+5), f"C{t:02d} {creatures[t][0]} | {palette} / live Modern",
                      fill="white")
            for col, pose in enumerate((2, 1, 0, 4)):
                x = col * 280
                draw.text((x+8, y+23), ("Front", "Side", "Rear", "Attack")[col],
                          fill="silver")
                view = manifest[t]["views"][col]
                if view is not None and view not in manifest[t]["empty_records"]:
                    image = read_pam(args.references / f"G{view:03d}.pam")
                    image.thumbnail((210, 135), Image.Resampling.NEAREST)
                    sheet.paste(image, (x+(280-image.width)//2, y+42), image)
                else:
                    draw.text((x+15, y+70), "No source view", fill="gray")
                with Image.open(args.captures / f"C{t:02d}-p{pose}.ppm") as image:
                    image = image.crop((80, 65, 620, 340))
                    image.thumbnail((270, 140), Image.Resampling.LANCZOS)
                    sheet.paste(image, (x+5, y+195))
        sheet.save(args.output / f"csb-review-{start:02d}.png")


if __name__ == "__main__":
    main()
