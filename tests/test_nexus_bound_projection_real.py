#!/usr/bin/env python3
"""Verify relocated Nexus scene binding and projection on retained evidence."""
import os
from pathlib import Path
import subprocess
import sys


def main():
    bundle = os.environ.get('FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE')
    dm = os.environ.get('FIRESTAFF_NEXUS_TITLE_CAMERA_DM_BIN')
    lev = os.environ.get('FIRESTAFF_NEXUS_TITLE_CAMERA_LEV00')
    if not all((bundle, dm, lev)) or len(sys.argv) != 3:
        print('Nexus scene evidence not configured')
        return 77
    scripts = Path(__file__).resolve().parents[1] / 'scripts'
    wram = str(Path(bundle) / 'wram-hi.bin')
    commands = [
        [sys.executable, str(scripts / 'verify_nexus_relocated_scene_directory.py'),
         '--wram', wram, '--lev00', lev, '--library', sys.argv[1]],
        [sys.executable, str(scripts / 'verify_nexus_bound_projection.py'),
         '--wram', wram, '--dm', dm, '--lev00', lev,
         '--scene-library', sys.argv[1], '--probe', sys.argv[2]],
    ]
    for command in commands:
        result = subprocess.run(command, check=False)
        if result.returncode:
            return result.returncode
    return 0


if __name__ == '__main__':
    sys.exit(main())
