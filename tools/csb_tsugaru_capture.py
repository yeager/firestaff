#!/usr/bin/env python3
"""Normalize a local Tsugaru viewport without interpolating pixels."""
import argparse
import hashlib
import json
import sys
from pathlib import Path

from PIL import Image, ImageChops

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools.paired_capture_diff import ManifestError, _safe_output_dir


def normalize(image, crop, scale):
    if (not isinstance(scale, int) or isinstance(scale, bool) or scale < 1):
        raise ValueError("scale must be a positive integer")
    x, y, width, height = crop
    if (min(x, y) < 0 or min(width, height) < 1 or
            x + width > image.width or y + height > image.height):
        raise ValueError("crop is outside the capture")
    if width % scale or height % scale:
        raise ValueError("crop dimensions must be divisible by scale")
    image = image.convert("RGB").crop((x, y, x + width, y + height))
    reduced = image.resize((width // scale, height // scale), Image.Resampling.NEAREST)
    expanded = reduced.resize(image.size, Image.Resampling.NEAREST)
    if ImageChops.difference(image, expanded).getbbox() is not None:
        raise ValueError("capture contains nonuniform scaled pixels")
    return reduced


def validate_game_controls(image, edition):
    """Check the standard 640x480 Tsugaru gameplay control positions.

    This is an optional language check for the ordinary movement HUD.
    Menus, hidden controls and other layouts require separate evidence.
    """
    if edition not in ("f31e", "f31j") or image.size != (640, 480):
        raise ValueError("edition check requires a standard 640x480 gameplay capture")
    image = image.convert("RGB")
    def cyan_count(box):
        colors = image.crop(box).getcolors(640 * 480) or []
        return sum(count for count, (r, g, b) in colors
                   if r < 64 and g > 128 and b > 128)
    upper = cyan_count((466, 290, 640, 345))
    lower = cyan_count((466, 390, 640, 435))
    expected, other = (upper, lower) if edition == "f31e" else (lower, upper)
    if expected < 256 or other > expected // 4:
        raise ValueError("movement controls do not establish the requested edition")


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--capture", type=Path, required=True)
    parser.add_argument("--crop", required=True, help="x,y,width,height in capture pixels")
    parser.add_argument("--scale", type=int, required=True)
    parser.add_argument("--out-dir", type=Path, required=True)
    parser.add_argument("--edition", choices=("f31e", "f31j"),
                        help="check the standard gameplay movement controls")
    args = parser.parse_args()
    try:
        crop = tuple(int(part) for part in args.crop.split(","))
        if len(crop) != 4:
            raise ValueError("crop must have four integers")
        # Hash and decode the same bytes.
        from io import BytesIO
        source = args.capture.read_bytes()
        with Image.open(BytesIO(source)) as image:
            if args.edition:
                validate_game_controls(image, args.edition)
            frame = normalize(image, crop, args.scale)
        buffer = BytesIO()
        frame.save(buffer, format="PNG")
        png = buffer.getvalue()
        receipt = {
            "source": str(args.capture.resolve()),
            "sourceSha256": digest(source),
            "normalizedSha256": digest(png),
            "crop": crop,
            "scale": args.scale,
            "size": frame.size,
        }
        if args.edition:
            receipt["editionControlCheck"] = args.edition
        directory = _safe_output_dir(args.out_dir)
        directory.mkdir(parents=True, exist_ok=True)
        if (directory / "viewport.png").exists() or (directory / "receipt.json").exists():
            raise ValueError("output files already exist")
        with (directory / "viewport.png").open("xb") as stream:
            stream.write(png)
        with (directory / "receipt.json").open("x", encoding="utf-8") as stream:
            json.dump(receipt, stream, indent=2)
            stream.write("\n")
    except (OSError, ValueError, ManifestError) as exc:
        parser.error(str(exc))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
