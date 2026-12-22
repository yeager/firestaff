#!/usr/bin/env python3
"""Compare live SDL Mirror Resurrect with an original Atari STX Hatari frame."""

import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from test_csb_atari_c027_live_text_original_frame import bmp_rgb


EXPECTED_RESURRECT_SHA256 = "e4d7a453bcf8c8ba2861cb3ba79199e1f2a4ca7322c07be50bf0d5acdda930a4"


def main() -> int:
    if len(sys.argv) != 2:
        raise SystemExit("usage: test_csb_atari_live_resurrect_original_frame.py FIRESTAFF")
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
    # REVIVE.C F0280 appends the candidate; F0282 C160 confirms it. These
    # clicks pass through the normal SDL title, Entrance and runtime loops.
    script = ("wait-csb-entrance,click:753:153,wait-game-runtime" +
              ",up,wait20" * 9 +
              ",turn-right,wait20,click:336:240,wait20,click:360:345,wait20")
    with tempfile.TemporaryDirectory(prefix="csb-atari-live-resurrect-", dir=scratch) as capture:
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
        result = subprocess.run([
            str(executable), "--game", "csb", "--platform", "atari-st",
            "--data-dir", str(media), "--duration", "30000", "--no-music",
            "--no-vsync", "--debug", "--script", script,
        ], env=env, text=True, capture_output=True, timeout=45, check=False)
        output = result.stdout + result.stderr
        if result.returncode or "dir=3 champions=1 leader=0" not in output:
            raise AssertionError(f"live original-STX Resurrect route failed:\n{output}")
        screenshots = list(Path(capture).glob("*.bmp"))
        if len(screenshots) != 1:
            raise AssertionError(f"expected one live Resurrect BMP, found {len(screenshots)}")
        digest = hashlib.sha256(bmp_rgb(screenshots[0].read_bytes())).hexdigest()
    if digest != EXPECTED_RESURRECT_SHA256:
        raise AssertionError(
            f"live Resurrect RGB hash {digest} != Hatari {EXPECTED_RESURRECT_SHA256}")
    print("Atari live Mirror Resurrect frame matches Hatari")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
