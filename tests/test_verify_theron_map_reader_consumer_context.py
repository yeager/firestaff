#!/usr/bin/env python3
"""Exercise authentic payload projection and consumer-context verification.

Synthetic raw-sector fixtures cover boundaries only. Set THERON_TRACK02_BIN to
run the optional static source-candidate check against authentic JP or US
Track 02; its generated trace rows are not runtime evidence.
"""

from __future__ import annotations

import contextlib
import hashlib
import importlib.util
import io
import os
import sys
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest import mock


ROOT = Path(__file__).resolve().parents[1]
VERIFIER = ROOT / "scripts/verify_theron_map_reader_consumer_context.py"
HEADER = (
    "source=mednafen-pce-fast-theron-movement-context-v4 "
    "event_sequence_source=TheronTraceCDSharedEventSequence"
)
HEADER_V5 = (
    "source=mednafen-pce-fast-theron-movement-context-v5 "
    "event_sequence_source=TheronTraceCDSharedEventSequence"
)
PCS = ((0x5999, 0x68), (0x599D, 0x68), (0xC208, 0x69))

spec = importlib.util.spec_from_file_location("map_context_verifier", VERIFIER)
assert spec and spec.loader
verifier = importlib.util.module_from_spec(spec)
spec.loader.exec_module(verifier)


def code_window(seed: int) -> bytes:
    return bytes((seed + index * 29) & 0xFF for index in range(64))


def row(pc: int, mpr: int, sequence: int, event_sequence: int, window: bytes) -> str:
    mprs = [0] * 8
    mprs[pc >> 13] = mpr
    physical_pc = (mpr << 13) | (pc & 0x1FFF)
    fields = [
        f"sequence={sequence}",
        f"event_sequence={event_sequence}",
        "frame=123",
        f"pc={pc:04x}",
        f"pc_mpr={mpr:02x}",
        f"physical_pc={physical_pc:06x}",
        "caller_return_pc=ffff",
        "stack_return_candidate_pc=ffff",
        f"opcode={window[0]:02x}",
        f"code_window={window.hex()}",
        "a=00 x=00 y=00 p_raw=00 znflags=00000000 s=00",
    ]
    fields.extend(f"mpr{index}={value:02x}" for index, value in enumerate(mprs))
    return "map_reader_scratch_consumer_instruction_context " + " ".join(fields)


def run(trace_lines: list[str], source: bytes, header: str = HEADER) -> tuple[int, str]:
    source_md5 = hashlib.md5(source).hexdigest()
    source_sha256 = hashlib.sha256(source).hexdigest()
    identities = {
        len(source): (source_md5, source_sha256, "test-fixture", 80, 8, 64)
    }
    temp_parent = ROOT / "build" / "theron-map-context-verifier"
    temp_parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(
        prefix="run-", dir=temp_parent
    ) as name:
        root = Path(name)
        trace_path = root / "context.trace"
        source_path = root / "track02.bin"
        trace_path.write_text("\n".join([header, *trace_lines, ""]), encoding="ascii")
        source_path.write_bytes(source)
        output = io.StringIO()
        with (
            mock.patch.object(sys, "argv", [str(VERIFIER), str(trace_path), str(source_path)]),
            mock.patch.object(verifier, "TRACK02_IDENTITIES", identities),
            contextlib.redirect_stdout(output),
            contextlib.redirect_stderr(output),
        ):
            result = verifier.main()
        return result, output.getvalue()


