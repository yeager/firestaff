#!/usr/bin/env python3
"""Verify the bounded Ymir diagnostic health capture and its HUD indices."""

import argparse
import hashlib
from pathlib import Path

HASHES = {
    "wram-hi.bin": "7604be69843dcf444c1a36aae6fad60c6ab3f262627757e94d4c91e1b37859ff",
    "vdp2-vram.bin": "4c687a6b5e7ef61151ccccfcc5375a920279442c41915f3f7702e6899a3d052b",
    "vdp2-cram.bin": "d6109212033a82f63dcefe18d8af1a213c98cd31b83ed988bdb60a4c64099b8e",
    "vdp2-registers.bin": "42e3a54225c61bbc6a39fa42119241ecebdf5a6aaef1e362eca5899673127fb8",
}
STABG_HASH = "7b8e44ffd1249175da1c407993b983a26bc180204e63f9b69274014b336c6913"
DM_HASH = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"

# SH-2 instructions at offsets relative to the 0x06010000 load address.
# These bind the stat-field reads, vertical division and the color table.
HUD_CODE = {
    0x1953a: "d31d430b0009dc1c64f36e03740862e21f2253e11f334c0b0009",
    0x19554: "63f164f333dc74082f3185f230dc81f253e21f3252e31f234c0b000963f164f333dc74082f3185f230dc81f253e41f3252e51f234c0b0009",
    0x136e6: "51e421188f026c03a00169b369a362e242158b5561e2d31c0917011a430b50e16d033d938f0150e46d9320088b31",
    0x13714: "3bd867b32fb266a384ed6503bd8764c3d31367d361f266a3623252210127001a3c0c64c384ec7f044f1665034f2669f66af66bf66cf66df6ad71",
    0x38360: "1323334311213141",
}


def checked(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"Unrecognized capture or source: {path}")
    return data


def verify(stabg, capture):
    source = checked(stabg, STABG_HASH)
    data = {name: checked(capture / name, digest) for name, digest in HASHES.items()}
    ram, vram, cram = (data[name] for name in ("wram-hi.bin", "vdp2-vram.bin", "vdp2-cram.bin"))
    stats = []
    for slot in range(4):
        start = 0x7fba0 + slot * 0x13c
        stats.append([int.from_bytes(ram[start + n:start + n + 4], "big")
                      for n in range(0, 24, 4)])
    if stats != [[21, 47, 65, 67, 19, 20]] + [[47, 47, 66, 67, 19, 20]] * 3:
        raise ValueError(f"Unexpected runtime stats: {stats}")
    palette = int.from_bytes(source[16:20], "big")
    for slot in range(4):
        base = (slot + 1) * 16
        for index in (base + 1, base + 3):
            original = int.from_bytes(source[palette + 2 * index:palette + 2 * index + 2], "little")
            captured = int.from_bytes(cram[2 * index:2 * index + 2], "big")
            if original != captured:
                raise ValueError(f"Palette mismatch at {index:#x}")
        for y in range(24):
            for x in range(14):
                bar, column = divmod(x, 5)
                current, maximum = stats[slot][bar * 2:bar * 2 + 2]
                filled = min(24, max(0, current * 24 // maximum))
                edge = y < 24 - filled
                expected = 0 if column == 4 else base + (1 if edge else 3)
                actual = vram[(18 + y) * 512 + 17 + 64 * slot + x]
                if actual != expected:
                    raise ValueError(f"Slot {slot} pixel ({x}, {y}): {actual} != {expected}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stabg", type=Path)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--dm", type=Path, help="also verify the pinned SH-2 HUD instructions")
    args = parser.parse_args()
    try:
        verify(args.stabg, args.capture)
        if args.dm:
            dm = checked(args.dm, DM_HASH)
            for offset, code in HUD_CODE.items():
                expected = bytes.fromhex(code)
                if dm[offset:offset + len(expected)] != expected:
                    raise ValueError(f"Unexpected HUD instructions at {offset:#x}")
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")
    print("PASS: diagnostic health 21/47, ten filled rows, four HUD groups")


if __name__ == "__main__":
    main()
