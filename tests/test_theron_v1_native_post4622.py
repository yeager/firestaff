"""Verify authentic timed far-helper traces and reject corrupted copies."""
import hashlib
import os
import sys
from pathlib import Path
import subprocess
import unittest

CAPTURE_SHA256 = {
    'probe3.bin': '22282971b9eacfc0a4380f7161f36e13f9c21f9b595beb5c738a9c7679d1d923',
}

@unittest.skipUnless(os.environ.get('FIRESTAFF_THERON_POST4622_CAPTURE_DIR'), 'private capture required')
class NativePost4622Comparison(unittest.TestCase):
    def compare(self, data, iso=None, executable=None):
        return subprocess.run([executable or os.environ['THERON_POSTLOOKUP_COMPARE'], '-',
                               iso or os.environ['FIRESTAFF_THERON_TRACK02_JP_ISO']],
                              input=data, capture_output=True, check=False)

    def test_authentic_and_corruptions(self):
        root = Path(os.environ['FIRESTAFF_THERON_POST4622_CAPTURE_DIR'])
        for name in ('probe3.bin',):
            with self.subTest(capture=name):
                data = (root / name).read_bytes()
                self.assertEqual(hashlib.sha256(data).hexdigest(), CAPTURE_SHA256[name])
                good = self.compare(data)
                self.assertEqual(good.returncode, 0, good.stderr.decode())
                self.assertIn(b'source boundary reached, CD RAM matches', good.stdout)
                count = (len(data) - 8 - 2 * 262144) // 8214
                self.assertEqual(count, 297)
                self.assertEqual(good.stdout.count(b' OK\n'), count - 1)
                for offset in (0, 8 + 6 * 8192 + 0x1fc, 8 + 262144 + 8,
                               8 + 262144 + 8214 + 2,
                               8 + 262144 + 8214 + 6,
                               8 + 262144 + 8214 + 7,
                               8 + 262144 + 8214 + 22 + 4096,
                               8 + 262144 + (count - 1) * 8214 + 15,
                               len(data) - 262144 - 1, len(data) - 1):
                    damaged = bytearray(data)
                    damaged[offset] ^= 1
                    with self.subTest(offset=offset):
                        self.assertNotEqual(self.compare(damaged).returncode, 0)
                for damaged in (data[:-1], data + b'X'):
                    self.assertNotEqual(self.compare(damaged).returncode, 0)
                self.assertNotEqual(self.compare(data, '/dev/null').returncode, 0)
                if os.environ.get('THERON_UNFIXED_MAIN_COMPARE'):
                    bad = subprocess.run([os.environ['THERON_UNFIXED_MAIN_COMPARE'], '-',
                                          os.environ['FIRESTAFF_THERON_TRACK02_JP_ISO']],
                                         input=data, capture_output=True, check=False)
                    self.assertNotEqual(bad.returncode, 0)
                    self.assertIn(b'native state mismatch', bad.stderr)
                    self.assertIn(b'4622 ->', bad.stdout)

if __name__ == '__main__':
    if not all(os.environ.get(key) for key in ('THERON_POSTLOOKUP_COMPARE',
            'FIRESTAFF_THERON_TRACK02_JP_ISO', 'FIRESTAFF_THERON_POST4622_CAPTURE_DIR')):
        sys.exit(77)
    unittest.main()
