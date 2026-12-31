"""Reproduce the checked-in mapper lift and compare its native instructions."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

root=Path(__file__).resolve().parents[1]
track=os.environ.get("FIRESTAFF_THERON_TRACK02_JP_ISO")
probe=os.environ.get("THERON_MAPPER_LIFT_PROBE")
if not track or not probe:
    sys.exit(77)
with tempfile.TemporaryDirectory() as directory:
    output=Path(directory)/"mapper.h"
    subprocess.run([sys.executable,str(root/"scripts/generate_theron_huc_mapper.py"),track,str(output)],check=True)
    if output.read_bytes()!=(root/"include/theron_v1_lift_mapper.h").read_bytes():
        raise SystemExit("Generated mapper differs from checked-in source")
    subprocess.run([probe,track],check=True)
