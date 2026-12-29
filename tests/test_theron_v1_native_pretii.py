#!/usr/bin/env python3
"""Exercise the native TII owner with private original JP pre-transfer RAM."""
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


class NativePreTii(unittest.TestCase):
    def test_captured_transfer(self):
        track = Path(os.environ["FIRESTAFF_THERON_TRACK02_JP_ISO"]).read_bytes()
        self.assertEqual(hashlib.md5(track).hexdigest(),
                         "62a39bbf43415c9739c41c2481080a49")
        # Track 02 ISO omits the 224-sector pregap.
        offset = 0x81800 + (0x6e - 0x68) * 8192 + (0xc1fc & 8191) - 224 * 2048
        code = track[offset:offset + 7]
        self.assertEqual(len(code), 7)
        captures = Path(os.environ["FIRESTAFF_THERON_PRE_TII_CAPTURE_DIR"])
        for run in (2, 3):
            with self.subTest(run=run):
                snapshot = captures / f"pre{run}.bin"
                logs = captures / f"run{run}"
                verify(snapshot.read_bytes(), (logs / "motion.trace").read_text(),
                       (logs / "mednafen.log").read_text())
                subprocess.run([os.environ["THERON_MOTION_NATIVE_PROBE"], "--snapshot",
                                str(snapshot), code.hex()], check=True)
                subprocess.run([os.environ["THERON_MOTION_NATIVE_PROBE"], "--snapshot-track",
                                str(snapshot), os.environ["FIRESTAFF_THERON_TRACK02_JP_ISO"]],
                               check=True)


if __name__ == "__main__":
    if not all(os.environ.get(key) for key in (
        "FIRESTAFF_THERON_TRACK02_JP_ISO", "FIRESTAFF_THERON_PRE_TII_CAPTURE_DIR",
        "THERON_MOTION_NATIVE_PROBE"
    )):
        sys.exit(77)
    unittest.main()
