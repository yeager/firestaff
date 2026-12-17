#!/usr/bin/env python3
"""Run the warning decision regression with the local Japanese DM.BIN."""
import os
from pathlib import Path
import subprocess
import sys


def main():
    root = Path(os.environ.get('FIRESTAFF_NEXUS_DATA_DIR', Path.home() / '.firestaff/data/nexus'))
    dm = root / 'DM.BIN'
    if len(sys.argv) != 2 or not dm.is_file():
        print('Japanese Nexus DM.BIN not configured')
        return 77
    return subprocess.run([sys.argv[1], str(dm)], check=False).returncode


if __name__ == '__main__':
    sys.exit(main())
