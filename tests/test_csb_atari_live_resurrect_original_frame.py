#!/usr/bin/env python3
"""Compare live SDL Mirror Resurrect with an original Atari STX Hatari frame."""

import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from test_csb_atari_c027_live_text_original_frame import bmp_rgb
from test_csb_atari_entrance_original_frame import masked_regions_sha256, region_sha256


EXPECTED_RESURRECT_SHA256 = "e4d7a453bcf8c8ba2861cb3ba79199e1f2a4ca7322c07be50bf0d5acdda930a4"
EXPECTED_INVENTORY_MASKED_SHA256 = "b4ca2604edee2bba054b591210517edb32001f64a80cd601b490b26d9ad598cb"
EXPECTED_FROZEN_SHA256 = "3d7d8d66b24e5e02789d245b968749d40b44bfec21ca75564e2b8171da2b7494"
EXPECTED_ENTRANCE_TEXT_SHA256 = "8ab88e438aaee8fe7e5590b0083c39f297cca448b7a05d0f8431cbecfc94e2dc"
EXPECTED_ENTRANCE_SCROLL_EARLY_SHA256 = "11c9706126436a89c9963b1345f019411fa9d4b0efe8971e970174ac81fb8e91"
EXPECTED_ENTRANCE_SCROLL_STAGE_SHA256 = "2b250c5c043b8f5bdddd97fd27b946afca8ffffbec338bbe0c8fe7e35bd54c0f"
EXPECTED_ENTRANCE_SCROLL_LATE_SHA256 = "3c7e5a929d91b9ff33d1b96b517623451c844078ad13097734393b40663a3629"
EXPECTED_ENTRANCE_TEXT_EXPIRED_SHA256 = "fc45dee4a7eac94e7434ba4308e7c8298f15a5a13e28a39b6730ba7326cc9d15"


def capture_live(executable: Path, media: Path, scratch: Path, script: str,
                 duration: int = 30000, required_state: str = "dir=3 champions=1 leader=0") -> bytes:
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
            "--data-dir", str(media), "--duration", str(duration), "--no-music",
            "--no-vsync", "--debug", "--script", script,
        ], env=env, text=True, capture_output=True, timeout=45, check=False)
        output = result.stdout + result.stderr
        if result.returncode or required_state not in output:
            raise AssertionError(f"live original-STX route failed:\n{output}")
        screenshots = list(Path(capture).glob("*.bmp"))
        if len(screenshots) != 1:
            raise AssertionError(f"expected one live Resurrect BMP, found {len(screenshots)}")
        return bmp_rgb(screenshots[0].read_bytes())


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
    # MOVESENS.C F0276 prints the C02 utility DB2 when the empty party
    # enters (9,2). At runtime tick 1 the normal SDL loop and Hatari show
    # the same complete three-row C015 message and corridor frame.
    # F0438's corrected door copy cadence adds about 4.1 s to the host
    # entrance. Leave enough wall time for the two scripted moves to finish
    # before comparing the same tick-1 C015 text raster.
    # Hatari's original STX grab0008, grab0011 and grab0013 cover three
    # distinct C015 scroll surfaces after the second entrance step.
    # ReDMCSB TEXT.C F0045 waits on the 50 Hz interrupt while they move.
    # The scroll runs on wall time and each surface lasts only a few frames,
    # so the exact exit time that shows it depends on the host. Sample the
    # scroll until all three have been seen.
    wanted = {
        EXPECTED_ENTRANCE_SCROLL_EARLY_SHA256: "early",
        EXPECTED_ENTRANCE_SCROLL_STAGE_SHA256: "middle",
        EXPECTED_ENTRANCE_SCROLL_LATE_SHA256: "late",
    }
    for duration in range(8130, 8700, 20):
        try:
            scrolling_text = capture_live(
                executable, media, scratch,
                "wait-csb-entrance,click:753:153,wait-game-runtime,up,wait20,up,wait20",
                duration=duration, required_state="party=9,2,0 dir=2 champions=0")
        except AssertionError:
            continue  # The second step has not finished yet on this host.
        wanted.pop(region_sha256(scrolling_text, 0, 172, 320, 200), None)
        if not wanted:
            break
    if wanted:
        raise AssertionError(
            "live entrance C015 scroll never showed the Hatari surface(s): " +
            ", ".join(wanted.values()))
    entrance_text = capture_live(
        executable, media, scratch,
        "wait-csb-entrance,click:753:153,wait-game-runtime,up,wait20,up,wait20",
        duration=13000, required_state="party=9,2,0 dir=2 champions=0")
    digest = hashlib.sha256(entrance_text).hexdigest()
    if digest != EXPECTED_ENTRANCE_TEXT_SHA256:
        raise AssertionError(
            f"live entrance text RGB hash {digest} != Hatari {EXPECTED_ENTRANCE_TEXT_SHA256}")
    # TEXT.C F0044 expires the C015 rows after the 70-tick lifetime. The
    # normal SDL route reaches the same settled empty area and pointer as
    # the stable original Hatari capture after its fast-forward expiry.
    expired_text = capture_live(
        executable, media, scratch,
        "wait-csb-entrance,click:753:153,wait-game-runtime,up,wait20,up,wait20,wait900",
        required_state="party=9,2,0 dir=2 champions=0")
    digest = hashlib.sha256(expired_text).hexdigest()
    if digest != EXPECTED_ENTRANCE_TEXT_EXPIRED_SHA256:
        raise AssertionError(
            f"live expired entrance text RGB hash {digest} != Hatari "
            f"{EXPECTED_ENTRANCE_TEXT_EXPIRED_SHA256}")
    digest = hashlib.sha256(capture_live(executable, media, scratch, script)).hexdigest()
    if digest != EXPECTED_RESURRECT_SHA256:
        raise AssertionError(
            f"live Resurrect RGB hash {digest} != Hatari {EXPECTED_RESURRECT_SHA256}")
    # F1 opens the C151 owner inventory in the real SDL key loop. Fresh
    # Atari and Hatari boots have independent OS Random() seeds, so compare
    # the complete frame outside the established 10x32 Food/Water bar tips.
    inventory = capture_live(executable, media, scratch, script + ",key:f1,wait20")
    digest = masked_regions_sha256(inventory, (192, 102, 202, 134))
    if digest != EXPECTED_INVENTORY_MASKED_SHA256:
        raise AssertionError(
            f"live inventory outside bar tips {digest} != Hatari "
            f"{EXPECTED_INVENTORY_MASKED_SHA256}")
    # MOVESENS.C F0276 prints the entrance DB2 on the first party step,
    # and TEXT.C F0044 expires it after 70 game ticks. Hatari fast-forward
    # had already expired that message before its Escape capture. Allow the
    # live loop to reach the same settled state before comparing C147.
    frozen = capture_live(executable, media, scratch,
                          script + ",wait900,key:escape,wait20")
    digest = hashlib.sha256(frozen).hexdigest()
    if digest != EXPECTED_FROZEN_SHA256:
        raise AssertionError(
            f"live frozen RGB hash {digest} != Hatari {EXPECTED_FROZEN_SHA256}")
    print("Atari live entrance text and expiry, Mirror Resurrect, F1 inventory, and Escape frames match Hatari")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
