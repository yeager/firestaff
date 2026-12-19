#!/usr/bin/env python3
"""Verify the retail Nexus HUD bar raster against a pinned Ymir capture."""

import argparse
import hashlib
from pathlib import Path


def checked(path, digest):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Unrecognized source or capture: {path}")
    return data


def fingerprint(data):
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return value


def verify(stabg, vram, cram):
    palette = int.from_bytes(stabg[16:20], "big")
    if int.from_bytes(stabg[20:24], "big") != 512:
        raise ValueError("Invalid STABG palette size")
    hashes = []
    for slot in range(4):
        rgba = bytearray()
        for y in range(24):
            for x in range(14):
                index = vram[(18 + y) * 512 + 17 + 64 * slot + x]
                bar = x // 5
                expected = 0 if x % 5 == 4 else (slot + 1) * 16 + (1 if y < bar else 3)
                if index != expected:
                    raise ValueError(f"Slot {slot} pixel ({x}, {y}): {index} != {expected}")
                if not index:
                    rgba.extend(bytes(4))
                    continue
                source = int.from_bytes(stabg[palette + 2 * index:palette + 2 * index + 2], "little")
                captured = int.from_bytes(cram[2 * index:2 * index + 2], "big")
                if source != captured:
                    raise ValueError(f"Palette mismatch at index {index}")
                rgba.extend(((source & 31) << 3, ((source >> 5) & 31) << 3,
                             ((source >> 10) & 31) << 3, 255))
        hashes.append(fingerprint(rgba))
    return hashes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stabg", type=Path)
    parser.add_argument("capture", type=Path, help="directory containing vdp2-vram.bin and vdp2-cram.bin")
    parser.add_argument("--profile", choices=("original", "slot5"), default="original",
                        help="pinned Ymir capture identity")
    args = parser.parse_args()
    profiles = {
        "original": (
            "b5f11a21e340e86bc62876994690c76b5c017ffe95e189b8a0cbebd3b5d334ea",
            "e7185cd727ece6c38ba3e711b76c180e45b52e1ab5cde2258ab95ce0bd9f42e8",
        ),
        "slot5": (
            "6aa2ce3dcbdaab7de3146aeb51c46ccc9f7e9412d6c0bd093f66b049a2ad2f81",
            "5e658eb12a882827a6c37064dac379d8b56b0f42c1ee819557aa6328c1b7a4d4",
        ),
    }
    try:
        stabg = checked(args.stabg, "7b8e44ffd1249175da1c407993b983a26bc180204e63f9b69274014b336c6913")
        vram_hash, cram_hash = profiles[args.profile]
        vram = checked(args.capture / "vdp2-vram.bin", vram_hash)
        cram = checked(args.capture / "vdp2-cram.bin", cram_hash)
        hashes = verify(stabg, vram, cram)
        expected = [0xD91100013D14A905, 0xC18EA08475FAA725,
                    0xB0EAE4D89E4EAA25, 0x4D24512DD8A8D1A5]
        if hashes != expected:
            raise ValueError("RGBA fingerprint mismatch")
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")
    print("PASS: four retail HUD bar rasters and palette joins")


if __name__ == "__main__":
    main()
