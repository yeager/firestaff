#!/usr/bin/env python3
"""Run the retained title scene capture verifier when evidence is available."""
import os
from pathlib import Path
import subprocess
import sys

OPTIONS = {
    'bundle': 'FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE',
    'library': 'FIRESTAFF_NEXUS_TITLE_CAMERA_LIBRARY',
    'dm-bin': 'FIRESTAFF_NEXUS_TITLE_CAMERA_DM_BIN',
    'lev00': 'FIRESTAFF_NEXUS_TITLE_CAMERA_LEV00',
    'reference-wram': 'FIRESTAFF_NEXUS_TITLE_CAMERA_REFERENCE_WRAM',
}


def main():
    values = {name: os.environ.get(key) for name, key in OPTIONS.items()}
    if len(sys.argv) > 1:
        values['library'] = sys.argv[1]
    if any(not value for value in values.values()):
        print('Title camera capture evidence not configured')
        return 77
    script = Path(__file__).resolve().parents[1] / 'scripts/verify_nexus_title_scene_camera.py'
    command = [sys.executable, str(script)]
    for option, value in values.items():
        command.extend(['--' + option, value])
    return subprocess.run(command, check=False).returncode


if __name__ == '__main__':
    sys.exit(main())
