#!/usr/bin/env python3
"""Run the Japanese warning layout regression with local retail data."""
import os
from pathlib import Path
import subprocess
import sys


def main():
    root = Path(os.environ.get('FIRESTAFF_NEXUS_DATA_DIR', Path.home() / '.firestaff/data/nexus'))
    dm, warning = root / 'DM.BIN', root / 'WARNING.BIN'
    if len(sys.argv) != 2 or not dm.is_file() or not warning.is_file():
        print('Japanese Nexus warning data not configured')
        return 77
    return subprocess.run([sys.argv[1], str(dm), str(warning)], check=False).returncode


if __name__ == '__main__':
    sys.exit(main())
