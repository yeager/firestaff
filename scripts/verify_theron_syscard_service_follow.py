#!/usr/bin/env python3
"""Verify an authentic JP System Card $E206 service-follow trace."""

from __future__ import annotations

import argparse
import hashlib
import re
from pathlib import Path


HEADER = (
    "source=mednafen-pce-fast-system-card-service-follow-v1 "
    "event_sequence_source=TheronTraceCDSharedEventSequence arm_pc=e206 "
    "expected_target=2b26 limit=512 terminals=e209,ec05"
)
TRACK02_MD5 = "b7afb338ad31be1025b53f9aff12d73a"
FIRST_FETCH = bytes.fromhex(
    "c2a24aa92085faa93085fba9b685fca9df85fdb1fad1fcf00160c8"
)
TRACE_ROW = re.compile(
    r"^service_follow index=(\d+) event_sequence=(\d+) logical_pc=([0-9a-f]{4}) "
    r"physical_pc=([0-9a-f]{6}) bytes=([0-9a-f]{8}) "
    r"physical_bytes=([0-9a-f]{6}),([0-9a-f]{6}),([0-9a-f]{6}),([0-9a-f]{6}) "
    r"valid_mask=([0-9a-f]) .* mpr0=([0-9a-f]{2}) mpr1=([0-9a-f]{2}) "
    r"mpr2=([0-9a-f]{2}) mpr3=([0-9a-f]{2}) mpr4=([0-9a-f]{2}) "
    r"mpr5=([0-9a-f]{2}) mpr6=([0-9a-f]{2}) mpr7=([0-9a-f]{2})$"
)
ARM = re.compile(
    r"^service_follow_arm event_sequence=(\d+) logical_pc=e206 physical_pc=000206$"
)
TERMINAL = re.compile(
    r"^service_follow_terminal event_sequence=(\d+) reason=terminal-pc "
    r"pc=(e209|ec05) rows=(\d+)$"
)


def unique_offset(data: bytes, needle: bytes) -> int:
    offsets: list[int] = []
    start = 0
    while True:
        offset = data.find(needle, start)
        if offset < 0:
            break
        offsets.append(offset)
        start = offset + 1
    if len(offsets) != 1:
        raise ValueError(f"expected one authentic Track 02 code-window occurrence, found {len(offsets)}")
    return offsets[0]


