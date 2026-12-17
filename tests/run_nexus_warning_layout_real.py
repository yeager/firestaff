#!/usr/bin/env python3
"""Run Japanese warning regressions with verified local retail data."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

WARNING_SHA256 = '8783fa9defda0a358d0474da56480d476b5511c8ca6d3eb61fe097c5697d44ab'


def main():
    root = Path(os.environ.get('FIRESTAFF_NEXUS_DATA_DIR', Path.home() / '.firestaff/data/nexus'))
    dm = root / 'DM.BIN'
    configured = os.environ.get('FIRESTAFF_NEXUS_WARNING_JA')
    candidates = [Path(configured)] if configured else [root / 'WARNING-JA.BIN', root / 'WARNING.BIN']
    warning = next((p for p in candidates if p.is_file()
                    and hashlib.sha256(p.read_bytes()).hexdigest() == WARNING_SHA256), None)
    if configured and warning is None:
        print('Configured Japanese WARNING.BIN does not match the retail hash', file=sys.stderr)
        return 1
    if len(sys.argv) != 2 or not dm.is_file() or warning is None:
        print('Japanese Nexus warning data not configured')
        return 77
    return subprocess.run([sys.argv[1], str(dm), str(warning)], check=False).returncode


if __name__ == '__main__':
    sys.exit(main())
