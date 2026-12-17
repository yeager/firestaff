#!/usr/bin/env python3
"""Run the normalized grid center verifier on three authenticated snapshots."""
import os
from pathlib import Path
import subprocess
import sys


def main():
    names = ("FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE",
             "FIRESTAFF_NEXUS_TITLE_CAMERA_CONTROL_BUNDLE",
             "FIRESTAFF_NEXUS_TITLE_CAMERA_UP_BUNDLE")
    bundles = [os.environ.get(name) for name in names]
    dm = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_DM_BIN")
    if not all(bundles) or not dm or len(sys.argv) != 2:
        print("Nexus camera evidence not configured")
        return 77
    script = Path(__file__).resolve().parents[1] / "scripts/verify_nexus_live_grid_center.py"
    return subprocess.run([sys.executable, str(script), "--wram",
                           *(str(Path(bundle) / "wram-hi.bin") for bundle in bundles),
                           "--dm", dm, "--library", sys.argv[1]], check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
