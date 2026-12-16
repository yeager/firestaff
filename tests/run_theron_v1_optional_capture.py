#!/usr/bin/env python3
"""Run a native trace checker when its private capture is supplied."""
import os
import subprocess
import sys

if len(sys.argv) not in (3, 4):
    raise SystemExit(2)
path = os.environ.get(sys.argv[1])
if not path:
    print("SKIP: private capture is unavailable")
    raise SystemExit(77)
command = [sys.argv[2], path]
if len(sys.argv) == 4:
    command.append(path + sys.argv[3])
raise SystemExit(subprocess.run(command, check=False).returncode)
