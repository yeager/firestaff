#!/usr/bin/env python3
"""Validate the locator-read analyzer with byte-derived trace fixtures.

The small sector fixture exercises the tool's schema and mapping only; it is
not game data or runtime evidence. Set THERON_TRACK02_BIN to additionally
exercise the source projection against authentic JP Rev. 1 media.
"""

from __future__ import annotations

import hashlib
import importlib.util
import os
import sys
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest import TestCase, main
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[1]
ANALYZER_PATH = ROOT / "scripts/analyze_theron_jp_map_locator_context.py"
HEADER_V4 = (
    "source=mednafen-pce-fast-theron-movement-context-v4 "
    "event_sequence_source=TheronTraceCDSharedEventSequence"
)
SPEC = importlib.util.spec_from_file_location("theron_locator_analyzer", ANALYZER_PATH)
assert SPEC and SPEC.loader
analyzer = importlib.util.module_from_spec(SPEC)
sys.modules[SPEC.name] = analyzer
SPEC.loader.exec_module(analyzer)


def trace_rows(table: bytes, windows: dict[int, bytes] | None = None) -> list[str]:
    mprs = [0] * 8
    mprs[1] = 0xF8
    mprs[2] = 0x68
    mprs[3] = 0x74
    window = bytes((0xB1,)) + bytes((index * 7) & 0xFF for index in range(63))
    default_window = bytes((0xB1,)) + bytes((index * 7) & 0xFF for index in range(63))
    code_windows = windows or {pc: default_window for pc in analyzer.SOURCE_CONTEXT_PCS}
    if windows is None:
        code_windows[analyzer.CALLER_PC] = bytes((0x20, 0xA7, 0x4F)) + default_window[3:]
    rows: list[str] = []
    context_specs = (
        (0x50D2, 4, 10), (0x50E4, 5, 12),
        (0x4FA7, 6, 13), (0x50D6, 5, 16),
    )
    for context_sequence, (pc, y, event_sequence) in enumerate(context_specs):
        pointer = 0x6A99
        pc_mpr = mprs[pc >> 13]
        physical_pc = (pc_mpr << 13) | (pc & 0x1FFF)
        window = code_windows[pc]
        fields = [
            f"sequence={context_sequence}", f"event_sequence={event_sequence}",
            "frame=123", f"pc={pc:04x}", f"pc_mpr={pc_mpr:02x}",
            f"physical_pc={physical_pc:06x}", f"opcode={window[0]:02x}",
            f"code_window={window.hex()}", "a=00 x=00", f"y={y:02x}",
            "p_raw=00 znflags=00000000 s=00", f"page1_2a={pointer & 0xff:02x}",
            f"page1_2b={pointer >> 8:02x}",
        ]
        fields.extend(f"mpr{index}={value:02x}" for index, value in enumerate(mprs))
        if pc == analyzer.CALLEE_PC:
            fields.extend((
                "stack_mpr=f8", "stack_sp=f2", "stack_low_logical=21f3",
                "stack_low_physical=1f01f3", "stack_low=e6",
                "stack_high_logical=21f4", "stack_high_physical=1f01f4",
                "stack_high=50",
            ))
        rows.append("map_index_reader_instruction_context " + " ".join(fields))
        if pc in analyzer.READER_PCS:
            logical = pointer + y
            physical = (0x74 << 13) | (logical & 0x1FFF)
            table_value = table[logical - analyzer.TABLE_START]
            read_fields = [
                f"sequence={analyzer.READER_PCS.index(pc)}",
                f"event_sequence={event_sequence + 1}",
                "frame=123", f"logical_address={logical:04x}",
                f"physical_address={physical:06x}", f"value={table_value:02x}",
                f"pc={pc:04x}", f"pc_mpr={pc_mpr:02x}",
                f"physical_pc={physical_pc:06x}",
            ]
            read_fields.extend(f"mpr{index}={value:02x}" for index, value in enumerate(mprs))
            rows.append("map_locator_list_read " + " ".join(read_fields))
    return rows


