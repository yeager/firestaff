"""Optional tests use an operator-owned authentic capture; no game fixture is bundled."""
import os
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from verify_theron_coordinate_capture import validate


@unittest.skipUnless(os.environ.get("THERON_MOTION_TRACE"), "private trace required")
class CoordinateCaptureTests(unittest.TestCase):
    def setUp(self):
        self.lines = Path(os.environ["THERON_MOTION_TRACE"]).read_text(
            encoding="ascii").splitlines()

    def test_authentic_capture(self):
        pairs, changed = validate(self.lines)
        self.assertGreater(pairs, 0)
        self.assertGreater(len(changed), 0)

    def test_corrupted_completion(self):
        lines = list(self.lines)
        i = next(i for i, line in enumerate(lines) if line.startswith("event=tii_after"))
        fields = dict(part.split("=", 1) for part in lines[i].split())
        fields["x"] = f"{int(fields['x'], 16) ^ 1:02x}"
        lines[i] = " ".join(f"{key}={value}" for key, value in fields.items())
        with self.assertRaisesRegex(ValueError, "destination differs"):
            validate(lines)

    def test_missing_completion(self):
        lines = list(self.lines)
        i = next(i for i, line in enumerate(lines) if line.startswith("event=tii_after"))
        lines = lines[:i]
        with self.assertRaisesRegex(ValueError, "incomplete TII"):
            validate(lines)

    def test_wrong_bank(self):
        lines = list(self.lines)
        i = next(i for i, line in enumerate(lines) if line.startswith("event=tii_before"))
        fields = dict(part.split("=", 1) for part in lines[i].split())
        mpr = bytearray.fromhex(fields["mpr"])
        mpr[6] ^= 1
        fields["mpr"] = mpr.hex()
        lines[i] = " ".join(f"{key}={value}" for key, value in fields.items())
        with self.assertRaisesRegex(ValueError, "unexpected TII bank"):
            validate(lines)


if __name__ == "__main__":
    unittest.main()
