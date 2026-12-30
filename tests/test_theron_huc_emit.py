"""Tests for static HuC6280 stack instruction emission."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from theron_huc_emit import emit_stack


class StackEmissionTests(unittest.TestCase):
    def test_pushes(self):
        for opcode, register in ((0x48, "a"), (0xda, "x")):
            statements, cycles = emit_stack(opcode, 0x1234, 0, 0)
            self.assertEqual(cycles, 3)
            self.assertIn("c." + register, statements[0])
            self.assertEqual(statements[1], "--c.sp;")

    def test_call_requires_owned_target(self):
        statements, cycles = emit_stack(0x20, 0x12fe, 0x44e7, 0x44e7)
        self.assertEqual(cycles, 7)
        self.assertIn("0x13u", statements[0])
        self.assertIn("0x00u", statements[2])
        self.assertEqual(statements[-1], "c.pc=0x44e7u;")
        with self.assertRaises(ValueError):
            emit_stack(0x20, 0x12fe, 0x44e8, 0x44e7)

    def test_return_and_unknown(self):
        statements, cycles = emit_stack(0x60, 0, 0, 0, "l", "h")
        self.assertEqual(cycles, 7)
        self.assertIn("&l", statements[1])
        self.assertIn("&h", statements[3])
        self.assertEqual(statements[-1], "c.pc=(uint16_t)((l|((unsigned)h<<8))+1u);")
        self.assertIsNone(emit_stack(0xea, 0, 0, 0))


if __name__ == "__main__":
    unittest.main()
