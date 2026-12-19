#!/usr/bin/env python3
"""Run the optional original System Card PSG dispatch byte check."""
import os
import subprocess
import sys
from pathlib import Path

path = os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
if not path:
    print("SKIP: private System Card 3 firmware not staged")
    raise SystemExit(77)
checker = Path(__file__).resolve().parents[1] / "tools/theron/verify_syscard_psg_dispatch.py"
raise SystemExit(subprocess.call([sys.executable, str(checker), path]))
