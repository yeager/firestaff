#!/usr/bin/env python3
"""Compare explicitly paired native and PCE Fast captures for diagnosis."""
import argparse
import hashlib
from pathlib import Path
import re
import sys


def receipt(path, signature):
    lines = path.read_text().splitlines()
    if not lines or lines[0] != signature:
        raise ValueError(f"Unrecognized receipt: {path}")
    return dict(line.split("=", 1) for line in lines[1:] if "=" in line)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--region", choices=("JP", "US"), required=True)
    parser.add_argument("--reference-prefix", type=Path, required=True)
    parser.add_argument("--reference-frame", type=int, required=True)
    parser.add_argument("--reference-rgb-sha256",
                        help="Expected SHA-256 of the cropped reference RGB pixels")
    parser.add_argument("--native-ppm", type=Path, required=True)
    args = parser.parse_args()
    ref = receipt(Path(str(args.reference_prefix) + ".receipt"),
                  "FIRESTAFF_THERON_PCE_FAST_VDC_FRAME_RECEIPT_V1")
    required = {
        "capture_boundary": "after_VDC_RunFrame",
        "rendered_frame": str(args.reference_frame),
        "surface_width": "512", "surface_height": "242", "surface_opp": "4",
        "surface_format": "0004208208600210", "display_rect": "0,4,256,232",
    }
    if sys.byteorder != "little" or any(ref.get(k) != v for k, v in required.items()):
        raise ValueError("Reference frame or format differs from the requested capture")
    raw = Path(str(args.reference_prefix) + ".surface").read_bytes()
    if len(raw) != 512 * 242 * 4:
        raise ValueError("Unexpected reference surface size")
    reference = bytearray()
    for y in range(4, 236):
        for x in range(256):
            offset = 4 * (y * 512 + x)
            reference.extend(raw[offset:offset+3][::-1])
    digest = hashlib.sha256(reference).hexdigest()
    if args.reference_rgb_sha256 and digest != args.reference_rgb_sha256.lower():
        raise ValueError("Reference RGB identity differs: " + digest)
    native_info = receipt(Path(str(args.native_ppm) + ".receipt"),
                          "FIRESTAFF_THERON_NATIVE_FRAME_RECEIPT_V1")
    if native_info.get("region") != args.region:
        raise ValueError("Native capture region differs")
    native_frame = int(native_info["native_frame"])
    ppm = args.native_ppm.read_bytes()
    header = re.match(rb"P6\n256 240\n255\n", ppm)
    if not header or len(ppm) != header.end() + 256 * 240 * 3:
        raise ValueError("Unexpected native PPM format")
    native = ppm[header.end() + 256 * 3:header.end() + 233 * 256 * 3]
    count = 0
    bounds = None
    for i in range(0, len(reference), 3):
        if reference[i:i+3] != native[i:i+3]:
            x, y = (i // 3) % 256, (i // 3) // 256
            count += 1
            if bounds is None:
                bounds = [x, y, x, y]
            else:
                bounds = [min(bounds[0], x), min(bounds[1], y),
                          max(bounds[2], x), max(bounds[3], y)]
    print(f"{args.region} native {native_frame}, reference {args.reference_frame}: "
          f"{count}/59392 pixels differ, bounds={bounds}, reference RGB SHA256 {digest}")
    print("Frame pairing requires independent input and phase verification.")
    return int(count != 0)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, KeyError) as error:
        sys.exit("FAIL: " + str(error))
