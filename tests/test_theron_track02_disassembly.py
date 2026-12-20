"""Optional original-media checks for the Theron bank disassembler."""
import importlib.util
import os
from pathlib import Path
import shutil
import subprocess
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location(
    "theron_disassembly", ROOT / "scripts/disassemble_theron_track02.py"
)
disassembly = importlib.util.module_from_spec(spec)
spec.loader.exec_module(disassembly)


class OriginalTrackTests(unittest.TestCase):
    def check_region(self, region, variable, address):
        path = os.environ.get(variable)
        if not path:
            self.skipTest(f"{variable} is not set")
        track = Path(path)
        found, base, _ = disassembly.identify(track)
        self.assertEqual(found, region)
        self.assertEqual(disassembly.read_window(track, base, 0x6a, address, 2),
                         bytes((0x80, 0x08)))
        combined = disassembly.read_window(track, base, 0x6a, 0xc7fe, 4)
        separate = (disassembly.read_window(track, base, 0x6a, 0xc7fe, 2) +
                    disassembly.read_window(track, base, 0x6a, 0xc800, 2))
        self.assertEqual(combined, separate)
        with self.assertRaises(ValueError):
            disassembly.read_window(track, base, 0x6a, 0xdfff, 2)
        scratch = os.environ.get("FIRESTAFF_TEST_SCRATCH_ROOT")
        if scratch and shutil.which("da65"):
            result = subprocess.run(
                ["python3", str(ROOT / "scripts/disassemble_theron_track02.py"),
                 str(track), "--bank", "0x6a", "--address", hex(address),
                 "--length", "2", "--scratch-dir", scratch],
                capture_output=True, text=True, check=True,
            )
            self.assertIn('.setcpu "huc6280"', result.stdout)
            self.assertIn("bra", result.stdout)

    def test_jp(self):
        self.check_region("jp", "FIRESTAFF_THERON_TRACK02_JP_RAW", 0xce0c)

    def test_us(self):
        self.check_region("us", "FIRESTAFF_THERON_TRACK02_RAW", 0xce1f)


    def check_iso(self, region, variable, raw_variable, address):
        path = os.environ.get(variable)
        if not path:
            self.skipTest(f"{variable} is not set")
        track = Path(path)
        found, base, identity = disassembly.identify(track)
        self.assertEqual(found, region)
        self.assertIn(identity, disassembly.ISO_PREGAP)
        self.assertEqual(disassembly.read_window(track, base, 0x6a, address, 2, identity),
                         bytes((0x80, 0x08)))
        with self.assertRaises(ValueError):
            disassembly.read_window(track, base, 0x6a, 0xdfff, 2, identity)
        raw = os.environ.get(raw_variable)
        if raw:
            self.assertEqual(disassembly.read_window(track, base, 0x6a, 0xc7fe, 4, identity),
                             disassembly.read_window(Path(raw), base, 0x6a, 0xc7fe, 4))
        scratch = os.environ.get("FIRESTAFF_TEST_SCRATCH_ROOT")
        if scratch and shutil.which("da65"):
            result = subprocess.run(
                ["python3", str(ROOT / "scripts/disassemble_theron_track02.py"),
                 str(track), "--bank", "0x6a", "--address", hex(address),
                 "--length", "2", "--scratch-dir", scratch],
                capture_output=True, text=True, check=True,
            )
            self.assertIn('.setcpu "huc6280"', result.stdout)
            self.assertIn("bra", result.stdout)

    def test_jp_iso(self):
        self.check_iso("jp", "FIRESTAFF_THERON_TRACK02_JP_ISO",
                       "FIRESTAFF_THERON_TRACK02_JP_RAW", 0xce0c)

    def test_us_iso(self):
        self.check_iso("us", "FIRESTAFF_THERON_TRACK02_US_ISO",
                       "FIRESTAFF_THERON_TRACK02_RAW", 0xce1f)


if __name__ == "__main__":
    result = unittest.main(exit=False).result
    if result.testsRun == len(result.skipped):
        raise SystemExit(77)
    raise SystemExit(0 if result.wasSuccessful() else 1)
