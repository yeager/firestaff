"""Synthetic bounds and control-flow tests for the PC-9801 entry audit."""
import importlib.util
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import audit_csb_pc9801_entry as audit


def mz(code, *, cs=0, ip=0, relocations=()):
    header = bytearray(64)
    size = len(header) + len(code)
    struct.pack_into("<2s4H", header, 0, b"MZ", size % 512,
                     (size + 511) // 512, len(relocations), len(header) // 16)
    struct.pack_into("<3H", header, 20, ip, cs, 28)
    for i, (offset, segment) in enumerate(relocations):
        struct.pack_into("<HH", header, 28 + i * 4, offset, segment)
    return bytes(header) + code


class MzTests(unittest.TestCase):
    def test_bounds_and_relocations(self):
        image = audit.parse_mz(mz(b"\x90" * 20, cs=1, ip=2, relocations=((1, 0),)))
        self.assertEqual((image.entry_cs, image.entry_ip), (1, 2))
        self.assertEqual(image.relocations, frozenset((1, 2)))
        for data in (b"MZ", mz(b"\x90")[:-1], mz(b"\x90", ip=1),
                     mz(b"\x90", relocations=((0, 0),))):
            with self.subTest(data=data), self.assertRaises(ValueError):
                audit.parse_mz(data)

    def test_overlay_is_not_part_of_load(self):
        self.assertEqual(audit.parse_mz(mz(b"\xf4") + b"overlay").load, b"\xf4")


@unittest.skipUnless(importlib.util.find_spec("capstone"), "Capstone is optional")
class FlowTests(unittest.TestCase):
    def walk(self, code, **kwargs):
        return audit.audit_entry(audit.parse_mz(mz(code, **kwargs)))

    def test_direct_call_and_conditional_branch(self):
        # call 6, jnz 7, hlt, ret, nop, hlt
        result = self.walk(bytes.fromhex("e803007502f4c390f4"))
        self.assertEqual(set(result["instruction_sizes"]), {0, 3, 5, 6, 7, 8})
        self.assertFalse(result["limit_reached"])

    def test_indirect_jump_and_relocated_operand(self):
        result = self.walk(bytes.fromhex("ba0000ffe0f4"), relocations=((1, 0),))
        self.assertEqual(set(result["instruction_sizes"]), {0, 3})
        self.assertIn((3, "indirect-transfer", None), result["exits"])
        result = self.walk(bytes.fromhex("e90000f4"), relocations=((1, 0),))
        self.assertIn((0, "relocated-instruction", None), result["exits"])
        self.assertFalse(result["instruction_sizes"])

    def test_segment_base_limit_and_overlap(self):
        result = self.walk(b"\x90" * 16 + b"\xf4", cs=1)
        self.assertEqual(set(result["instruction_sizes"]), {0})
        image = audit.parse_mz(mz(bytes.fromhex("7501b89090f4")))
        self.assertTrue(any("overlapping" in e[1] for e in audit.audit_entry(image)["exits"]))
        self.assertTrue(audit.audit_entry(image, 1)["limit_reached"])
        with self.assertRaises(ValueError):
            audit.audit_entry(image, 0)


if __name__ == "__main__":
    unittest.main()
