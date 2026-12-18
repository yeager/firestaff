#!/usr/bin/env python3
"""Compare a private PCE Fast title snapshot to a native frontend PPM."""
import argparse
import hashlib
from pathlib import Path
import re
import sys

TITLE_RGB_SHA256 = {
    "US": "9c8ad69a371a1fbe070fbef92b84ab902b1766361be6b9d6796a77c0ae9843a1",
    "JP": "9e7df7c20ce1503228a24b786f351a628b7b07c5bbb2a037c4a6c0bfeb463c51",
}


SELECTED_RGB_SHA256 = {
    "US": "68cf1de6272140adacabbf321d8c728ea81d1cbda5dedccf7823bac2ccc485bb",
    "JP": "685a2cfb7e111197105764e3d69c8fe4a889527791f0103a176eb9ecbda3f232",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--region", choices=TITLE_RGB_SHA256, required=True)
    parser.add_argument("--stage", choices=("title", "selected"), default="title",
                        help="title at reference frame 800 or selected NEW GAME at 815")
    parser.add_argument("--reference-prefix", type=Path, required=True)
    parser.add_argument("--native-ppm", type=Path, required=True)
    args = parser.parse_args()
    receipt = Path(str(args.reference_prefix) + ".receipt").read_text()
    fields = dict(line.split("=", 1) for line in receipt.splitlines()[1:] if "=" in line)
    required = {
        "capture_boundary": "after_VDC_RunFrame",
        "rendered_frame": "815" if args.stage == "selected" else "800",
        "input_script_frame": "815" if args.stage == "selected" else "800", "surface_width": "512",
        "surface_height": "242", "surface_opp": "4",
        "surface_format": "0004208208600210", "display_rect": "0,4,256,232",
    }
    if not receipt.startswith("FIRESTAFF_THERON_PCE_FAST_VDC_FRAME_RECEIPT_V1\n"):
        sys.exit("FAIL: unrecognized reference receipt")
    if any(fields.get(k) != v for k, v in required.items()):
        sys.exit("FAIL: reference frame or pixel format does not match the title capture")
    raw = Path(str(args.reference_prefix) + ".surface").read_bytes()
    if len(raw) != 512 * 242 * 4 or sys.byteorder != "little":
        sys.exit("FAIL: expected little-endian 512x242 BGRA surface")
    # The recorded display rectangle occupies the first 256 pixels of each row.
    reference = bytearray()
    for y in range(4, 236):
        for x in range(256):
            offset = 4 * (y * 512 + x)
            reference.extend(raw[offset:offset+3][::-1])
    digest = hashlib.sha256(reference).hexdigest()
    expected = SELECTED_RGB_SHA256 if args.stage == "selected" else TITLE_RGB_SHA256
    if digest != expected[args.region]:
        sys.exit("FAIL: reference title RGB identity differs: " + digest)
    ppm = args.native_ppm.read_bytes()
    header = re.match(rb"P6\n256 240\n255\n", ppm)
    if not header or len(ppm) != header.end() + 256 * 240 * 3:
        sys.exit("FAIL: expected native 256x240 P6 RGB export")
    pixels = ppm[header.end():]
    native = pixels[256 * 3 : 233 * 256 * 3]
    mismatches = sum(reference[i:i+3] != native[i:i+3] for i in range(0, len(reference), 3))
    print(f"{args.region} {args.stage}: {mismatches}/59392 pixels differ; reference RGB SHA256 {digest}")
    return int(mismatches != 0)


if __name__ == "__main__":
    sys.exit(main())
