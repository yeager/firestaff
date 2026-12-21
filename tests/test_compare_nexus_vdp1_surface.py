#!/usr/bin/env python3
"""Exercise the local VDP1 comparison utility with controlled word surfaces."""
import importlib.util
from pathlib import Path
import struct
import unittest

SPEC = importlib.util.spec_from_file_location(
    "compare_nexus_vdp1_surface", Path(__file__).resolve().parents[1] / "scripts" / "compare_nexus_vdp1_surface.py")
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class SurfaceComparisonTest(unittest.TestCase):
    def test_bank_stride_and_ownership(self):
        native = bytearray(MODULE.WIDTH * MODULE.HEIGHT * 2)
        owners = bytearray(len(native))
        capture = bytearray(MODULE.BANK_BYTES * 2)
        # Put differences on the second row to exercise the hardware stride.
        for x, word in enumerate((0x8001, 0x8002, 0x8003)):
            struct.pack_into(">H", native, (MODULE.WIDTH + x) * 2, word)
        struct.pack_into(">H", owners, (MODULE.WIDTH + 1) * 2, 42)
        for x, word in enumerate((0x8001, 0x8004, 0, 0x8005)):
            struct.pack_into(">H", capture, MODULE.BANK_BYTES + (MODULE.STRIDE + x) * 2, word)
        counts, rows, by_owner = MODULE.compare(native, capture, 1, owners)
        self.assertEqual(counts["equal_nonzero"], 1)
        self.assertEqual(counts["different_nonzero"], 1)
        self.assertEqual(counts["native_only"], 1)
        self.assertEqual(counts["capture_only"], 1)
        self.assertEqual(rows[1]["different_nonzero"], 1)
        self.assertEqual(by_owner[42], 1)
        runs, values = MODULE.captured_only_regions(native, capture, 1)
        self.assertEqual(runs, [(1, 3, 3)])
        self.assertEqual(values[0x8005], 1)

    def test_runs_end_at_row_boundary(self):
        native = bytes(MODULE.WIDTH * MODULE.HEIGHT * 2)
        capture = bytearray(MODULE.BANK_BYTES * 2)
        for y, x in ((0, 318), (0, 319), (1, 0), (1, 1)):
            struct.pack_into(">H", capture, (y * MODULE.STRIDE + x) * 2, 0x8000)
        runs, values = MODULE.captured_only_regions(native, capture, 0)
        self.assertEqual(runs, [(0, 318, 319), (1, 0, 1)])
        self.assertEqual(values[0x8000], 4)

    def test_rejects_truncated_inputs(self):
        with self.assertRaises(ValueError):
            MODULE.compare(b"", b"", 0)
        with self.assertRaises(ValueError):
            MODULE.captured_only_regions(b"", b"", 0)
        with self.assertRaises(ValueError):
            MODULE.compare(bytes(MODULE.WIDTH * MODULE.HEIGHT * 2),
                           bytes(MODULE.BANK_BYTES * 2), 0, b"")


if __name__ == "__main__":
    unittest.main()
