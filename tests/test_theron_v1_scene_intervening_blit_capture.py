#!/usr/bin/env python3
"""Check bounded blit behavior and, when staged, ordered private VWR commits."""
import os
import subprocess
import sys

subprocess.run([sys.argv[1]], check=True)
prefix = os.environ.get("FIRESTAFF_THERON_V1_INTERVENING_BLIT_CAPTURE")
if prefix:
    subprocess.run([sys.argv[1], prefix], check=True)
