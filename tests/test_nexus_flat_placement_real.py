#!/usr/bin/env python3
"""Verify the bounded flat placement against retained title scene nodes."""
import os
from pathlib import Path
import subprocess
import sys


def main():
    bundle = os.environ.get('FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE')
    lev00 = os.environ.get('FIRESTAFF_NEXUS_TITLE_CAMERA_LEV00')
    if not bundle or not lev00 or len(sys.argv) != 2:
        print('Nexus title scene evidence not configured')
        return 77
    script = Path(__file__).resolve().parents[1] / 'scripts/verify_nexus_flat_placement.py'
    return subprocess.run([
        sys.executable, str(script), '--wram', str(Path(bundle) / 'wram-hi.bin'),
        '--lev00', lev00, '--library', sys.argv[1],
    ], check=False).returncode


if __name__ == '__main__':
    sys.exit(main())
