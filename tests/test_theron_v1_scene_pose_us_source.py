"""Check the US pose projection against available authenticated media."""
import os
from pathlib import Path
import subprocess
import sys


def main():
    verifier = Path(__file__).resolve().parents[1] / "scripts/verify_theron_scene_pose_us.py"
    checked = 0
    for fmt, env in (("bin", "FIRESTAFF_THERON_TRACK02_RAW"),
                     ("iso", "FIRESTAFF_THERON_TRACK02_US_ISO")):
        path = os.environ.get(env)
        if path:
            subprocess.run([sys.executable, str(verifier), fmt, path, sys.argv[1]], check=True)
            checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
