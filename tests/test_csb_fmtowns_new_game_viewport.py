#!/usr/bin/env python3
"""Check F31E/J new-game headings against verified native raster digests."""

import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    probe, work_dir, edition = sys.argv[1:]
    if edition not in ("en", "ja"):
        raise ValueError("Expected en or ja")
    env = os.environ.copy()
    env["FIRESTAFF_CSB_FMTOWNS_GAME_LANGUAGE"] = edition
    data = os.environ.get("FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR")
    if not data or not Path(data).exists():
        print("SKIP: original FM Towns media not available")
        return 77
    # Both editions were compared against matching paused Tsugaru
    # captures. The captures and RAM dumps remain private.
    expected = {
        2: "dd987d665e8f519fd71a2e30a3f9876d5468892de870d5473af8a34805421642",
        3: "653d2d4afe6979be03db579b09940f395ac3d4c51a1f4a69849d0d189a7f19d5",
        0: "91ff6ddd3639bc76c6c82a78de63a63674b5822dc864432ff0db4275fea17474",
        1: "666d3a2c14f142a1c5bdc07d72c813e1a7686d67d3097e9bd64e0b480ebcaee0",
    }
    with tempfile.TemporaryDirectory(dir=work_dir) as directory:
        for direction, digest in expected.items():
            output = Path(directory) / f"viewport-{direction}.raw"
            command = [probe, edition, data, "--new-game", str(output)]
            # Keep the default launch pose under test as well as the turns.
            if direction != 2:
                command.extend(["9", "0", str(direction)])
            run = subprocess.run(command, capture_output=True, text=True, check=True, env=env)
            raster = output.read_bytes()
            if run.stdout.strip() != f"level=0 x=9 y=0 direction={direction}":
                raise AssertionError(f"Unexpected new-game pose: {run.stdout!r}")
            if len(raster) != 224 * 136 or any(pixel > 15 for pixel in raster):
                raise AssertionError("Invalid indexed viewport")
            if hashlib.sha256(raster).hexdigest() != digest:
                raise AssertionError(f"F31{edition.upper()} direction {direction} raster changed")
            # Export must never overwrite an existing file.
            retry = subprocess.run(command, capture_output=True, env=env)
            if retry.returncode == 0 or output.read_bytes() != raster:
                raise AssertionError("Existing output was not protected")
        # A missing save must still use the authenticated save path.
        missing = Path(directory) / "missing.raw"
        invalid = subprocess.run(
            [probe, edition, data, str(Path(directory) / "missing.dat"), str(missing)],
            capture_output=True, env=env,
        )
        if invalid.returncode == 0 or missing.exists():
            raise AssertionError("Missing save was accepted")
    print(f"F31{edition.upper()} new-game four headings and 121856 indexed pixels verified")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
