"""Check reproducibility and differential execution using private JP media."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
if not all(os.environ.get(k) for k in (
    "FIRESTAFF_THERON_TRACK02_JP_ISO", "THERON_VISIBILITY_LIFT_PROBE"
)):
    sys.exit(77)
track = Path(os.environ["FIRESTAFF_THERON_TRACK02_JP_ISO"])
if hashlib.md5(track.read_bytes()).hexdigest() != "62a39bbf43415c9739c41c2481080a49":
    raise SystemExit("Unexpected JP Track 02 image")
with tempfile.TemporaryDirectory() as directory:
    generated = Path(directory) / "visibility.c"
    subprocess.run([sys.executable, str(root / "scripts/generate_theron_huc_visibility.py"),
                    str(track), str(generated)], check=True)
    if generated.read_bytes() != (root / "src/theron/theron_v1_lift_visibility.c").read_bytes():
        raise SystemExit("Generated visibility owner differs")
subprocess.run([os.environ["THERON_VISIBILITY_LIFT_PROBE"], str(track)], check=True)
