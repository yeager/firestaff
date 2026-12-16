#!/usr/bin/env python3
"""Exercise the scene trace parser with small synthetic parser inputs."""
import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from analyze_nexus_ymir_scene_projection import (
    MATRIX_SLOTS, STORE_OFFSETS, STORE_PCS, TABLE_HIGH_PC, TABLE_LOW_PC,
    WRAM_BASE, matrix_writes, signature, source_streams, table_writes,
)


def store(pc, address, value, width="4"):
    return {"vdp1_frame": "7", "origin": "cpu", "sh2": "master",
            "instruction_pc": hex(pc), "caller_target": "0x6088c72",
            "address": hex(address), "value": hex(value), "width": width}


class SceneProjectionParserTests(unittest.TestCase):
    def test_matrix_order_and_signed_words(self):
        base = MATRIX_SLOTS[0]
        rows = [store(pc, base + offset, 0xffffffff if offset == 0 else offset)
                for pc, offset in zip(STORE_PCS, STORE_OFFSETS)]
        matrices = matrix_writes(rows, 7)
        self.assertEqual(len(matrices[base]), 1)
        self.assertEqual(matrices[base][0][0], -1)
        self.assertEqual(matrices[base][0][1:], list(range(4, 48, 4)))
        with self.assertRaises(ValueError):
            matrix_writes(rows[:-1], 7)
        with self.assertRaises(ValueError):
            matrix_writes([rows[1], rows[0], *rows[2:]], 7)

    def test_table_halves_and_frame(self):
        rows = [store(TABLE_HIGH_PC, 0x6061000, 0x1234, "2"),
                store(TABLE_LOW_PC, 0x6061002, 0xabcd, "2")]
        self.assertEqual(table_writes(rows, 7)[("master", 0x6061000)], {0x1234abcd})
        self.assertFalse(table_writes(rows, 8))
        with self.assertRaises(ValueError):
            table_writes(rows[:1], 7)
        with self.assertRaises(ValueError):
            table_writes([rows[0], store(TABLE_LOW_PC, 0x6061004, 1, "2")], 7)

    def test_source_requires_both_vertex_and_face_signature(self):
        ram = bytearray(256)
        struct.pack_into(">HHI", ram, 4, 2, 1, WRAM_BASE + 64)
        struct.pack_into(">I", ram, 16, WRAM_BASE + 128)
        ram[64:88] = bytes(range(24))
        ram[128:140] = bytes(range(12))
        key = signature(ram[64:88], ram[128:140])
        matches = {key: [("LEV01.DGN", 9)]}
        self.assertEqual(source_streams(ram, matches, [WRAM_BASE + 64]),
                         {WRAM_BASE + 64: [(2, "LEV01.DGN", 9)]})
        ram[128] ^= 1
        self.assertFalse(source_streams(ram, matches, [WRAM_BASE + 64]))


if __name__ == "__main__":
    unittest.main()
