#!/usr/bin/env python3
"""Run a native trace checker when its private capture is supplied."""
import os
import subprocess
import sys

if len(sys.argv) != 3:
    raise SystemExit(2)
path = os.environ.get(sys.argv[1])
if not path:
    print("SKIP: private capture is unavailable")
    raise SystemExit(77)
raise SystemExit(subprocess.run([sys.argv[2], path], check=False).returncode)
