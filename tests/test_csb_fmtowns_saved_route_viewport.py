#!/usr/bin/env python3
"""Check bounded runtime movement from the original Japanese F31 save."""

import os
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    probe, work_dir = sys.argv[1:]
    data = os.environ.get("FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR")
    corpus = os.environ.get("FIRESTAFF_CSB_FMTOWNS_SAVE_CORPUS_DIR")
    save = Path(corpus) / "CSBGAME-JP.DAT" if corpus else None
    if not data or not Path(data).exists() or not save or not save.is_file():
        return 77
    with tempfile.TemporaryDirectory(dir=work_dir) as directory:
        root = Path(directory)
        base = [probe, "ja", data, str(save)]
        previous = None
        # The saved party faces east at (13,13). These commands turn north,
        # move twice and turn east. No game-clock ticks are inserted.
        for commands, pose in (("LFF", (13, 11, 0)), ("LFFR", (13, 11, 1))):
            route = root / (commands + ".raw")
            run = subprocess.run([*base, str(route), "--route", commands],
                                 capture_output=True, text=True, check=True)
            x, y, direction = pose
            if run.stdout.strip() != f"level=0 x={x} y={y} direction={direction}":
                raise AssertionError(f"Unexpected saved route pose: {run.stdout!r}")
            fixed = root / (commands + "-fixed.raw")
            subprocess.run([*base, str(fixed), str(x), str(y), str(direction)],
                           capture_output=True, check=True)
            pixels = route.read_bytes()
            if len(pixels) != 224 * 136 or max(pixels) > 15 or pixels != fixed.read_bytes():
                raise AssertionError(f"Saved route {commands} differs from its fixed pose")
            if previous == pixels:
                raise AssertionError("Turning did not change the viewport")
            previous = pixels
        if subprocess.run([*base, str(route), "--route", commands],
                          capture_output=True).returncode == 0:
            raise AssertionError("Existing output was not protected")
        invalid = root / "invalid.raw"
        if (subprocess.run([*base, str(invalid), "--route", "LFFX"],
                           capture_output=True).returncode == 0 or invalid.exists()):
            raise AssertionError("Invalid route produced a viewport")
    print("F31J saved runtime routes match their fixed-pose viewports")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
