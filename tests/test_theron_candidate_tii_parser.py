#!/usr/bin/env python3
"""Synthetic parser unit tests only. These rows are not game evidence."""
import tempfile
import unittest
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import compare_theron_candidate_tii as compare

class ParserTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)

    def write(self, name, content):
        p = self.root / name
        p.write_text(content)
        return p

    @staticmethod
    def row(dst, value, frame=10):
        src = dst+0x74
        return (f"opcode_pc=c1fc opcode_mpr=6e opcode_physical_pc=0dc1fc "
                f"source_logical_address={src:04x} source_physical_address={0x1f0000+(src&8191):06x} "
                f"source_value={value:02x} logical_address={dst:04x} "
                f"physical_address={0x1f0000+(dst&8191):06x} value={value:02x} "
                f"mpr1=f8 native_frame={frame}")

    def test_native_pair_and_lag(self):
        p=self.write("native", "WORLD pad-sample native_frame=8 held=12\n"
            + "THERON_NATIVE_TII "+self.row(0x2040,3)+"\n"
            + "THERON_NATIVE_TII "+self.row(0x2041,4)+"\n")
        self.assertEqual(list(compare.native(p,0x12,2)),[(10,8,3,4)])
        self.assertEqual(list(compare.native(p,0x12,1)),[])
        self.assertEqual(list(compare.native(p,0x10,2)),[])

    def test_bad_mapping_and_incomplete_pair(self):
        r=self.row(0x2040,3).replace("mpr1=f8","mpr1=80")
        self.assertIsNone(compare.transfer(compare.fields(r)))
        p=self.write("native","WORLD pad-sample native_frame=10 held=12\n"
            + "THERON_NATIVE_TII "+self.row(0x2041,4)+"\n")
        self.assertEqual(list(compare.native(p,0x12,2)),[])

    def test_reference_requires_latest_matching_poll(self):
        header="source=mednafen-pce-fast-instrumented-input event_sequence_source=TheronTraceCDSharedEventSequence\n"
        trace_header="source=mednafen-pce-fast-theron-movement-context-v5 event_sequence_source=TheronTraceCDSharedEventSequence\n"
        polls=(header+"pce_input_read module=pce_fast cpu_pc=44c1 raw=0012 scripted_mask=0012 "
               "event_sequence=1 frame=8\n"
               "pce_input_read module=pce_fast cpu_pc=44d2 raw=0000 scripted_mask=0000 "
               "event_sequence=2 frame=9\n")
        inp=self.write("input",polls)
        tr=self.write("trace",
            trace_header+"tii_candidate_state_transfer event_sequence=3 frame=10 "+self.row(0x2040,3)+"\n"
            "tii_candidate_state_transfer event_sequence=4 frame=10 "+self.row(0x2041,4)+"\n")
        self.assertEqual(list(compare.reference(inp,tr,0x12,16)),[])
        inp.write_text("".join(polls.splitlines(keepends=True)[:2]))
        self.assertEqual(list(compare.reference(inp,tr,0x12,16)),[(10,8,3,4)])

if __name__=="__main__":
    unittest.main()
