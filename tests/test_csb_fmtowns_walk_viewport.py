#!/usr/bin/env python3
"""Verify bounded runtime forward steps against Tsugaru viewport digests."""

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
    # Tsugaru F31E was advanced with the forward control. RAM confirmed
    # (9, step, south); each capture matched the native positional export.
    digests = (
        "dd987d665e8f519fd71a2e30a3f9876d5468892de870d5473af8a34805421642",
        "9f3035ee69a923180c7f6a500680d09c66cd1fcb420410f08fd223998f55a429",
        "f924fcd108e00c88bf31a7089695e23fc6a719650a26962937ef427642bd1364",
        "ec5db9311b33aded7cb836f9ebe93d463b5d2f8f0cacef7725d63a72ee5e2c5f",
    )
    with tempfile.TemporaryDirectory(dir=work_dir) as directory:
        for step, digest in enumerate(digests):
            output = Path(directory) / f"step-{step}.raw"
            command = [probe, "en", data, "--walk-forward", str(output), str(step)]
            run = subprocess.run(command, capture_output=True, text=True, check=True)
            if run.stdout.strip() != f"level=0 x=9 y={step} direction=2":
                raise AssertionError(f"Unexpected runtime pose: {run.stdout!r}")
            raster = output.read_bytes()
            if len(raster) != 224 * 136 or hashlib.sha256(raster).hexdigest() != digest:
                raise AssertionError(f"F31E forward step {step} raster changed")
            if subprocess.run(command, capture_output=True).returncode == 0:
                raise AssertionError("Existing output was not protected")
        for invalid in ("-1", "33", "bad"):
            output = Path(directory) / "invalid.raw"
            run = subprocess.run(
                [probe, "en", data, "--walk-forward", str(output), invalid],
                capture_output=True,
            )
            if run.returncode == 0 or output.exists():
                raise AssertionError("Invalid step count was accepted")
        # A long walk reaches a blocked/unsupported step and must fail closed.
        output = Path(directory) / "blocked.raw"
        for arguments in (("--walk-forward", str(output), "32"),
                          ("--walk-forward", str(output), "9", "0", "2")):
            run = subprocess.run([probe, "en", data, *arguments], capture_output=True)
            if run.returncode == 0 or output.exists():
                raise AssertionError("Invalid walk request produced a raster")
    print("F31E bounded runtime forward steps 0–3 match Tsugaru viewport digests")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
