#!/usr/bin/env python3
"""Check native builder switch entries against the guarded HuC6280 bytes.

The original-media bridge tests authenticate these bytes. This test checks
instruction boundaries independently of the native step implementation.
"""
import re
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / "tools/theron"))
from verify_huc6280_list import decode


def function_source(source, name):
    match = re.search(r"static inline bool\s+" + re.escape(name) +
                      r"\s*\(", source)
    if not match:
        raise AssertionError(f"missing function {name}")
    end = source.find("static inline ", match.end())
    return source[match.start():end if end >= 0 else len(source)]


class BuilderBoundaries(unittest.TestCase):
    def test_wait_builder_switches_cover_only_instruction_starts(self):
        source = (ROOT / "include/theron_v1_startup_low_jp_post.h").read_text(
            encoding="utf-8")
        mapper = function_source(source, "gr_low_jp_wait_mapper_step")
        builder = function_source(source, "gr_low_jp_wait_builder_step")
        # The builder may delegate product instructions to another step.
        builder_and_following = source[source.index(builder):]
        match = re.search(r"\bbuilder\s*\[\s*\]\s*=\s*\{([^}]+)\}", mapper)
        self.assertIsNotNone(match, "missing guarded builder bytes")
        code = bytes(int(value, 16) for value in re.findall(
            r"0x([0-9a-fA-F]{2})\b", match[1]))
        memory = bytearray(65536)
        start = 0x5142
        end = start + len(code)
        memory[start:end] = code
        starts = set()
        pc = start
        while pc < end:
            starts.add(pc)
            _, _, size, _, _, _ = decode(memory, pc)
            pc += size
        self.assertEqual(pc, end, "guard ends inside an instruction")
        cases = {int(value, 16) for value in re.findall(
            r"\bcase\s+0x([0-9a-fA-F]+)u?\s*:", builder_and_following)}
        cases = {address for address in cases if start <= address < end}
        missing = ", ".join(f"${pc:04X}" for pc in sorted(starts - cases))
        invalid = ", ".join(f"${pc:04X}" for pc in sorted(cases - starts))
        self.assertFalse(starts - cases or cases - starts,
                         f"missing instruction starts [{missing}], invalid cases [{invalid}]")


if __name__ == "__main__":
    unittest.main()
