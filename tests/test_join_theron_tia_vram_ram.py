#!/usr/bin/env python3
"""Format-only tests for the shared-event join. No rows represent game data."""
import io
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from join_theron_tia_vram_ram import join


class MemoryTrace:
    def __init__(self, text):
        self.text = text

    def open(self, mode="r", encoding=None):
        return io.StringIO(self.text)


def traces():
    mpr = " ".join(f"mpr{i}={b:02x}" for i, b in
                   enumerate((255, 248, 104, 0, 0, 0, 0, 0)))
    ram = ("source=mednafen-pce-fast-main-ram-target-write "
           "event_sequence_source=TheronTraceCDSharedEventSequence\n")
    tia = ("source=mednafen-pce-fast-theron-tia-byte-trace-v2 "
           "event_sequence_source=TheronTraceCDSharedEventSequence "
           "target_pc_range=4600-46ff\n")
    for i in range(2):
        ram += (f"main_ram_target_write sequence={i} event_sequence={i + 1} "
                f"logical_address={0x2000 + i:04x} "
                f"physical_address={0x1f0000 + i:06x} value={0x12 + i:02x} "
                "writer_pc=1234 writer_physical_pc=001234 "
                f"writer_code_bytes=0000000000000000 {mpr}\n")
        tia += (f"tia_byte event_sequence={3 + i * 2} move=1 row={i} "
                f"instruction_pc=468c source={0x2000 + i:04x} "
                f"source_mpr_slot=1 source_mpr=f8 source_physical={0x1f0000 + i:06x} "
                f"destination={2 + i:04x} destination_mpr_slot=0 destination_mpr=ff "
                f"destination_physical={0x1fe002 + i:06x} value={0x12 + i:02x} "
                f"remaining_length=0002 alternate={i}\n")
    vwr = ("FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_TRACE_V3\n"
           "source=mednafen-1.32.1-pce-fast-vdc-vwr-commit-mpr-code-window\n"
           "scope=cpu-port-vwr-commits-only;dma-writes-excluded\n"
           "vram_commit sequence=0 chip=0 display_counter=0 logical_pc=468c "
           "physical_pc=0d068c mpr_slot=2 mpr_bank=68 "
           "code_mpr_banks=fff8680000000000 code_bytes=0000000000000000 "
           "address=0000 value=1312 low=12 high=13 event_sequence=4\n")
    return tia, ram, vwr


def run_join(tia, ram, vwr):
    return join(*(MemoryTrace(text) for text in (tia, ram, vwr)))


class JoinTests(unittest.TestCase):
    def test_valid_join(self):
        counts = run_join(*traces())
        self.assertEqual(counts["tia_vwr_words"], 1)
        self.assertEqual(counts["matched_ram_bytes"], 2)
        self.assertEqual(counts["missing_ram_writer"], 0)
        self.assertEqual(counts["ram_writer_mismatch"], 0)

    def test_missing_writer(self):
        tia, ram, vwr = traces()
        ram = "\n".join(ram.splitlines()[:-1]) + "\n"
        counts = run_join(tia, ram, vwr)
        self.assertEqual(counts["missing_ram_writer"], 1)

    def test_mismatched_writer(self):
        tia, ram, vwr = traces()
        ram = ram.replace("value=13 ", "value=14 ")
        counts = run_join(tia, ram, vwr)
        self.assertEqual(counts["ram_writer_mismatch"], 1)

    def test_duplicate_shared_event(self):
        tia, ram, vwr = traces()
        vwr = vwr.replace("event_sequence=4", "event_sequence=3")
        with self.assertRaisesRegex(ValueError, "duplicate"):
            run_join(tia, ram, vwr)

    def test_truncated_streams_are_rejected_after_a_valid_join(self):
        tia, ram, vwr = traces()
        for marker in ("tia_truncated after_rows=2 limit=2\n",
                       "tia_zero_page_truncated after_rows=2 limit=2\n"):
            with self.subTest(marker=marker):
                with self.assertRaisesRegex(ValueError, "TIA trace is truncated"):
                    run_join(tia + marker, ram, vwr)
        with self.assertRaisesRegex(ValueError, "RAM writer trace is truncated"):
            run_join(tia, ram + "main_ram_target_write_truncated=sample_limit limit=2\n", vwr)

    def test_wrong_vwr_value_or_pc_does_not_join(self):
        tia, ram, vwr = traces()
        for bad in (vwr.replace("value=1312 low=12 high=13", "value=1412 low=12 high=14"),
                    vwr.replace("logical_pc=468c physical_pc=0d068c",
                                "logical_pc=468d physical_pc=0d068d")):
            with self.subTest(vwr=bad):
                self.assertEqual(run_join(tia, ram, bad)["tia_vwr_words"], 0)


if __name__ == "__main__":
    unittest.main()
