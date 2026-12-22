#!/usr/bin/env python3
"""Compare live SDL C027 typing with an original Atari STX Hatari frame."""

import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


EXPECTED_TYPED_A_SHA256 = "7683c5983328e901cddab588dac0b713a7b1de4007e6b096506773faccdeed23"


def bmp_rgb(data: bytes) -> bytes:
    if len(data) < 54 or data[:2] != b"BM":
        raise AssertionError("live C027 capture is not a BMP")
    offset = struct.unpack_from("<I", data, 10)[0]
    width, signed_height = struct.unpack_from("<ii", data, 18)
    bits = struct.unpack_from("<H", data, 28)[0]
    compression = struct.unpack_from("<I", data, 30)[0]
    if (width, abs(signed_height), bits, compression) != (320, 200, 24, 0):
        raise AssertionError("live C027 capture has an unexpected layout")
    stride = (width * 3 + 3) & ~3
    if len(data) < offset + stride * 200:
        raise AssertionError("live C027 capture is truncated")
    rgb = bytearray()
    for y in range(200):
        row = 199 - y if signed_height > 0 else y
        for x in range(320):
            start = offset + row * stride + x * 3
            blue, green, red = data[start:start + 3]
            rgb.extend((red, green, blue))
    return bytes(rgb)


def main() -> int:
    if len(sys.argv) != 2:
        raise SystemExit("usage: test_csb_atari_c027_live_text_original_frame.py FIRESTAFF")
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
    # ReDMCSB REVIVE.C F0281:515-529 accepts the Atari scancode-30 A in
    # C027. The ordinary SDL loop must start text input for this editor;
    # Phase A's direct boot-probe token route cannot prove that lifecycle.
    script = ("wait-csb-entrance,click:753:153,wait-game-runtime" +
              ",up,wait20" * 9 +
              ",turn-right,wait20,click:336:240,wait20,click:570:345," +
              "wait100,key:a,text:A,wait20,move:570:333,wait20")
    with tempfile.TemporaryDirectory(prefix="csb-atari-c027-live-", dir=scratch) as capture:
        config = Path(capture) / "config.ini"
        config.write_text(
            "window_mode_index = 0\nwindow_width = 960\nwindow_height = 600\n",
            encoding="utf-8",
        )
        env = os.environ.copy()
        env.update({
            "SDL_VIDEODRIVER": "dummy",
            "SDL_AUDIODRIVER": "dummy",
            "FIRESTAFF_AUTOTEST_SCREENSHOT_DIR": capture,
            "FIRESTAFF_CONFIG_PATH": str(config),
        })
        env.pop("FIRESTAFF_ENABLE_EXTERNAL_ARCHIVE_TOOLS", None)
        command = [
            str(executable), "--game", "csb", "--platform", "atari-st",
            "--data-dir", str(media), "--duration", "30000", "--no-music",
            "--no-vsync", "--debug", "--script", script,
        ]
        result = subprocess.run(command, env=env, text=True, capture_output=True,
                                timeout=45, check=False)
        output = result.stdout + result.stderr
        if result.returncode or 'last-ui-outcome="ENTER NAME"' not in output:
            raise AssertionError(f"live original-STX C027 route failed:\n{output}")
        screenshots = list(Path(capture).glob("*.bmp"))
        if len(screenshots) != 1:
            raise AssertionError(f"expected one live C027 BMP, found {len(screenshots)}")
        rgb = bmp_rgb(screenshots[0].read_bytes())
    digest = hashlib.sha256(rgb).hexdigest()
    if digest != EXPECTED_TYPED_A_SHA256:
        raise AssertionError(
            f"live C027 typed-A RGB hash {digest} != Hatari {EXPECTED_TYPED_A_SHA256}")
    print("Atari live C027 typed A frame matches Hatari")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
