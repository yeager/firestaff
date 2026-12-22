"""Compare source-owned Atari CSB title zoom frames with Hatari captures."""

import hashlib
import os
from pathlib import Path
import sys

from test_csb_atari_entrance_original_frame import capture_rgb


# Original English Atari ST game-disk STX, Hatari 2.6.1, TOS 2.06.
# Normal-speed capture frames 44-46 sample three C425 zoom sizes. The
# completed title is a separate stable frame after C426's overlay.
CASES = (
    (43, "csb-title-1", "a140f26234d98941ab903b416f30c77a98a5ee4436cf5a0d7c4a3d8ac6667c85"),
    (45, "csb-title-1", "fb94c5b527d7ca3f819df27dc1ab9622883dc3734322219f76a3123707cf5534"),
    (47, "csb-title-1", "722df3c9a7651a6d85efaf9fdddeeffe8a8bae95cd216c9eb006831bbe2f2975"),
    (60, "csb-title-2", "1d98bbc59d9ab85f14160c64529cdac6b02f34aa04fa787ff44892780cc4d9f3"),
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
    print("Atari title zoom and completed title frames match Hatari")
    return 0


if __name__ == "__main__":
    sys.exit(main())
