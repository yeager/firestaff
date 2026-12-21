"""Verify the JP slot copy setup against an original-media trace."""
import hashlib
import os
from pathlib import Path
import subprocess
import unittest


@unittest.skipUnless(os.environ.get("FIRESTAFF_THERON_POSTC576_CAPTURE_DIR"),
                     "private capture required")
class NativePostC576Comparison(unittest.TestCase):
    def test_authentic_and_corruptions(self):
        data = (Path(os.environ["FIRESTAFF_THERON_POSTC576_CAPTURE_DIR"]) /
                "probe1.bin").read_bytes()
        self.assertEqual(hashlib.sha256(data).hexdigest(),
                         "23c6f48809299faed3f9acd0ad14ec63ab6c66c594f96c3c62a5bf7f0eaa59ae")
        command = [os.environ["THERON_POSTLOOKUP_COMPARE"], "-",
                   os.environ["FIRESTAFF_THERON_TRACK02_JP_ISO"]]

        def compare(capture):
            return subprocess.run(command, input=capture, capture_output=True, check=False)

        result = compare(data)
        self.assertEqual(result.returncode, 0, result.stderr.decode())
        self.assertIn(b"source boundary reached, CD RAM matches", result.stdout)
        self.assertIn(b"c160 -> c14e", result.stdout)
        self.assertEqual(result.stdout.count(b" OK\n"), 452)
        for offset in (0, 8 + 262144 + 447 * 8214 + 6,
                       8 + 262144 + 452 * 8214 + 15, len(data) - 1):
            damaged = bytearray(data)
            damaged[offset] ^= 1
            with self.subTest(offset=offset):
                self.assertNotEqual(compare(damaged).returncode, 0)
        self.assertNotEqual(compare(data[:-1]).returncode, 0)
