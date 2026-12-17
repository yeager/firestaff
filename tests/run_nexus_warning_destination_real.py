#!/usr/bin/env python3
"""Verify warning destination mapping with retail code and captured WRAM."""
import os
from pathlib import Path
import subprocess
import sys


def main():
    root = Path(os.environ.get('FIRESTAFF_NEXUS_DATA_DIR', Path.home() / '.firestaff/data/nexus'))
    bundle = os.environ.get('FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE')
    if len(sys.argv) != 2 or not bundle:
        return 77
    dm, ram = root / 'DM.BIN', Path(bundle) / 'wram-hi.bin'
    if not dm.is_file() or not ram.is_file():
        return 77
    return subprocess.run([sys.argv[1], str(dm), str(ram)], check=False).returncode


if __name__ == '__main__':
    sys.exit(main())
