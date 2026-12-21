#!/usr/bin/env python3
"""Verify private original-media pre-TII captures when available."""
import os
from pathlib import Path
import sys
import unittest

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
from verify_theron_pretii import verify

class CaptureTests(unittest.TestCase):
    def test_authentic_captures_and_corruption(self):
        root = Path(os.environ['FIRESTAFF_THERON_PRE_TII_CAPTURE_DIR'])
        for run in (2, 3):
            data = (root / f'pre{run}.bin').read_bytes()
            trace = (root / f'run{run}/motion.trace').read_text()
            log = (root / f'run{run}/mednafen.log').read_text()
            verify(data, trace, log)
            for offset in (*range(15), 15 + 0x40, 15 + 0x41,
                           15 + 0xb4, 15 + 0xb5):
                damaged = bytearray(data)
                damaged[offset] ^= 1
                with self.assertRaises(ValueError):
                    verify(damaged, trace, log)
            with self.assertRaises(ValueError):
                verify(data[:-1], trace, log)
            with self.assertRaises(ValueError):
                verify(data, trace.replace('host=0042', 'host=0000'), log)
            with self.assertRaises(ValueError):
                verify(data, trace, log.replace('host=0042', 'host=0000'))

if __name__ == '__main__':
    if not os.environ.get('FIRESTAFF_THERON_PRE_TII_CAPTURE_DIR'):
        print('Private Theron pre-TII captures are unavailable')
        sys.exit(77)
    unittest.main()
