#!/usr/bin/env python3
"""Verify the New Game texture bank and native allocator against retail evidence."""
import os
from pathlib import Path
import subprocess
import sys


def main():
    capture = os.environ.get("FIRESTAFF_NEXUS_NEW_GAME_CAPTURE_DIR")
    level = os.environ.get("FIRESTAFF_NEXUS_GRID_LEVEL01")
    if not capture or not level or len(sys.argv) != 2:
        print("Nexus New Game texture evidence not configured")
        return 77
    verifier = Path(__file__).resolve().parents[1] / "scripts/verify_nexus_new_game_texture_bank.py"
    return subprocess.run(
        [sys.executable, str(verifier), capture, level, "--replay", sys.argv[1]],
        check=False,
    ).returncode


if __name__ == "__main__":
    sys.exit(main())
