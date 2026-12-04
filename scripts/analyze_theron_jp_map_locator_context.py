#!/usr/bin/env python3
"""Join captured JP locator-table reads to $50D2/$50D6 and authentic media.

This verifies byte reads and CPU address mapping only. It does not select the
loaded source copy or assign active-map, pose, tile, movement, or rendering
semantics.
"""

from __future__ import annotations

import argparse
import hashlib
import re
import sys
from dataclasses import dataclass
from pathlib import Path


TRACE_HEADERS = {
    "source=mednafen-pce-fast-theron-movement-context-v4 "
    "event_sequence_source=TheronTraceCDSharedEventSequence",
    "source=mednafen-pce-fast-theron-movement-context-v5 "
    "event_sequence_source=TheronTraceCDSharedEventSequence",
}
TRACK02_SIZE = 8_102_640
TRACK02_MD5 = "b7afb338ad31be1025b53f9aff12d73a"
TRACK02_SHA256 = "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"
TABLE_START = 0x6A91
TABLE_END = 0x6B02
TABLE_RAW_OFFSET = 0xB1061
TABLE_SIZE = TABLE_END - TABLE_START + 1
TABLE_SHA256 = "30fd48219520053e4588aecc357bd211a6c3a3f3cb217dfb40c41544426431db"
TABLE_PHYSICAL_START = 0x0E8A91
TABLE_PHYSICAL_END = 0x0E8B02
LOCATOR_READ_PREFIX = "map_locator_list_read "
LOCATOR_TRUNCATED_PREFIX = "map_locator_list_read_truncated="
CONTEXT_PREFIX = "map_index_reader_instruction_context "
CONTEXT_TRUNCATED_PREFIX = "map_index_reader_instruction_context_truncated="
FIELDS = re.compile(r"([a-z0-9_]+)=([^ ]+)")
SECTOR_BYTES = 2352
USER_OFFSET = 16
USER_BYTES = 2048
READER_PCS = (0x50D2, 0x50D6)
CALLER_PC = 0x50E4
CALLEE_PC = 0x4FA7
EXPECTED_CALLEE_RETURN_PC = 0x50E7
SOURCE_CONTEXT_PCS = (*READER_PCS, CALLER_PC, CALLEE_PC)


@dataclass(frozen=True)
class ReaderContext:
    sequence: int
    event_sequence: int
    frame: int
    pc: int
    y: int
    pointer_low: int
    pointer_high: int
    mprs: tuple[int, ...]
    code_window: bytes
    stack_return_candidate_pc: int | None


@dataclass(frozen=True)
class LocatorRead:
    sequence: int
    event_sequence: int
    frame: int
    logical_address: int
    physical_address: int
    value: int
    pc: int
    mpr3: int
    mprs: tuple[int, ...]


def fail(message: str) -> int:
    print(f"FAIL: {message}", file=sys.stderr)
    return 2


def project_track02(raw: bytes) -> bytes:
    if not raw or len(raw) != TRACK02_SIZE or len(raw) % SECTOR_BYTES:
        raise ValueError("input is not the authenticated JP Rev. 1 raw Track 02 size")
    return b"".join(
        raw[offset + USER_OFFSET : offset + USER_OFFSET + USER_BYTES]
        for offset in range(0, len(raw), SECTOR_BYTES)
    )


def raw_to_projected_offset(raw_offset: int) -> int:
    sector, within_sector = divmod(raw_offset, SECTOR_BYTES)
    if not USER_OFFSET <= within_sector < USER_OFFSET + USER_BYTES:
        raise ValueError("locator table source offset is outside a MODE1 user payload")
    return sector * USER_BYTES + within_sector - USER_OFFSET


def matching_offsets(source: bytes, window: bytes) -> list[tuple[int, int]]:
    """Return all payload-aligned (projection, raw BIN) offsets for a window."""
    offsets: list[tuple[int, int]] = []
    start = 0
    while True:
        projected = source.find(window, start)
        if projected < 0:
            return offsets
        payload_offset = projected % USER_BYTES
        if payload_offset + len(window) <= USER_BYTES:
            sector = projected // USER_BYTES
            raw_offset = sector * SECTOR_BYTES + USER_OFFSET + payload_offset
            offsets.append((projected, raw_offset))
        start = projected + 1


def parse_fields(line: str, line_number: int, kind: str) -> dict[str, str]:
    fields = dict(FIELDS.findall(line))
    if not fields:
        raise ValueError(f"malformed {kind} row on line {line_number}")
    return fields


