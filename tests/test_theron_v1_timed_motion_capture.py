#!/usr/bin/env python3
"""Verify original pre-TII captures before exercising the native timed owner."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / "scripts"))
from verify_theron_pretii import verify


class TimedMotionCapture(unittest.TestCase):
    def test_native_timed_position_and_classification(self):
        track = Path(os.environ["FIRESTAFF_THERON_TRACK02_JP_ISO"])
        self.assertEqual(hashlib.md5(track.read_bytes()).hexdigest(),
                         "62a39bbf43415c9739c41c2481080a49")
        captures = Path(os.environ["FIRESTAFF_THERON_PRE_TII_CAPTURE_DIR"])
        for run in (2, 3):
            with self.subTest(run=run):
                snapshot = captures / f"pre{run}.bin"
                logs = captures / f"run{run}"
                verify(snapshot.read_bytes(), (logs / "motion.trace").read_text(),
                       (logs / "mednafen.log").read_text())
                subprocess.run([os.environ["THERON_MOTION_TIMED_PROBE"],
                                str(track), str(snapshot)], check=True)


if __name__ == "__main__":
    if not all(os.environ.get(key) for key in (
        "FIRESTAFF_THERON_TRACK02_JP_ISO", "FIRESTAFF_THERON_PRE_TII_CAPTURE_DIR",
        "THERON_MOTION_TIMED_PROBE"
    )):
        sys.exit(77)
    unittest.main()
