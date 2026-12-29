#!/usr/bin/env python3
"""Check strict and observed wall commands against the F31 Tsugaru route."""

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
        return 77

    with tempfile.TemporaryDirectory(dir=work_dir) as directory:
        for language in ("en", "ja"):
            observed = Path(directory) / f"{language}-observed.raw"
            run = subprocess.run(
                [probe, language, data, "--route-observe", str(observed), "FFRFFLFB"],
                capture_output=True, text=True, check=True)
            raster = observed.read_bytes()
            # Both Tsugaru editions retained (7,2,S) after F and B hit
            # walls. The digest covers the indexed viewport at that pose.
            if (run.stdout.strip() != "level=0 x=7 y=2 direction=2" or
                    len(raster) != 224 * 136 or max(raster) > 15 or
                    hashlib.sha256(raster).hexdigest() !=
                    "357667e0c77b8b8fe768c4cf1f0073a202649e755d3d2649acb3e5dc30c7dd3d"):
                raise AssertionError(f"{language} observed wall route changed")

            strict = Path(directory) / f"{language}-strict.raw"
            run = subprocess.run(
                [probe, language, data, "--route", str(strict), "FFRFFLFB"],
                capture_output=True)
            if run.returncode == 0 or strict.exists():
                raise AssertionError(f"{language} strict route accepted a wall")

    print("F31E/J observed wall routes match and strict routes reject walls")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