def parse_int(fields: dict[str, str], key: str, line_number: int, *, base: int = 10) -> int:
    try:
        return int(fields[key], base)
    except (KeyError, ValueError) as error:
        raise ValueError(f"malformed {key} in trace line {line_number}") from error


def parse_mprs(fields: dict[str, str], line_number: int) -> tuple[int, ...]:
    try:
        return tuple(int(fields[f"mpr{index}"], 16) for index in range(8))
    except (KeyError, ValueError) as error:
        raise ValueError(f"malformed MPR vector in trace line {line_number}") from error


def parse_context(fields: dict[str, str], line_number: int) -> ReaderContext:
    pc = parse_int(fields, "pc", line_number, base=16)
    if pc not in SOURCE_CONTEXT_PCS:
        raise ValueError(f"unexpected reader-context PC ${pc:04X} on line {line_number}")
    mprs = parse_mprs(fields, line_number)
    pc_mpr = parse_int(fields, "pc_mpr", line_number, base=16)
    physical_pc = parse_int(fields, "physical_pc", line_number, base=16)
    if pc_mpr != mprs[pc >> 13] or physical_pc != (pc_mpr << 13) | (pc & 0x1FFF):
        raise ValueError(f"invalid reader-context code mapping on line {line_number}")
    try:
        opcode = int(fields["opcode"], 16)
        code_window = bytes.fromhex(fields["code_window"])
    except (KeyError, ValueError) as error:
        raise ValueError(f"malformed reader-context opcode window on line {line_number}") from error
    if len(code_window) != 64 or code_window[0] != opcode:
        raise ValueError(f"invalid 64-byte reader-context window on line {line_number}")
    sequence = parse_int(fields, "sequence", line_number)
    event_sequence = parse_int(fields, "event_sequence", line_number)
    frame = parse_int(fields, "frame", line_number)
    y = parse_int(fields, "y", line_number, base=16)
    if any(value > 0xFF for value in (y, *mprs)):
        raise ValueError(f"reader context byte is out of range on line {line_number}")
    stack_return_candidate_pc = None
    if pc == CALLER_PC:
        if code_window[:3] != bytes((0x20, 0xA7, 0x4F)):
            raise ValueError("$50E4 context does not encode JSR $4FA7")
    elif pc == CALLEE_PC:
        stack_mpr = parse_int(fields, "stack_mpr", line_number, base=16)
        stack_sp = parse_int(fields, "stack_sp", line_number, base=16)
        low_logical = parse_int(fields, "stack_low_logical", line_number, base=16)
        high_logical = parse_int(fields, "stack_high_logical", line_number, base=16)
        low_physical = parse_int(fields, "stack_low_physical", line_number, base=16)
        high_physical = parse_int(fields, "stack_high_physical", line_number, base=16)
        low = parse_int(fields, "stack_low", line_number, base=16)
        high = parse_int(fields, "stack_high", line_number, base=16)
        if any(value > 0xFF for value in (stack_mpr, stack_sp, low, high)):
            raise ValueError("$4FA7 stack byte is out of range")
        expected_low_logical = 0x2100 | ((stack_sp + 1) & 0xFF)
        expected_high_logical = 0x2100 | ((stack_sp + 2) & 0xFF)
        if stack_mpr != mprs[1] or low_logical != expected_low_logical or high_logical != expected_high_logical:
            raise ValueError("$4FA7 stack addresses disagree with MPR1 or stack pointer")
        if low_physical != (stack_mpr << 13) | (low_logical & 0x1FFF):
            raise ValueError("$4FA7 low stack physical mapping is inconsistent")
        if high_physical != (stack_mpr << 13) | (high_logical & 0x1FFF):
            raise ValueError("$4FA7 high stack physical mapping is inconsistent")
        stack_return_candidate_pc = ((high << 8) | low) + 1
    return ReaderContext(
        sequence=sequence,
        event_sequence=event_sequence,
        frame=frame,
        pc=pc,
        y=y,
        pointer_low=parse_int(fields, "page1_2a", line_number, base=16),
        pointer_high=parse_int(fields, "page1_2b", line_number, base=16),
        mprs=mprs,
        code_window=code_window,
        stack_return_candidate_pc=stack_return_candidate_pc,
    )


