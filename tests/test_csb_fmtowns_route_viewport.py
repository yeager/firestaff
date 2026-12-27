#!/usr/bin/env python3
"""Compare bounded mixed runtime commands with F31E Tsugaru captures."""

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
    # Ten forward clicks reach the wall. The following turns and eastward
    # step were captured in Tsugaru with the paused RAM pose checked.
    cases = (
        ("R", (9, 10, 3), "666d3a2c14f142a1c5bdc07d72c813e1a7686d67d3097e9bd64e0b480ebcaee0"),
        ("RL", (9, 10, 2), "ae60d8b691e2b69234387cee81684fb48ba47d6469e79d9f02413797992d46a5"),
        ("RLL", (9, 10, 1), "b16e65a12ad72979931dc68345ee0c7f3d1963b33a1cd505047b3589988719b5"),
        ("RLLF", (10, 10, 1), "0886e4edbcb78786fc7904b8109fe710d0abdab2a95e03bba14d90628c5142dd"),
        ("RLLFB", (9, 10, 1), "b16e65a12ad72979931dc68345ee0c7f3d1963b33a1cd505047b3589988719b5"),
        ("RLLFBl", (9, 9, 1), "de2f094875984069f7e43775b1f2be03e0a09dcf732b344b4415712d8627ce91"),
        ("RLLFBlr", (9, 10, 1), "b16e65a12ad72979931dc68345ee0c7f3d1963b33a1cd505047b3589988719b5"),
    )
    with tempfile.TemporaryDirectory(dir=work_dir) as directory:
        for i, (suffix, (x, y, direction), digest) in enumerate(cases):
            output = Path(directory) / f"route-{i}.raw"
            command = [probe, "en", data, "--route", str(output), "F" * 10 + suffix]
            run = subprocess.run(command, capture_output=True, text=True, check=True)
            if run.stdout.strip() != f"level=0 x={x} y={y} direction={direction}":
                raise AssertionError(f"Unexpected route pose: {run.stdout!r}")
            raster = output.read_bytes()
            if len(raster) != 224 * 136 or hashlib.sha256(raster).hexdigest() != digest:
                raise AssertionError(f"F31E route {suffix} raster changed")
        # Tsugaru reached (17,6) east via normal movement. Its complete
        # viewport matched this canonical raster, including the door button
        # whose native framebuffer uses palette registers 0x10..0x1f.
        door = Path(directory) / "door.raw"
        subprocess.run([probe, "en", data, "--new-game", str(door),
                        "17", "6", "1"], capture_output=True, check=True)
        raster = door.read_bytes()
        if (len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "b913ddbf611fc0a82553be55316138a56147ec83e2871054eea24d1f341cf354"):
            raise AssertionError("F31E natural door viewport changed")
        output = Path(directory) / "invalid.raw"
        for route in ("F" * 11, "F" * 33, "X"):
            run = subprocess.run([probe, "en", data, "--route", str(output), route],
                                 capture_output=True)
            if run.returncode == 0 or output.exists():
                raise AssertionError("Invalid or blocked route was accepted")
    print("F31E mixed runtime commands match seven Tsugaru viewports")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