def verify_authentic_source(source_path: Path) -> None:
    raw = source_path.read_bytes()
    projected = verifier.project_mode1_user_data(raw, 2352, 16, 2048)
    media_md5 = hashlib.md5(raw).hexdigest()
    candidates_by_md5 = {
        "b7afb338ad31be1025b53f9aff12d73a": {
            0x5999: (0x968C9, 0xE00C9, 0x1298C9, 0x1730C9, 0x1BC8C9, 0x2060C9, 0x24F8CC),
            0x599D: (0x968CD, 0xE00CD, 0x1298CD, 0x1730CD, 0x1BC8CD, 0x2060CD, 0x24F8D0),
            0xC208: (0x97268, 0xE0A68, 0x12A268, 0x173A68, 0x1BD268, 0x206A68),
        },
        "f23601102138f87c33025877767ebf76": {
            0x5999: (0x971F9, 0xE09F9, 0x12A1F9, 0x1739F9, 0x1BD1F9, 0x2069F9, 0x2501F9),
            0x599D: (0x971FD, 0xE09FD, 0x12A1FD, 0x1739FD, 0x1BD1FD, 0x2069FD, 0x2501FD),
            0xC208: (0x97B98, 0xE1398, 0x12AB98, 0x174398, 0x1BDB98, 0x207398, 0x250B98),
        },
    }
    raw_candidates = candidates_by_md5[media_md5]

    def to_projected_offset(raw_offset: int) -> int:
        sector, in_sector = divmod(raw_offset, 2352)
        assert 16 <= in_sector < 16 + 2048
        return sector * 2048 + in_sector - 16

    expected = tuple(
        (pc, to_projected_offset(offsets[0]))
        for pc, offsets in raw_candidates.items()
    )
    trace_lines = []
    for sequence, (pc, projected_offset) in enumerate(expected):
        window = projected[projected_offset : projected_offset + 64]
        assert len(window) == 64
        trace_lines.append(row(pc, 0x68 if pc != 0xC208 else 0x69,
                               sequence, sequence + 1, window))

    temp_parent = ROOT / "build" / "theron-map-context-authentic-media"
    temp_parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="run-", dir=temp_parent) as name:
        trace_path = Path(name) / "context.trace"
        trace_path.write_text("\n".join([HEADER, *trace_lines, ""]), encoding="ascii")
        edition, _, _, matches, _ = verifier.verify(trace_path, source_path)
    expected_edition = "JP-Rev1" if media_md5.startswith("b7afb") else "US"
    assert edition == expected_edition
    for pc, expected_offsets in raw_candidates.items():
        actual = set(matches[pc])
        expected_pairs = {
            (to_projected_offset(raw_offset), raw_offset)
            for raw_offset in expected_offsets
        }
        assert actual == expected_pairs, (pc, sorted(actual), sorted(expected_pairs))


def main() -> None:
    first = code_window(13)
    second = code_window(71)
    third = code_window(149)
    # Each synthetic raw sector has an 8-byte header, 64-byte payload, and
    # 8-byte trailer. These fixtures exercise projection boundaries only;
    # authentic JP/US media hashes remain required by the production verifier.
    source = bytearray(80 * 3)
    source[8:72] = first
    source[88:152] = second
    header_match = code_window(201)
    source[160:224] = header_match
    crossing_match = code_window(233)
    valid = [
        row(PCS[0][0], PCS[0][1], 0, 100, first),
        row(PCS[1][0], PCS[1][1], 1, 105, second),
        row(PCS[2][0], PCS[2][1], 2, 109, third),
    ]

    result, output = run(valid, bytes(source))
    assert result == 0, output
    assert (
        "pc=$5999 rows=1 "
        "track02_payload_candidates=projected=0x0/raw=0x8/sector=0/payload=0x0"
    ) in output
    assert (
        "pc=$599D rows=1 "
        "track02_payload_candidates=projected=0x40/raw=0x58/sector=1/payload=0x0"
    ) in output
    assert "pc=$C208 rows=1 track02_payload_candidates=none" in output

    result, output = run(valid, bytes(source), header=HEADER_V5)
    assert result == 0, output

    projected = verifier.project_mode1_user_data(bytes(source), 80, 8, 64)
    assert verifier.matching_offsets(projected, header_match, 64, 80, 8) == []
    raw_crossing = bytearray(80 * 2)
    raw_crossing[40:104] = crossing_match
    projected_crossing = verifier.project_mode1_user_data(
        bytes(raw_crossing), 80, 8, 64
    )
    assert verifier.matching_offsets(projected_crossing, crossing_match, 64, 80, 8) == []

    authentic_path = os.environ.get("THERON_TRACK02_BIN")
    if authentic_path:
        verify_authentic_source(Path(authentic_path))

    result, output = run(valid[:-1], bytes(source))
    assert result == 2 and "missing required consumer PCs" in output

    result, output = run(
        [
            *valid,
            "map_reader_scratch_consumer_instruction_context_truncated="
            "sample_limit pc=5999 count=1 limit=1",
        ],
        bytes(source),
    )
    assert result == 2 and "was truncated at $5999" in output

    malformed_mpr = valid.copy()
    malformed_mpr[0] = malformed_mpr[0].replace("pc_mpr=68", "pc_mpr=67")
    result, output = run(malformed_mpr, bytes(source))
    assert result == 2 and "invalid MPR context" in output

    duplicate_sequence = valid.copy()
    duplicate_sequence[1] = duplicate_sequence[1].replace("sequence=1", "sequence=0")
    result, output = run(duplicate_sequence, bytes(source))
    assert result == 2 and "non-contiguous consumer sequence" in output

    print("test_verify_theron_map_reader_consumer_context: PASS")


if __name__ == "__main__":
    main()