def parse_read(fields: dict[str, str], line_number: int) -> LocatorRead:
    pc = parse_int(fields, "pc", line_number, base=16)
    if pc not in READER_PCS:
        raise ValueError(f"unexpected locator-read PC ${pc:04X} on line {line_number}")
    mprs = parse_mprs(fields, line_number)
    pc_mpr = parse_int(fields, "pc_mpr", line_number, base=16)
    physical_pc = parse_int(fields, "physical_pc", line_number, base=16)
    if pc_mpr != mprs[pc >> 13] or physical_pc != (pc_mpr << 13) | (pc & 0x1FFF):
        raise ValueError(f"invalid locator-read code mapping on line {line_number}")
    return LocatorRead(
        sequence=parse_int(fields, "sequence", line_number),
        event_sequence=parse_int(fields, "event_sequence", line_number),
        frame=parse_int(fields, "frame", line_number),
        logical_address=parse_int(fields, "logical_address", line_number, base=16),
        physical_address=parse_int(fields, "physical_address", line_number, base=16),
        value=parse_int(fields, "value", line_number, base=16),
        pc=pc,
        mpr3=mprs[3],
        mprs=mprs,
    )


def analyze(trace_path: Path, source_path: Path) -> list[str]:
    lines = trace_path.read_text(encoding="ascii").splitlines()
    raw = source_path.read_bytes()
    if len(raw) != TRACK02_SIZE:
        raise ValueError("Track 02 size does not match authentic JP Rev. 1")
    if hashlib.md5(raw).hexdigest() != TRACK02_MD5 or hashlib.sha256(raw).hexdigest() != TRACK02_SHA256:
        raise ValueError("Track 02 identity does not match authentic JP Rev. 1")
    if not lines or lines[0] not in TRACE_HEADERS:
        raise ValueError("unexpected movement-context trace header")
    payload = project_track02(raw)
    table_payload_offset = raw_to_projected_offset(TABLE_RAW_OFFSET)
    table_bytes = raw[TABLE_RAW_OFFSET : TABLE_RAW_OFFSET + TABLE_SIZE]
    if len(table_bytes) != TABLE_SIZE or hashlib.sha256(table_bytes).hexdigest() != TABLE_SHA256:
        raise ValueError("authentic JP locator-table source span failed its hash")
    if payload[table_payload_offset : table_payload_offset + TABLE_SIZE] != table_bytes:
        raise ValueError("raw locator-table span disagrees with projected user data")
    if payload.find(table_bytes) != table_payload_offset or payload.find(table_bytes, table_payload_offset + 1) >= 0:
        raise ValueError("locator-table source span is not unique in projected Track 02")

    contexts: list[ReaderContext] = []
    reads: list[LocatorRead] = []
    relevant_events: list[int] = []
    context_counts = {pc: 0 for pc in SOURCE_CONTEXT_PCS}
    context_source_matches = {pc: set() for pc in SOURCE_CONTEXT_PCS}
    previous_context_sequence = -1
    for line_number, line in enumerate(lines[1:], 2):
        if line.startswith(LOCATOR_TRUNCATED_PREFIX):
            raise ValueError(f"locator data-read trace was truncated on line {line_number}")
        if line.startswith(CONTEXT_TRUNCATED_PREFIX):
            fields = parse_fields(line, line_number, "reader truncation")
            pc = parse_int(fields, "pc", line_number, base=16)
            if pc in SOURCE_CONTEXT_PCS:
                raise ValueError(f"${pc:04X} reader contexts were truncated on line {line_number}")
        if line.startswith(CONTEXT_PREFIX):
            fields = parse_fields(line, line_number, "reader context")
            context_pc = parse_int(fields, "pc", line_number, base=16)
            if context_pc not in SOURCE_CONTEXT_PCS:
                continue
            context = parse_context(fields, line_number)
            if context.sequence <= previous_context_sequence:
                raise ValueError("reader-context sequence is not strictly increasing")
            previous_context_sequence = context.sequence
            context_counts[context.pc] += 1
            matches = matching_offsets(payload, context.code_window)
            if not matches:
                raise ValueError(
                    f"${context.pc:04X} instruction window does not occur in authentic JP Track 02"
                )
            context_source_matches[context.pc].update(matches)
            contexts.append(context)
            relevant_events.append(context.event_sequence)
        elif line.startswith(LOCATOR_READ_PREFIX):
            read = parse_read(parse_fields(line, line_number, "locator read"), line_number)
            reads.append(read)
            relevant_events.append(read.event_sequence)

    if not reads:
        raise ValueError("no locator-table data reads were recorded")
    missing_contexts = [pc for pc in SOURCE_CONTEXT_PCS if context_counts[pc] == 0]
    if missing_contexts:
        rendered = ",".join(f"${pc:04X}" for pc in missing_contexts)
        raise ValueError(f"missing required reader contexts: {rendered}")
    caller_contexts = [context for context in contexts if context.pc == CALLER_PC]
    callee_contexts = [context for context in contexts if context.pc == CALLEE_PC]
    caller_callee_pairs = 0
    consumed_callee_events: set[int] = set()
    for caller in caller_contexts:
        later_callees = [
            callee for callee in callee_contexts
            if callee.frame == caller.frame and callee.event_sequence > caller.event_sequence
            and callee.event_sequence not in consumed_callee_events
        ]
        if not later_callees:
            raise ValueError("$50E4 caller has no unpaired later same-frame $4FA7 entry")
        callee = min(later_callees, key=lambda row: row.event_sequence)
        if caller.mprs[CALLER_PC >> 13] != callee.mprs[CALLEE_PC >> 13]:
            raise ValueError("$50E4 caller and $4FA7 callee use different MPR pages")
        if callee.stack_return_candidate_pc != EXPECTED_CALLEE_RETURN_PC:
            rendered = callee.stack_return_candidate_pc
            raise ValueError(
                f"$4FA7 stack return candidate is {rendered!r}, expected ${EXPECTED_CALLEE_RETURN_PC:04X}"
            )
        consumed_callee_events.add(callee.event_sequence)
        caller_callee_pairs += 1
    for previous, current in zip(relevant_events, relevant_events[1:]):
        if current <= previous:
            raise ValueError("reader-context and locator-read event order is not strictly increasing")
    for expected, read in enumerate(reads):
        if read.sequence != expected:
            raise ValueError("locator-read sequence is not contiguous")
        if not (TABLE_START <= read.logical_address <= TABLE_END):
            raise ValueError(f"logical read ${read.logical_address:04X} is outside the locator table")
        if not (TABLE_PHYSICAL_START <= read.physical_address <= TABLE_PHYSICAL_END):
            raise ValueError(f"physical read ${read.physical_address:06X} is outside the mapped locator table")
        if read.mpr3 != 0x74:
            raise ValueError(f"locator read used MPR3=${read.mpr3:02X}, expected $74")
        mapped = (read.mpr3 << 13) | (read.logical_address & 0x1FFF)
        if mapped != read.physical_address:
            raise ValueError("logical-to-physical locator-read mapping is inconsistent")
        matching = [
            context for context in contexts
            if context.frame == read.frame and context.pc == read.pc
            and context.event_sequence < read.event_sequence
        ]
        if not matching:
            raise ValueError(f"locator read at ${read.pc:04X} has no preceding same-frame reader context")
        context = max(matching, key=lambda row: row.event_sequence)
        effective = ((context.pointer_high << 8) | context.pointer_low) + context.y
        if read.logical_address != (effective & 0xFFFF):
            raise ValueError(
                f"locator read ${read.logical_address:04X} disagrees with ${read.pc:04X} pointer+Y "
                f"(${effective & 0xFFFF:04X})"
            )
        source_offset = table_payload_offset + read.logical_address - TABLE_START
        if payload[source_offset] != read.value:
            raise ValueError(
                f"read value ${read.value:02X} at ${read.logical_address:04X} disagrees with authentic JP byte "
                f"${payload[source_offset]:02X}"
            )

    counts = {pc: sum(read.pc == pc for read in reads) for pc in READER_PCS}
    addresses = sorted({read.logical_address for read in reads})
    return [
        f"PASS: authentic_jp_track02_bytes={len(raw)} locator_table_source_sha256={TABLE_SHA256}",
        f"joined_locator_reads={len(reads)} reader_contexts={len(contexts)} "
        f"pc_50d2_reads={counts[0x50D2]} pc_50d6_reads={counts[0x50D6]} "
        f"caller_callee_pairs={caller_callee_pairs}",
        "logical_addresses=" + ",".join(f"${address:04X}" for address in addresses),
        "source_context_candidates=" + ";".join(
            f"${pc:04X}=" + ",".join(
                f"0x{projected:x}/LBA{raw_offset // SECTOR_BYTES}"
                for projected, raw_offset in sorted(context_source_matches[pc])
            )
            for pc in SOURCE_CONTEXT_PCS
        ),
        "boundary=authentic byte reads and effective-address joins only; source-copy, gameplay, and map semantics remain unproven",
    ]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path, help="PCE Fast movement-context trace with locator data reads")
    parser.add_argument("track02", type=Path, help="authentic JP Rev. 1 raw Track 02 BIN")
    args = parser.parse_args()
    try:
        print("\n".join(analyze(args.trace, args.track02)))
    except (OSError, UnicodeError, ValueError) as error:
        return fail(str(error))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