def verify(trace_path: Path, track02_path: Path) -> tuple[int, int, int, str, int]:
    lines = trace_path.read_text(encoding="ascii").splitlines()
    if not lines or lines[0] != HEADER:
        raise ValueError("unexpected service-follow schema")
    media = track02_path.read_bytes()
    media_md5 = hashlib.md5(media).hexdigest()
    if media_md5 != TRACK02_MD5:
        raise ValueError("Track 02 is not the authenticated JP raw BIN")
    source_offset = unique_offset(media, FIRST_FETCH)
    arm_match = ARM.fullmatch(lines[1]) if len(lines) > 1 else None
    if not arm_match:
        raise ValueError("missing exact $E206 arm record")
    previous_event = int(arm_match.group(1))
    rows = 0
    matched_bytes = 0
    seen_pcs: set[int] = set()
    pc_sequence: list[int] = []
    terminal: tuple[int, int, str] | None = None
    for line_number, line in enumerate(lines[2:], 3):
        terminal_match = TERMINAL.fullmatch(line)
        if terminal_match:
            if terminal is not None:
                raise ValueError(f"line {line_number}: duplicate terminal record")
            event, pc, count = terminal_match.groups()
            event_id = int(event)
            if event_id <= previous_event or int(count) != rows:
                raise ValueError(f"line {line_number}: invalid terminal sequence or count")
            terminal = (event_id, int(count), pc)
            previous_event = event_id
            continue
        if terminal is not None:
            raise ValueError(f"line {line_number}: data follows terminal record")
        match = TRACE_ROW.fullmatch(line)
        if not match:
            raise ValueError(f"line {line_number}: malformed service-follow row")
        groups = match.groups()
        index, event, pc, physical = (
            int(groups[0]), int(groups[1]), int(groups[2], 16), int(groups[3], 16)
        )
        opcode_bytes = bytes.fromhex(groups[4])
        physical_bytes = [int(groups[i], 16) for i in range(5, 9)]
        valid_mask = int(groups[9], 16)
        mprs = [int(value, 16) for value in groups[10:18]]
        if index != rows or event <= previous_event:
            raise ValueError(f"line {line_number}: non-contiguous row index or event sequence")
        if rows == 0 and pc != 0x2B26:
            raise ValueError("first fetch after $E206 is not $2B26")
        if physical != (mprs[pc >> 13] << 13) | (pc & 0x1FFF):
            raise ValueError(f"line {line_number}: physical PC disagrees with MPR mapping")
        for byte_index, byte in enumerate(opcode_bytes):
            logical = (pc + byte_index) & 0xFFFF
            slot = logical >> 13
            valid = bool(valid_mask & (1 << byte_index))
            if valid and physical_bytes[byte_index] != (mprs[slot] << 13) | (logical & 0x1FFF):
                raise ValueError(f"line {line_number}: opcode-byte physical mapping mismatch")
            if not valid and (byte or physical_bytes[byte_index]):
                raise ValueError(f"line {line_number}: invalid opcode byte is not zeroed")
            if 0x2B26 <= pc <= 0x2CC7 and logical <= 0x2CC7:
                if mprs[1] != 0xF8:
                    raise ValueError(f"line {line_number}: service code bank changed unexpectedly")
                source_byte = media[source_offset + logical - 0x2B26]
                if byte != source_byte:
                    raise ValueError(f"line {line_number}: fetched service byte differs from authentic Track 02")
                matched_bytes += 1
        seen_pcs.add(pc)
        pc_sequence.append(pc)
        previous_event = event
        rows += 1
    if terminal is None:
        raise ValueError("missing complete service-follow terminal record")
    if terminal[1] != rows or terminal[2] not in {"e209", "ec05"}:
        raise ValueError("unexpected service-follow terminal PC")
    if not ({0xE009, 0xEC05} <= seen_pcs or 0xE209 in seen_pcs):
        raise ValueError("service trace did not reach a recognized return/handoff boundary")
    if matched_bytes == 0:
        raise ValueError("no fetched service instruction bytes matched authentic Track 02")
    loop_start = pc_sequence.index(0x2B39)
    loop_end = pc_sequence.index(0x2B44, loop_start)
    compare_iteration = [0x2B39, 0x2B3B, 0x2B3D, 0x2B40, 0x2B41, 0x2B42]
    loop_sequence = pc_sequence[loop_start:loop_end]
    if len(loop_sequence) % len(compare_iteration):
        raise ValueError("comparison loop ended with an incomplete instruction sequence")
    compare_iterations = len(loop_sequence) // len(compare_iteration)
    if compare_iterations != 0x4A or any(
        loop_sequence[index : index + len(compare_iteration)] != compare_iteration
        for index in range(0, len(loop_sequence), len(compare_iteration))
    ):
        raise ValueError("74-byte comparison did not take its equal branch on every iteration")
    if 0x2B3F in pc_sequence or pc_sequence[loop_end] != 0x2B44:
        raise ValueError("comparison loop took its mismatch return or missed its success exit")
    return rows, matched_bytes, source_offset, terminal[2], compare_iterations


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("trace", type=Path)
    parser.add_argument("track02", type=Path)
    args = parser.parse_args()
    try:
        rows, matched, offset, terminal, compares = verify(args.trace, args.track02)
    except (OSError, UnicodeError, ValueError) as error:
        raise SystemExit(f"FAIL: {error}") from error
    print(
        f"PASS: rows={rows} source_matched_opcode_bytes={matched} "
        f"track02_raw_offset=0x{offset:x} equal_compare_iterations={compares} "
        f"terminal_pc={terminal}"
    )


if __name__ == "__main__":
    main()