class LocatorAnalyzerTests(TestCase):
    def setUp(self) -> None:
        self.raw = bytearray(2352)
        self.table = bytearray((index * 3 + 1) & 0xFF for index in range(114))
        self.table[12] = 0x11
        self.table[13] = 0x6B
        self.raw[16 : 16 + len(self.table)] = self.table
        self.window = bytes((0xB1,)) + bytes((index * 7) & 0xFF for index in range(63))
        self.raw[200:264] = self.window
        self.raw[300:364] = bytes((0x20, 0xA7, 0x4F)) + self.window[3:]
        self.temp = TemporaryDirectory(prefix="theron-locator-analyzer-")
        self.root = Path(self.temp.name)
        self.raw_path = self.root / "track02.bin"
        self.raw_path.write_bytes(self.raw)
        self.trace_path = self.root / "trace.log"
        self.write_trace(trace_rows(bytes(self.table)))
        self.patches = patch.multiple(
            analyzer,
            TRACK02_SIZE=len(self.raw),
            TRACK02_MD5=hashlib.md5(self.raw).hexdigest(),
            TRACK02_SHA256=hashlib.sha256(self.raw).hexdigest(),
            TABLE_RAW_OFFSET=16,
            TABLE_SIZE=len(self.table),
            TABLE_SHA256=hashlib.sha256(self.table).hexdigest(),
        )
        self.patches.start()
        self.addCleanup(self.patches.stop)
        self.addCleanup(self.temp.cleanup)

    def write_trace(self, rows: list[str], header: str | None = None) -> None:
        self.trace_path.write_text(
            "\n".join((header or HEADER_V4, *rows, "")),
            encoding="ascii",
        )

    def test_authenticates_and_joins_table_reads_to_reader_contexts(self) -> None:
        report = analyzer.analyze(self.trace_path, self.raw_path)
        self.assertIn("joined_locator_reads=2 reader_contexts=4", report[1])
        self.assertIn("caller_callee_pairs=1", report[1])
        self.assertIn("pc_50d2_reads=1 pc_50d6_reads=1", report[1])
        self.assertIn("$6A9D,$6A9E", report[2])
        self.assertIn("$4FA7=0xb8/LBA0", report[3])

    def test_accepts_v5_trace_header(self) -> None:
        v5 = next(header for header in analyzer.TRACE_HEADERS if "-v5 " in header)
        self.write_trace(trace_rows(bytes(self.table)), header=v5)
        report = analyzer.analyze(self.trace_path, self.raw_path)
        self.assertIn("joined_locator_reads=2 reader_contexts=4", report[1])

    def test_rejects_callee_with_wrong_return_candidate(self) -> None:
        rows = trace_rows(bytes(self.table))
        rows[3] = rows[3].replace("stack_high=50", "stack_high=51")
        self.write_trace(rows)
        with self.assertRaisesRegex(ValueError, "return candidate"):
            analyzer.analyze(self.trace_path, self.raw_path)

    def test_rejects_out_of_range_callee_stack_byte(self) -> None:
        rows = trace_rows(bytes(self.table))
        rows[3] = rows[3].replace("stack_high=50", "stack_high=100")
        self.write_trace(rows)
        with self.assertRaisesRegex(ValueError, "stack byte is out of range"):
            analyzer.analyze(self.trace_path, self.raw_path)

    def test_rejects_caller_and_callee_on_different_mpr_pages(self) -> None:
        rows = trace_rows(bytes(self.table))
        rows[3] = rows[3].replace("pc_mpr=68", "pc_mpr=69")
        rows[3] = rows[3].replace("physical_pc=0d0fa7", "physical_pc=0d2fa7")
        rows[3] = rows[3].replace("mpr2=68", "mpr2=69")
        self.write_trace(rows)
        with self.assertRaisesRegex(ValueError, "different MPR pages"):
            analyzer.analyze(self.trace_path, self.raw_path)

    def test_rejects_missing_caller_context(self) -> None:
        rows = trace_rows(bytes(self.table))
        rows = [row for row in rows if not (row.startswith("map_index_reader_instruction_context ") and " pc=50e4 " in row)]
        self.write_trace(rows)
        with self.assertRaisesRegex(ValueError, "missing required reader contexts.*50E4"):
            analyzer.analyze(self.trace_path, self.raw_path)

    def test_callee_context_cannot_satisfy_two_callers(self) -> None:
        rows = trace_rows(bytes(self.table))
        duplicate_caller = rows[2].replace("sequence=1", "sequence=2", 1)
        duplicate_caller = duplicate_caller.replace("event_sequence=12", "event_sequence=13", 1)
        rows.insert(3, duplicate_caller)
        rows[4] = rows[4].replace("sequence=2", "sequence=3", 1)
        rows[4] = rows[4].replace("event_sequence=13", "event_sequence=14", 1)
        rows[5] = rows[5].replace("sequence=3", "sequence=4", 1)
        rows[5] = rows[5].replace("event_sequence=16", "event_sequence=17", 1)
        rows[6] = rows[6].replace("event_sequence=17", "event_sequence=18", 1)
        self.write_trace(rows)
        with self.assertRaisesRegex(ValueError, "no unpaired later.*4FA7"):
            analyzer.analyze(self.trace_path, self.raw_path)

    def test_ignores_other_reader_context_pcs_in_v5_trace(self) -> None:
        v5 = next(header for header in analyzer.TRACE_HEADERS if "-v5 " in header)
        rows = trace_rows(bytes(self.table))
        rows.insert(
            0,
            "map_index_reader_instruction_context sequence=0 event_sequence=9 "
            "frame=123 pc=50e9",
        )
        self.write_trace(rows, header=v5)
        report = analyzer.analyze(self.trace_path, self.raw_path)
        self.assertIn("joined_locator_reads=2 reader_contexts=4", report[1])

    def test_rejects_wrong_authentic_source_byte(self) -> None:
        rows = trace_rows(bytes(self.table))
        rows[1] = rows[1].replace("value=11", "value=10")
        self.write_trace(rows)
        with self.assertRaisesRegex(ValueError, "disagrees with authentic JP byte"):
            analyzer.analyze(self.trace_path, self.raw_path)

    def test_rejects_wrong_effective_address(self) -> None:
        rows = trace_rows(bytes(self.table))
        rows[1] = rows[1].replace("logical_address=6a9d", "logical_address=6a9c")
        rows[1] = rows[1].replace("physical_address=0e8a9d", "physical_address=0e8a9c")
        rows[1] = rows[1].replace("value=11", f"value={self.table[11]:02x}")
        self.write_trace(rows)
        with self.assertRaisesRegex(ValueError, "pointer\+Y"):
            analyzer.analyze(self.trace_path, self.raw_path)

    def test_rejects_wrong_mpr3_mapping(self) -> None:
        rows = trace_rows(bytes(self.table))
        rows[1] = rows[1].replace("mpr3=74", "mpr3=75")
        self.write_trace(rows)
        with self.assertRaisesRegex(ValueError, "MPR3"):
            analyzer.analyze(self.trace_path, self.raw_path)

    def test_rejects_read_without_preceding_same_frame_context(self) -> None:
        rows = trace_rows(bytes(self.table))
        rows[0], rows[1] = rows[1], rows[0]
        self.write_trace(rows)
        with self.assertRaisesRegex(ValueError, "event order"):
            analyzer.analyze(self.trace_path, self.raw_path)

    def test_rejects_truncated_locator_quota(self) -> None:
        rows = trace_rows(bytes(self.table))
        rows.append("map_locator_list_read_truncated=sample_limit count=4096 limit=4096")
        self.write_trace(rows)
        with self.assertRaisesRegex(ValueError, "truncated"):
            analyzer.analyze(self.trace_path, self.raw_path)

    def test_authentic_jp_source_table_projection_when_media_is_available(self) -> None:
        source = os.environ.get("THERON_TRACK02_BIN")
        if not source:
            self.skipTest("set THERON_TRACK02_BIN to validate against authentic JP Rev. 1 media")
        path = Path(source)
        raw = path.read_bytes()
        table = raw[0xB1061 : 0xB1061 + 114]
        windows = {
            0x50D2: raw[0x95ED2 : 0x95ED2 + 64],
            0x50D6: raw[0x95ED6 : 0x95ED6 + 64],
            0x50E4: raw[0x95EE4 : 0x95EE4 + 64],
            0x4FA7: raw[0x95C77 : 0x95C77 + 64],
        }
        self.write_trace(trace_rows(table, windows))
        with patch.multiple(
            analyzer,
            TRACK02_SIZE=len(raw),
            TRACK02_MD5=hashlib.md5(raw).hexdigest(),
            TRACK02_SHA256=hashlib.sha256(raw).hexdigest(),
            TABLE_RAW_OFFSET=0xB1061,
            TABLE_SHA256="30fd48219520053e4588aecc357bd211a6c3a3f3cb217dfb40c41544426431db",
        ):
            report = analyzer.analyze(self.trace_path, path)
        self.assertIn("joined_locator_reads=2 reader_contexts=4", report[1])
        self.assertIn("caller_callee_pairs=1", report[1])
        self.assertIn("$4FA7=", report[3])
        self.assertIn("$50E4=", report[3])


if __name__ == "__main__":
    main()
