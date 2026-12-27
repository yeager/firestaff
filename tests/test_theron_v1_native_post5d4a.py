"""Verify the JP slot copy and return against the original media."""
import hashlib
import os
from pathlib import Path
import subprocess
import unittest


@unittest.skipUnless(os.environ.get("FIRESTAFF_THERON_POST5D4A_CAPTURE_DIR"),
                     "private capture required")
class NativePost5D4AComparison(unittest.TestCase):
    def test_authentic_and_corruptions(self):
        data = (Path(os.environ["FIRESTAFF_THERON_POST5D4A_CAPTURE_DIR"]) /
                "probe1.bin").read_bytes()
        self.assertEqual(hashlib.sha256(data).hexdigest(),
                         "7628fba46372dbf12040edc55d722a29c137e12d594cdad296018fa5d8475781")
        command = [os.environ["THERON_POSTLOOKUP_COMPARE"], "-",
                   os.environ["FIRESTAFF_THERON_TRACK02_JP_ISO"]]

        def compare(capture):
            return subprocess.run(command, input=capture, capture_output=True, check=False)

        result = compare(data)
        self.assertEqual(result.returncode, 0, result.stderr.decode())
        self.assertIn(b"source boundary reached, CD RAM matches", result.stdout)
        self.assertIn(b"c162 -> 5d4a", result.stdout)
        self.assertEqual(result.stdout.count(b" OK\n"), 457)
        for offset in (0, 8 + 262144 + 454 * 8214 + 5,
                       8 + 262144 + 455 * 8214 + 22 + 0x1e7, len(data) - 1):
            damaged = bytearray(data)
            damaged[offset] ^= 1
            with self.subTest(offset=offset):
                self.assertNotEqual(compare(damaged).returncode, 0)
        self.assertNotEqual(compare(data[:-1]).returncode, 0)
