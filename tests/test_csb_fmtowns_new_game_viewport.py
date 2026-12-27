#!/usr/bin/env python3
"""Check the F31E new-game viewport against its verified native raster digest."""

import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    probe, work_dir = sys.argv[1:]
    data = os.environ.get("FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR")
    if not data or not Path(data).exists():
        print("SKIP: original FM Towns media not available")
        return 77
    # The expected raster was compared against a Tsugaru F31E capture at
    # the source new-game pose, using the original executable's palette.
    expected = "dd987d665e8f519fd71a2e30a3f9876d5468892de870d5473af8a34805421642"
    with tempfile.TemporaryDirectory(dir=work_dir) as directory:
        output = Path(directory) / "viewport.raw"
        command = [probe, "en", data, "--new-game", str(output)]
        run = subprocess.run(command, capture_output=True, text=True, check=True)
        raster = output.read_bytes()
        if run.stdout.strip() != "level=0 x=9 y=0 direction=2":
            raise AssertionError(f"Unexpected new-game pose: {run.stdout!r}")
        if len(raster) != 224 * 136 or any(pixel > 15 for pixel in raster):
            raise AssertionError("Invalid indexed viewport")
        if hashlib.sha256(raster).hexdigest() != expected:
            raise AssertionError("F31E new-game raster changed")
        # Export must never overwrite an existing file.
        retry = subprocess.run(command, capture_output=True)
        if retry.returncode == 0 or output.read_bytes() != raster:
            raise AssertionError("Existing output was not protected")
        # A missing save must still use the authenticated save path.
        missing = Path(directory) / "missing.raw"
        invalid = subprocess.run(
            [probe, "en", data, str(Path(directory) / "missing.dat"), str(missing)],
            capture_output=True,
        )
        if invalid.returncode == 0 or missing.exists():
            raise AssertionError("Missing save was accepted")
    print("F31E new-game pose and 30464 indexed pixels verified")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
