#!/usr/bin/env python3
"""Compare Nexus projection against retained SH2 trace evidence."""
import os
from pathlib import Path
import subprocess
import sys


def main():
    capture = os.environ.get('FIRESTAFF_NEXUS_VERTEX_CAPTURE')
    lev01 = os.environ.get('FIRESTAFF_NEXUS_VERTEX_LEV01')
    if not capture or not lev01 or len(sys.argv) != 2:
        print('Nexus vertex trace evidence not configured')
        return 77
    script = Path(__file__).resolve().parents[1] / 'scripts/verify_nexus_captured_vertices.py'
    return subprocess.run([
        sys.executable, str(script), '--capture', capture, '--lev01', lev01,
        '--binder', sys.argv[1], '--projector', sys.argv[1],
    ], check=False).returncode


if __name__ == '__main__':
    sys.exit(main())
