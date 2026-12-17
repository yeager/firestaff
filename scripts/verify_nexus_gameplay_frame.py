#!/usr/bin/env python3
"""Compare a native gameplay frame dump with its retained Ymir screenshot.

The dump is produced by test_nexus_title_scene_project_real using the verified
LEV01 scene and captured VDP2 state, for New Game or the paired Up run. No retail media is distributed here.
"""

import argparse
import hashlib
from pathlib import Path

from PIL import Image

SCREENSHOT_SHA256 = {
    "8ede95f1fd777eda69ebcfc91d0268194e501f145306eb1fc2971ed0113a2274": "New Game",
    "fd11814996ee6c15dd363963771c839eee84396e5bbcdefbadcf513147f8af66": "Up",
}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("frame", type=Path, help="native 320x224 PPM dump")
    parser.add_argument("screenshot", type=Path, help="retained 640x448 Ymir PNG")
    parser.add_argument("--vdp1-words", type=Path,
                        help="also compare native big-endian VDP1 words over black")
    args = parser.parse_args()
    try:
        digest = hashlib.sha256(args.screenshot.read_bytes()).hexdigest()
        capture = SCREENSHOT_SHA256.get(digest)
        if capture is None:
            raise ValueError("screenshot does not match a retained gameplay capture")
        with Image.open(args.frame) as frame, Image.open(args.screenshot) as screenshot:
            if frame.format != "PPM" or frame.size != (320, 224):
                raise ValueError("expected a 320x224 PPM frame")
            if screenshot.format != "PNG" or screenshot.size != (640, 448):
                raise ValueError("expected a 640x448 PNG screenshot")
            native = frame.convert("RGB").resize((640, 448), Image.Resampling.NEAREST)
            expected = screenshot.convert("RGB")
            matches = sum(a == b for a, b in zip(native.getdata(), expected.getdata()))
            if args.vdp1_words:
                words = args.vdp1_words.read_bytes()
                if len(words) != 320 * 224 * 2:
                    raise ValueError("expected 71680 big-endian VDP1 words")
                pixels = expected.load()
                direct = transparent = mismatched = 0
                for index in range(320 * 224):
                    word = int.from_bytes(words[index * 2:index * 2 + 2], "big")
                    if word == 0 or word == 0x8000:
                        transparent += 1
                        rgb = (0, 0, 0)
                    elif word & 0x8000:
                        direct += 1
                        rgb = tuple(((word >> shift) & 31) << 3 for shift in (0, 5, 10))
                    else:
                        raise ValueError("indexed VDP1 pixels require palette state")
                    x, y = (index % 320) * 2, (index // 320) * 2
                    mismatched += any(pixels[x + dx, y + dy] != rgb
                                      for dy in range(2) for dx in range(2))
                print(f"VDP1 over black: {direct} direct, {transparent} transparent, "
                      f"{mismatched} mismatched pixels")
                if mismatched:
                    return 1
    except (OSError, ValueError) as error:
        parser.error(str(error))
    print(f"{capture}: matching RGB subpixels: {matches}/286720")
    return int(matches != 286720)


if __name__ == "__main__":
    raise SystemExit(main())
