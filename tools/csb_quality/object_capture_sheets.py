"""Make private comparison sheets from controlled Modern and original views."""
import argparse
from pathlib import Path
from PIL import Image, ImageDraw


def sheets(source, destination):
    names = sorted(p.name[:-7] for p in source.glob("*-v0.ppm"))
    if not names:
        raise ValueError("no captures")
    destination.mkdir(parents=True, exist_ok=True)
    for offset in range(0, len(names), 16):
        group = names[offset:offset+16]
        image = Image.new("RGB", (1080, ((len(group)+1)//2)*160), "#222222")
        draw = ImageDraw.Draw(image)
        for i, name in enumerate(group):
            x, y = (i%2)*540, (i//2)*160
            draw.text((x+4, y+1), name + "   source | Modern A | Modern B", fill="white")
            with Image.open(source/f"{name}-original.ppm") as original:
                scale = min(170/original.width, 130/original.height)
                original = original.resize((max(1, round(original.width*scale)),
                                            max(1, round(original.height*scale))),
                                           Image.Resampling.NEAREST)
                image.paste(original, (x+4+(170-original.width)//2,
                                       y+20+(130-original.height)//2))
            for view in range(2):
                with Image.open(source/f"{name}-v{view}.ppm") as capture:
                    image.paste(capture.resize((170, 130)), (x+180+view*180, y+20))
        image.save(destination/f"sheet-{offset//16}.png")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("captures", type=Path)
    parser.add_argument("sheets", type=Path)
    args = parser.parse_args()
    sheets(args.captures, args.sheets)
