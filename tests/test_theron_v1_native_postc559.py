"""Compare the original JP slot continuation after the second far return."""
import hashlib
import os
from pathlib import Path
import subprocess
import unittest


@unittest.skipUnless(os.environ.get("FIRESTAFF_THERON_POSTC559_CAPTURE_DIR"),
                     "private capture required")
class NativePostC559Comparison(unittest.TestCase):
    def test_authentic_and_corruptions(self):
        data = (Path(os.environ["FIRESTAFF_THERON_POSTC559_CAPTURE_DIR"]) /
                "probe1.bin").read_bytes()
        self.assertEqual(hashlib.sha256(data).hexdigest(),
                         "4fbf647deea2d1e70bf98fc3a66276e85b3af5f2fedeca0abbdb3e9e874901b6")
        command = [os.environ["THERON_POSTLOOKUP_COMPARE"], "-",
                   os.environ["FIRESTAFF_THERON_TRACK02_JP_ISO"]]

        def compare(capture):
            return subprocess.run(command, input=capture, capture_output=True, check=False)

        result = compare(data)
        self.assertEqual(result.returncode, 0, result.stderr.decode())
        self.assertIn(b"source boundary reached, CD RAM matches", result.stdout)
        self.assertIn(b"c565 -> c568", result.stdout)
        self.assertEqual(result.stdout.count(b" OK\n"), 446)
        for offset in (0, 8 + 262144 + 433 * 8214 + 6,
                       8 + 262144 + 438 * 8214 + 22 + 0xb6,
                       len(data) - 1):
            damaged = bytearray(data)
            damaged[offset] ^= 1
            with self.subTest(offset=offset):
                self.assertNotEqual(compare(damaged).returncode, 0)
        self.assertNotEqual(compare(data[:-1]).returncode, 0)
