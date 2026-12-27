"""Compare source-owned Atari CSB title zoom frames with Hatari captures."""

import hashlib
import os
from pathlib import Path
import sys

from test_csb_atari_entrance_original_frame import capture_rgb


# Original English Atari ST game-disk STX, Hatari 2.6.1, TOS 2.06.
# Normal-speed captures sample C425 zoom, C426 overlay, the F0436 fade to
# black, and the F0441 fade to the entrance palette. Boot-probe frames
# select the same source stage; capture times need not be identical.
CASES = (
    (1, "csb-title-1", "4e5ef04179324d365931237750d234fdb3c0ff93d29875e10741cd4234384a7a"),
    (17, "csb-title-1", "bdfc43999c223daffbbfd449fa971c8c272785bfbc2b378d75e686da424db34b"),
    (37, "csb-title-1", "c2ed554e0d2979021cb9a4481570e0320245a655ce7aa0b079235fee37f1de99"),
    (43, "csb-title-1", "a140f26234d98941ab903b416f30c77a98a5ee4436cf5a0d7c4a3d8ac6667c85"),
    (45, "csb-title-1", "fb94c5b527d7ca3f819df27dc1ab9622883dc3734322219f76a3123707cf5534"),
    (47, "csb-title-1", "722df3c9a7651a6d85efaf9fdddeeffe8a8bae95cd216c9eb006831bbe2f2975"),
    (54, "csb-title-1", "fc8ab957ce7661b6a8cba4e21b8cf311da8d8d967b0e0d3a78721b3de9023802"),
    (60, "csb-title-2", "1d98bbc59d9ab85f14160c64529cdac6b02f34aa04fa787ff44892780cc4d9f3"),
    (65, "csb-title-7", "de867f646e128ef9e2ec26c3c09072187f09788a5020acab3f6a00798f0614af"),
    (67, "csb-title-9", "ea0787f65f73b0013d03b359490e3125211b28ad5c1502ffb1544c0ded4192f5"),
    (71, "csb-entrance-4", "f1dae54d284e89bfa8b19e2a35dc6cbf22d45d956cb913c1f001a70dbd29cfe1"),
    (76, "csb-entrance-4", "e842b724c95d2b708e6893e17623063bf277481f2f2cbc96ae6cc0e2ae4f1373"),
)


def main() -> int:
    if len(sys.argv) != 2:
        raise SystemExit("usage: test_csb_atari_title_zoom_original_frame.py FIRESTAFF")
    executable = Path(sys.argv[1])
    media = Path(os.environ.get(
        "FIRESTAFF_CSB_ATARI_STX",
        str(Path.home() / ".firestaff/data/csb/Chaos Strikes Back.stx"),
    ))
    if not executable.is_file() or not media.exists():
        print("SKIP: Firestaff executable or original Atari STX media unavailable")
        return 77
    scratch = Path(os.environ.get(
        "FIRESTAFF_TEST_SCRATCH", str(Path.home() / ".codex-scratch"),
    ))
    scratch.mkdir(parents=True, exist_ok=True)
    for frame, phase, expected in CASES:
        digest = hashlib.sha256(capture_rgb(
            executable, media, scratch, frame, None, phase)).hexdigest()
        if digest != expected:
            raise AssertionError(
                f"Atari title frame {frame} RGB hash {digest} != Hatari {expected}")
    print("Atari title zoom, fade and entrance transition frames match Hatari")
    return 0


if __name__ == "__main__":
    sys.exit(main())
