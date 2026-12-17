#!/usr/bin/env python3
"""Verify floor-decoration placements against authentic title evidence."""
import os
from pathlib import Path
import subprocess
import sys


def main():
    bundle = os.environ.get('FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE')
    lev00 = os.environ.get('FIRESTAFF_NEXUS_TITLE_CAMERA_LEV00')
    dm = os.environ.get('FIRESTAFF_NEXUS_TITLE_CAMERA_DM_BIN')
    if not all((bundle, lev00, dm)) or len(sys.argv) != 2:
        print('Nexus title scene evidence not configured')
        return 77
    script = Path(__file__).resolve().parents[1] / 'scripts/verify_nexus_floor_decoration.py'
    return subprocess.run([
        sys.executable, str(script), '--wram', str(Path(bundle) / 'wram-hi.bin'),
        '--lev00', lev00, '--dm', dm, '--library', sys.argv[1],
    ], check=False).returncode


if __name__ == '__main__':
    sys.exit(main())
