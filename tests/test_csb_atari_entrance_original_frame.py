#!/usr/bin/env python3
"""Compare a native Atari Entrance frame with an original Hatari capture."""

import glob
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


EXPECTED_RGB_SHA256 = "ebf5781f7bd589f189b4931813fee31230961db7ded6f4e7428fe4845a9a7d6d"


def main() -> int:
    if len(sys.argv) != 2:
        raise SystemExit("usage: test_csb_atari_entrance_original_frame.py FIRESTAFF")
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
    with tempfile.TemporaryDirectory(prefix="csb-atari-entrance-", dir=scratch) as capture:
        env = os.environ.copy()
        env.update({
            "SDL_VIDEODRIVER": "dummy",
            "SDL_AUDIODRIVER": "dummy",
            "FIRESTAFF_AUTOTEST_SCREENSHOT_DIR": capture,
        })
        env.pop("FIRESTAFF_ENABLE_EXTERNAL_ARCHIVE_TOOLS", None)
        result = subprocess.run([
            str(executable), "--game", "csb", "--platform", "atari-st",
            "--data-dir", str(media), "--boot-probe", "--boot-probe-frames", "180",
            "--duration", "0", "--no-music",
        ], env=env, text=True, capture_output=True, timeout=60, check=False)
        output = result.stdout + result.stderr
        if result.returncode or "phase=csb-entrance-4" not in output:
            raise AssertionError(f"native original-STX Entrance boot failed:\n{output}")
        screenshots = glob.glob(os.path.join(capture, "*.bmp"))
        if len(screenshots) != 1:
            raise AssertionError(f"expected one native Entrance BMP, found {len(screenshots)}")
        data = Path(screenshots[0]).read_bytes()

    if len(data) < 54 or data[:2] != b"BM":
        raise AssertionError("native Entrance screenshot is not a BMP")
    offset = struct.unpack_from("<I", data, 10)[0]
    width, signed_height = struct.unpack_from("<ii", data, 18)
    bits = struct.unpack_from("<H", data, 28)[0]
    compression = struct.unpack_from("<I", data, 30)[0]
    if (width, abs(signed_height), bits, compression) != (320, 200, 24, 0):
        raise AssertionError("native Entrance screenshot has an unexpected layout")
    stride = (width * 3 + 3) & ~3
    if len(data) < offset + stride * 200:
        raise AssertionError("native Entrance screenshot is truncated")

    rgb = bytearray()
    for y in range(200):
        row = 199 - y if signed_height > 0 else y
        for x in range(320):
            # The original Hatari mouse pointer covers this 10x16 rectangle.
            if 251 <= x <= 260 and 51 <= y <= 66:
                continue
            start = offset + row * stride + x * 3
            blue, green, red = data[start:start + 3]
            rgb.extend((red, green, blue))
    digest = hashlib.sha256(rgb).hexdigest()
    if digest != EXPECTED_RGB_SHA256:
        raise AssertionError(f"Entrance RGB hash {digest} != Hatari {EXPECTED_RGB_SHA256}")
    print("Atari Entrance: 63,840 original Hatari RGB pixels match outside pointer")
    return 0


if __name__ == "__main__":
    sys.exit(main())
