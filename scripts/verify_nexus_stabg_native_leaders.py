#!/usr/bin/env python3
"""Verify the four retained native Nexus leader-panel captures."""
import argparse
from pathlib import Path
import subprocess
import sys

CAPTURES = (
    ("856a174b455cfe6081244f47471e433cdcd988177d8757c3f2778397d206f96b", "1,6,7,8"),
    ("3a058e3a7111b6a873cda524c40fce4d3e0b74df2dce12039608a6c1799d7120", "5,2,7,8"),
    ("6d44dbe4971c4ad9ec1ed910daf655fd61eb583a625ff087f54b7e4149924345", "5,6,3,8"),
    ("1ecf797c1bd81363f875def852d2340822ac30635ddf4e07ef3403cd30c08a05", "5,6,7,4"),
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stabg", type=Path)
    parser.add_argument("slots", type=Path, help="Directory containing slot0 through slot2")
    parser.add_argument("fourth", type=Path, help="Native fourth-leader screenshot")
    args = parser.parse_args()
    verifier = Path(__file__).with_name("verify_nexus_stabg_native_screenshot.py")
    for slot, (digest, maps) in enumerate(CAPTURES):
        if slot == 3:
            screenshot = args.fourth
        else:
            candidates = list((args.slots / f"slot{slot}").glob("*.png"))
            if len(candidates) != 1:
                raise SystemExit(f"Expected one screenshot for slot {slot}")
            screenshot = candidates[0]
        subprocess.run([sys.executable, "-B", str(verifier), str(args.stabg),
                        str(screenshot), "--sha256", digest, "--maps", maps], check=True)
        print(f"PASS leader slot {slot}", flush=True)


if __name__ == "__main__":
    main()
