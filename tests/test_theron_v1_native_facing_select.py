"""Verify authentic lookup traces and reject corrupted copies."""
import hashlib
import os
import sys
from pathlib import Path
import subprocess
import unittest

CAPTURE_SHA256 = {
    'select1.bin': '323c59f71229283dbeefd5c71350c678313a042b5db921ef104680267ca2babf',
    'select2.bin': '4a0f4e292a913c59ee3fd958b6c5fd2c3196ddc29cecfb053a2d6e61256b1fe3',
}

class NativeFacingSelectComparison(unittest.TestCase):
    def compare(self, data, iso=None, executable=None):
        return subprocess.run([executable or os.environ['THERON_POSTLOOKUP_COMPARE'], '-',
                               iso or os.environ['FIRESTAFF_THERON_TRACK02_JP_ISO']],
                              input=data, capture_output=True, check=False)

    def test_authentic_and_corruptions(self):
        root = Path(os.environ['FIRESTAFF_THERON_FACING_SELECT_CAPTURE_DIR'])
        for name in ('select1.bin', 'select2.bin'):
            with self.subTest(capture=name):
                data = (root / name).read_bytes()
                self.assertEqual(hashlib.sha256(data).hexdigest(), CAPTURE_SHA256[name])
                good = self.compare(data)
                self.assertEqual(good.returncode, 0, good.stderr.decode())
                self.assertIn(b'source boundary reached, CD RAM matches', good.stdout)
                count = (len(data) - 8 - 2 * 262144) // 8214
                self.assertEqual(good.stdout.count(b' OK\n'), count - 1)
                for offset in (0, 8 + 6 * 8192 + 0x1fc, 8 + 262144 + 8,
                               8 + 262144 + 8214 + 2,
                               8 + 262144 + 8214 + 6,
                               8 + 262144 + 8214 + 7,
                               8 + 262144 + 8214 + 22 + 4096,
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
                    self.assertIn(b'c156 -> c157', bad.stdout)

if __name__ == '__main__':
    if not all(os.environ.get(key) for key in ('THERON_POSTLOOKUP_COMPARE',
            'FIRESTAFF_THERON_TRACK02_JP_ISO', 'FIRESTAFF_THERON_FACING_SELECT_CAPTURE_DIR')):
        sys.exit(77)
    unittest.main()
