#!/usr/bin/env python3
"""Exercise the parser used to validate future authentic consumer traces.

The generated trace and byte corpus are test-only fixtures for the verifier;
they do not stand in for Theron media or runtime evidence.
"""

from __future__ import annotations

import contextlib
import hashlib
import importlib.util
import io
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


def run(trace_lines: list[str], source: bytes) -> tuple[int, str]:
    source_md5 = hashlib.md5(source).hexdigest()
    source_sha256 = hashlib.sha256(source).hexdigest()
    identities = {len(source): (source_md5, source_sha256, "test-fixture")}
    temp_parent = ROOT / "build" / "theron-map-context-verifier"
    temp_parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(
        prefix="run-", dir=temp_parent
    ) as name:
        root = Path(name)
        trace_path = root / "context.trace"
        source_path = root / "track02.bin"
        trace_path.write_text("\n".join([HEADER, *trace_lines, ""]), encoding="ascii")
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


def main() -> None:
    first = code_window(13)
    second = code_window(71)
    third = code_window(149)
    source = bytearray(4096)
    source[128 : 128 + len(first)] = first
    source[1024 : 1024 + len(second)] = second
    valid = [
        row(PCS[0][0], PCS[0][1], 0, 100, first),
        row(PCS[1][0], PCS[1][1], 1, 105, second),
        row(PCS[2][0], PCS[2][1], 2, 109, third),
    ]

    result, output = run(valid, bytes(source))
    assert result == 0, output
    assert "pc=$5999 rows=1 jp_track02_raw_candidates=0x80" in output
    assert "pc=$599D rows=1 jp_track02_raw_candidates=0x400" in output
    assert "pc=$C208 rows=1 jp_track02_raw_candidates=none" in output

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
