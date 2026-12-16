#!/usr/bin/env python3
"""Regression checks for strict Nexus checkpoint provenance validators."""

from __future__ import annotations

import hashlib
import importlib.util
import csv
import io
import sys
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[1]


def load_script(name: str):
    spec = importlib.util.spec_from_file_location(name, ROOT / "scripts" / f"{name}.py")
    if spec is None or spec.loader is None:
        raise RuntimeError(f"cannot load {name}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


sh2 = load_script("verify_nexus_sh2_decompilation")
checkpoint = load_script("verify_nexus_ymir_title_state_checkpoint")
vdp2_row_state = load_script("verify_nexus_ymir_vdp2_row_state")


class SH2ExportHeaderTests(unittest.TestCase):
    def write_export(self, path: Path, hashes: list[str], languages: list[str]) -> None:
        path.write_text(
            "".join(f"/* input_sha256={value} */\n" for value in hashes)
            + "".join(f"/* language={value} */\n" for value in languages)
            + "/* requested=06010000 entry=06010000 name=entry bytes=4 complete=true */\n",
            encoding="utf-8",
        )

    def test_consistent_duplicate_headers_are_accepted(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "export.txt"
            sha = "a" * 64
            self.write_export(path, [sha, sha], ["Japan", "Japan"])
            self.assertEqual(sh2.read_export(path)[:2], (sha, "Japan"))

    def test_conflicting_hash_header_inside_one_export_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "export.txt"
            self.write_export(path, ["a" * 64, "b" * 64], ["Japan"])
            with self.assertRaisesRegex(ValueError, "conflicting.*input_sha256"):
                sh2.read_export(path)

    def test_conflicting_language_header_inside_one_export_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "export.txt"
            self.write_export(path, ["a" * 64], ["Japan", "Europe"])
            with self.assertRaisesRegex(ValueError, "conflicting.*language"):
                sh2.read_export(path)


class YmirCheckpointTests(unittest.TestCase):
    def test_every_cue_track_is_hashed(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            track = root / "retail-track.bin"
            track.write_bytes(b"track bytes for verifier test")
            cue = root / "retail.cue"
            cue.write_text('FILE "retail-track.bin" BINARY\n  TRACK 01 MODE1/2352\n', encoding="utf-8")
            original = checkpoint.EXPECTED_TRACKS
            checkpoint.EXPECTED_TRACKS = {
                track.name: hashlib.sha256(track.read_bytes()).hexdigest()
            }
            try:
                self.assertEqual(checkpoint.cue_track_paths(cue), [track.resolve()])
                track.write_bytes(b"changed bytes")
                with self.assertRaisesRegex(ValueError, "SHA-256 mismatch"):
                    checkpoint.cue_track_paths(cue)
            finally:
                checkpoint.EXPECTED_TRACKS = original

    def test_unpinned_or_missing_cue_track_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            cue = Path(directory) / "retail.cue"
            cue.write_text('FILE "unlisted.bin" BINARY\n', encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "unpinned retail track"):
                checkpoint.cue_track_paths(cue)

    def test_authentic_snapshot_schema_is_validated(self) -> None:
        snapshot = ROOT / "parity-evidence/verification/nexus_v1_ymir_title_menu_vdp_bundle_20261025/vdp-register-snapshot.txt"
        fields = checkpoint.validate_register_snapshot(snapshot)
        self.assertEqual(fields["register_byte_order"], "big_endian")

    def test_bad_snapshot_counts_and_frame_fields_are_rejected(self) -> None:
        snapshot = ROOT / "parity-evidence/verification/nexus_v1_ymir_title_menu_vdp_bundle_20261025/vdp-register-snapshot.txt"
        original = snapshot.read_text(encoding="utf-8")
        for old, new, message in (
            ("register_byte_order=big_endian", "register_byte_order=little_endian", "register_byte_order"),
            ("vdp2_register_bytes=512", "vdp2_register_bytes=32", "vdp2_register_bytes"),
            ("vdp1_frame_index=497", "vdp1_frame_index=-1", "vdp1_frame_index"),
            ("vdp1_next_command_index=178", "vdp1_next_command_index=bad", "vdp1_next_command_index"),
        ):
            with self.subTest(field=message), tempfile.TemporaryDirectory() as directory:
                altered = Path(directory) / "snapshot.txt"
                self.assertIn(old, original)
                altered.write_text(original.replace(old, new, 1), encoding="utf-8")
                with self.assertRaisesRegex(ValueError, message):
                    checkpoint.validate_register_snapshot(altered)

    def test_unpinned_vdp1_bytes_are_not_claimed_as_checkpoint_evidence(self) -> None:
        self.assertNotIn("vdp1-registers.bin", checkpoint.EXPECTED_SIZES)


class YmirVdp2RowStateTests(unittest.TestCase):
    def write_bundle(self, dumps: Path, *, frame: str = "0", row: str = "0") -> None:
        dumps.mkdir()
        start_vram = bytearray(vdp2_row_state.VRAM_SIZE)
        start_cram = bytearray(vdp2_row_state.CRAM_SIZE)
        final_vram = bytearray(start_vram)
        final_vram[0] = 1
        (dumps / "vdp2-vram-start.bin").write_bytes(start_vram)
        (dumps / "vdp2-cram-start.bin").write_bytes(start_cram)
        (dumps / "vdp2-vram.bin").write_bytes(final_vram)
        (dumps / "vdp2-cram.bin").write_bytes(start_cram)
        receipt = {
            "format": "ymir-vdp2-memory-write-bundle-v1",
            "bundle_complete": "1",
            "trace_file_complete": "1",
            "render_event_trace_file_complete": "1",
            "initial_vram_file_complete": "1",
            "initial_cram_file_complete": "1",
            "vdp2_vram_file_complete": "1",
            "vdp2_cram_file_complete": "1",
            "row_state_reconstruction_complete": "1",
            "trace_dropped_total": "0",
            "trace_vram": "1",
            "trace_cram": "1",
            "trace_vdp1_frame_range_enabled": "0",
            "address_begin": "00000000",
            "address_end_exclusive": "00080000",
            "render_event_rows": "2",
            "trace_rows": "1",
        }
        (dumps / "vdp2-memory-write-bundle.txt").write_text(
            "".join(f"{key}={value}\n" for key, value in receipt.items()),
            encoding="utf-8",
        )
        with (dumps / "vdp2-render-event-trace.csv").open(
                "w", newline="", encoding="utf-8") as handle:
            writer = csv.DictWriter(handle, fieldnames=vdp2_row_state.EVENT_FIELDS)
            writer.writeheader()
            writer.writerow({
                "sequence": "1", "event": "write", "vdp1_frame": "unknown", "row": "",
                "memory": "VRAM", "address": "00000000", "width": "1", "value": "01",
            })
            writer.writerow({
                "sequence": "2", "event": "scanline", "vdp1_frame": frame, "row": row,
                "memory": "", "address": "", "width": "", "value": "",
            })

    def rewrite_events(self, dumps: Path, update) -> None:
        trace = dumps / "vdp2-render-event-trace.csv"
        with trace.open(newline="", encoding="utf-8") as handle:
            rows = list(csv.DictReader(handle))
        update(rows)
        with trace.open("w", newline="", encoding="utf-8") as handle:
            writer = csv.DictWriter(handle, fieldnames=vdp2_row_state.EVENT_FIELDS)
            writer.writeheader()
            writer.writerows(rows)

    def test_rejects_non_ascii_frame_row_sequence_and_write_numbers(self) -> None:
        cases = (
            ("frame", "²", "invalid VDP1 frame"),
            ("row", "²", "scanline event has no row"),
            ("sequence", "١", "invalid event sequence"),
            ("width", "１", "invalid write width"),
            ("address", "０００00000", "invalid write address"),
            ("value", "０１", "invalid write value"),
        )
        for field, value, message in cases:
            with self.subTest(field=field), tempfile.TemporaryDirectory() as directory:
                dumps = Path(directory) / "dumps"
                self.write_bundle(dumps)
                def update(rows):
                    rows[1 if field in ("frame", "row") else 0][
                        {"frame": "vdp1_frame", "row": "row"}.get(field, field)
                    ] = value
                self.rewrite_events(dumps, update)
                with self.assertRaisesRegex(ValueError, message):
                    vdp2_row_state.validate_bundle(dumps)

    def test_rejects_missing_and_extra_event_columns(self) -> None:
        for malformed in ("missing", "extra"):
            with self.subTest(malformed=malformed), tempfile.TemporaryDirectory() as directory:
                dumps = Path(directory) / "dumps"
                self.write_bundle(dumps)
                trace = dumps / "vdp2-render-event-trace.csv"
                rows = trace.read_text(encoding="utf-8").splitlines()
                if malformed == "missing":
                    rows[1] = rows[1].rsplit(",", 1)[0]
                else:
                    rows[1] += ",extra"
                trace.write_text("\n".join(rows) + "\n", encoding="utf-8")
                with self.assertRaisesRegex(ValueError, "missing or extra fields"):
                    vdp2_row_state.validate_bundle(dumps)

    def test_requires_contiguous_sequences_but_allows_late_capture_start(self) -> None:
        for sequences, valid in ((("1", "3"), False), (("1", "1"), False),
                                 (("0", "1"), False), (("45", "46"), True)):
            with self.subTest(sequences=sequences), tempfile.TemporaryDirectory() as directory:
                dumps = Path(directory) / "dumps"
                self.write_bundle(dumps)
                def update(rows):
                    for row, sequence in zip(rows, sequences):
                        row["sequence"] = sequence
                self.rewrite_events(dumps, update)
                if valid:
                    _, events, *_ = vdp2_row_state.validate_bundle(dumps)
                    events.close()
                else:
                    with self.assertRaisesRegex(ValueError, "not consecutive"):
                        vdp2_row_state.validate_bundle(dumps)

    def test_accepts_prefixed_ascii_hex_write_fields(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            dumps = Path(directory) / "dumps"
            self.write_bundle(dumps)
            self.rewrite_events(
                dumps,
                lambda rows: rows[0].update(address="0x00000000", value="0x01"),
            )
            output = io.StringIO()
            with patch.object(sys, "argv", ["verify", str(dumps)]), \
                    redirect_stdout(output):
                self.assertEqual(vdp2_row_state.main(), 0)
            self.assertIn("replay_vram_matches_final=1", output.getvalue())

    def test_malformed_watch_range_is_rejected_by_argparse(self) -> None:
        error_output = io.StringIO()
        with patch.object(sys, "argv", ["verify", "missing-capture", "--watch-vram", "0x10"]):
            with redirect_stderr(error_output), self.assertRaises(SystemExit) as exit_info:
                vdp2_row_state.main()
        self.assertEqual(exit_info.exception.code, 2)
        self.assertIn("usage:", error_output.getvalue())
        self.assertNotIn("Traceback", error_output.getvalue())

    def test_watch_ranges_require_row_details(self) -> None:
        for option in ("--watch-vram", "--watch-cram"):
            with self.subTest(option=option):
                error_output = io.StringIO()
                with patch.object(sys, "argv", ["verify", "missing-capture", option, "0:1"]), \
                        redirect_stderr(error_output), self.assertRaises(SystemExit) as exit_info:
                    vdp2_row_state.main()
                self.assertEqual(exit_info.exception.code, 2)
                self.assertIn("require --row-details", error_output.getvalue())

    def test_validates_and_replays_the_validated_disk_stream_once(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            dumps = Path(directory) / "dumps"
            self.write_bundle(dumps)
            trace = dumps / "vdp2-render-event-trace.csv"
            original_load_events = vdp2_row_state.load_events
            source_reads = 0

            def counted_load_events(handle):
                nonlocal source_reads
                if isinstance(handle.name, (str, bytes, Path)) and Path(handle.name) == trace:
                    source_reads += 1
                yield from original_load_events(handle)

            output = io.StringIO()
            with patch.object(vdp2_row_state, "load_events", counted_load_events), \
                    patch.object(sys, "argv", ["verify", str(dumps), "--row-details", "--watch-vram", "0:1"]), \
                    redirect_stdout(output):
                self.assertEqual(vdp2_row_state.main(), 0)
            self.assertEqual(source_reads, 1)
            self.assertIn("row_state sequence=2 vdp1_frame=0 row=0", output.getvalue())
            self.assertIn("watch_vram index=0 range=0x0:0x1 bytes=01", output.getvalue())
            self.assertIn("replay_vram_matches_final=1", output.getvalue())


if __name__ == "__main__":
    unittest.main()
