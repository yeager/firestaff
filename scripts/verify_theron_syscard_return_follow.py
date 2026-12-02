#!/usr/bin/env python3
"""Verify source mappings and branch facts in a bounded System Card return trace."""

from __future__ import annotations

import argparse
import hashlib
from pathlib import Path


HEADER = (
    "source=mednafen-pce-fast-theron-syscard-return-follow-v1 "
    "event_sequence_source=TheronTraceCDSharedEventSequence arm_pc=e206 "
    "start_pc=ec05 limit=2048 "
    "tracks=2cca,2ccc,2cce,2cd0,2cd1,2cd4,ec05,ec49,ec4e,ec51,ec55,ec58,ec5c,ec5f,ec62,ec64,ec66,ec69,ec6b,ec6c,ec72,ec73,ec76,e900,e9c5,e20b,e209,e20a,e11d,e12c,e130"
)
HEADER_V2 = HEADER.replace(
    "theron-syscard-return-follow-v1", "theron-syscard-return-follow-v2"
)
TRACK02_MD5 = "b7afb338ad31be1025b53f9aff12d73a"
SYSCARD_MD5 = "ff1a674273fe3540ccef576376407d1d"
TRACK02_BASE = 0x80D36
TRACK02_PC_BASE = 0x2B26
SYSCARD_HEADER_SIZE = 0x200
SYSCARD_PC_BASE = 0xE000


def fail(message: str) -> None:
    raise ValueError(message)


def parse_fields(line: str, kind: str, line_number: int) -> dict[str, str]:
    parts = line.split()
    if not parts or parts[0] != kind:
        fail(f"line {line_number}: expected {kind} record")
    fields: dict[str, str] = {}
    for part in parts[1:]:
        if "=" not in part:
            fail(f"line {line_number}: malformed {kind} field")
        key, value = part.split("=", 1)
        if key in fields:
            fail(f"line {line_number}: duplicate {kind} field {key}")
        fields[key] = value
    return fields


def integer(fields: dict[str, str], key: str, base: int = 16) -> int:
    try:
        return int(fields[key], base)
    except (KeyError, ValueError) as error:
        raise ValueError(f"invalid or missing {key} field") from error


def target_receipt_sequence_is_adjacent(target_event: int, receipt_event: int) -> bool:
    """Allow the jump receipt, terminal row, then the first target fetch."""
    return (
        target_event <= receipt_event <= target_event + 1
        or receipt_event <= target_event <= receipt_event + 2
    )


def verify(
    trace_path: Path,
    track02_path: Path,
    syscard_path: Path,
    bootstrap_follow_path: Path | None = None,
) -> dict[str, str | int]:
    lines = trace_path.read_text(encoding="ascii").splitlines()
    if not lines or lines[0] not in (HEADER, HEADER_V2):
        fail("unexpected return-follow trace schema")
    track02 = track02_path.read_bytes()
    syscard = syscard_path.read_bytes()
    if hashlib.md5(track02).hexdigest() != TRACK02_MD5:
        fail("Track 02 is not the authenticated JP raw BIN")
    if hashlib.md5(syscard).hexdigest() != SYSCARD_MD5:
        fail("System Card is not the authenticated image")

    if len(lines) < 3:
        fail("return-follow trace is incomplete")
    arm = parse_fields(lines[1], "return_trace_arm", 2)
    if arm.get("pc") != "e206":
        fail("trace was not armed at $E206")
    previous_event = integer(arm, "event_sequence", 10)
    started = False
    rows = 0
    row_pc: list[int] = []
    row_by_pc: dict[int, list[dict[str, str]]] = {}
    target: dict[str, str] | None = None
    branch_e11d: dict[str, str] | None = None
    terminal: dict[str, str] | None = None
    for line_number, line in enumerate(lines[2:], 3):
        kind = line.split(maxsplit=1)[0] if line else ""
        fields = parse_fields(line, kind, line_number)
        event = integer(fields, "event_sequence", 10)
        if event <= previous_event:
            fail(f"line {line_number}: shared event sequence did not increase")
        previous_event = event

        if kind == "return_trace_start":
            if started or fields.get("pc") != "ec05":
                fail(f"line {line_number}: invalid or duplicate start record")
            started = True
        elif kind == "return_follow":
            if not started:
                fail(f"line {line_number}: instruction row precedes $EC05 start")
            if integer(fields, "index", 10) != rows:
                fail(f"line {line_number}: non-contiguous row index")
            pc = integer(fields, "logical_pc")
            mprs = [integer(fields, f"mpr{index}") for index in range(8)]
            slot = pc >> 13
            expected_physical = (mprs[slot] << 13) | (pc & 0x1FFF)
            if integer(fields, "physical_pc") != expected_physical:
                fail(f"line {line_number}: logical/physical PC mapping mismatch")
            if mprs[7] != 0:
                fail(f"line {line_number}: System Card BIOS is not mapped in MPR7")
            raw_bytes = bytes.fromhex(fields["bytes"])
            if pc <= 0x2CD4:
                if mprs[1] != 0xF8:
                    fail(f"line {line_number}: JP routine is not mapped in MPR1=$F8")
                offset = TRACK02_BASE + pc - TRACK02_PC_BASE
                expected_bytes = track02[offset : offset + 4]
            elif 0xE000 <= pc <= 0xFBFF:
                offset = SYSCARD_HEADER_SIZE + pc - SYSCARD_PC_BASE
                expected_bytes = syscard[offset : offset + 4]
            else:
                expected_bytes = b""
            if expected_bytes and raw_bytes[: len(expected_bytes)] != expected_bytes:
                fail(f"line {line_number}: opcode bytes disagree with authentic source")

            if pc == 0x2CD1:
                if integer(fields, "indirect_valid") & 1 == 0:
                    fail(f"line {line_number}: $2007 pointer mapping is unavailable")
                expected_pointer_physical = (mprs[1] << 13) | 0x0007
                if integer(fields, "indirect_pointer_physical") != expected_pointer_physical:
                    fail(f"line {line_number}: $2007 pointer physical mapping is invalid")
                if integer(fields, "indirect_pointer") != 0x2007:
                    fail(f"line {line_number}: unexpected indirect pointer address")
                if integer(fields, "indirect_valid") & 2:
                    indirect_target = integer(fields, "indirect_target")
                    target_slot = indirect_target >> 13
                    expected_target_physical = (mprs[target_slot] << 13) | (
                        indirect_target & 0x1FFF
                    )
                    if integer(fields, "indirect_target_physical") != expected_target_physical:
                        fail(f"line {line_number}: indirect target mapping is invalid")
            row_pc.append(pc)
            row_by_pc.setdefault(pc, []).append(fields)
            rows += 1
        elif kind == "return_trace_target":
            if target is not None or fields.get("from_pc") != "2cd1":
                fail(f"line {line_number}: invalid or duplicate indirect-target receipt")
            if fields.get("match") not in (None, "1"):
                fail(f"line {line_number}: indirect target does not match the sampled PC")
            target = fields
        elif kind == "return_trace_branch":
            if branch_e11d is not None or fields.get("from_pc") != "e11d":
                fail(f"line {line_number}: invalid or duplicate $E11D branch receipt")
            next_pc = integer(fields, "next_pc")
            if next_pc not in (0xE12C, 0xE11F):
                fail(f"line {line_number}: $E11D selected an unexpected next PC")
            branch_e11d = fields
        elif kind == "return_trace_terminal":
            if terminal is not None:
                fail(f"line {line_number}: duplicate terminal record")
            terminal = fields
        else:
            fail(f"line {line_number}: unexpected record {kind}")

    if not started:
        fail("trace did not reach the $EC05 service entry")
    if rows == 0:
        fail("trace contains no mapped return-window instructions")
    terminal_reason = terminal.get("reason", "") if terminal else "capture-prefix"
    if terminal_reason not in ("", "e11d-branch", "indirect-target", "row-limit"):
        fail("unexpected return-follow terminal reason")
    if bool(branch_e11d) != (terminal_reason == "e11d-branch"):
        fail("$E11D branch and terminal records are inconsistent")
    if terminal is not None and integer(terminal, "rows", 10) != rows:
        fail("terminal row count disagrees with captured instruction rows")
    if terminal_reason == "indirect-target":
        if target is None or target.get("match") != "1":
            fail("indirect-target terminal lacks a matching target receipt")
        if 0x2CD1 not in row_by_pc:
            fail("indirect-target terminal has no source-mapped $2CD1 jump")
    if target is not None and 0x2CD1 not in row_by_pc:
        fail("indirect-target receipt has no source-mapped $2CD1 jump")
    if target is not None and target.get("match") != "1":
        fail("indirect-target receipt does not match the sampled next PC")
    if 0x2CD1 in row_pc and target is None:
        fail("$2007 indirect jump has no following-PC receipt")
    if 0x2CD1 in row_by_pc:
        jump = row_by_pc[0x2CD1][-1]
        if integer(jump, "indirect_valid") & 2 == 0:
            fail("$2007 target physical mapping is unavailable")
    post_call_index = next(
        (index for index, row in enumerate(row_pc) if row == 0x2CCA),
        None,
    )
    if post_call_index is not None:
        call_row = row_by_pc[0x2CCA][0]
        return_a = integer(call_row, "a")
        next_index = post_call_index + 1
        if return_a == 0:
            required = (0x2CCC, 0x2CCE, 0x2CD0, 0x2CD1)
            actual = row_pc[next_index:next_index + len(required)]
            if tuple(actual) != required:
                fail("zero-result return did not follow the source branch to $2CD1")
        elif next_index >= len(row_pc) or row_pc[next_index] != 0x2CD4:
            fail("nonzero service result did not take the $2CD4 RTS branch")
    target_pc = integer(target, "pc") if target else None
    target_follow_join = 0
    if target and 0x2CD1 in row_by_pc:
        jump = row_by_pc[0x2CD1][-1]
        indirect_target = integer(jump, "indirect_target")
        if "expected_pc" in target and integer(target, "expected_pc") != indirect_target:
            fail("indirect target receipt disagrees with the sampled $2007 pointer")
        if target_pc != indirect_target:
            fail("sampled post-jump PC differs from the mapped $2007 target")
        if terminal_reason == "indirect-target" and target_pc != integer(target, "expected_pc"):
            fail("indirect-target terminal does not match the recorded expected PC")
        if bootstrap_follow_path is not None:
            target_lines = bootstrap_follow_path.read_text(encoding="ascii").splitlines()
            target_rows = [
                parse_fields(line, "target_follow", index)
                for index, line in enumerate(target_lines[1:], 2)
                if line.startswith("target_follow ")
            ]
            if not target_rows:
                fail("bootstrap-follow trace contains no target instruction")
            target_start = target_rows[0]
            if integer(target_start, "logical_pc") != target_pc:
                fail("bootstrap-follow first target differs from the indirect jump target")
            mpr2 = integer(target_start, "mpr2")
            target_physical = (mpr2 << 13) | (target_pc & 0x1FFF)
            if integer(target_start, "physical_pc") != target_physical:
                fail("bootstrap-follow target physical mapping disagrees with MPR2")
            if target_physical != integer(row_by_pc[0x2CD1][-1], "indirect_target_physical"):
                fail("bootstrap-follow target physical address differs from the mapped jump target")
            target_event = integer(target_start, "event_sequence", 10)
            receipt_event = integer(target, "event_sequence", 10)
            if not target_receipt_sequence_is_adjacent(target_event, receipt_event):
                fail("target-fetch and indirect-jump receipts are not adjacent in the shared event sequence")
            target_follow_join = 1
    nonzero_return = 0x2CD4 in row_pc
    e209 = 0xE209 in row_pc
    e11d = 0xE11D in row_pc
    return {
        "rows": rows,
        "post_call": int(0x2CCA in row_pc),
        "nonzero_rts": int(nonzero_return),
        "indirect_target": f"{target_pc:04x}" if target_pc is not None else "missing",
        "e209": int(e209),
        "e11d": int(e11d),
        "e11d_next_pc": branch_e11d["next_pc"] if branch_e11d else "missing",
        "terminal": terminal_reason or "missing",
        "target_follow_join": target_follow_join,
    }


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("trace", type=Path)
    parser.add_argument("track02", type=Path)
    parser.add_argument("syscard", type=Path)
    parser.add_argument("--bootstrap-follow", type=Path)
    args = parser.parse_args()
    try:
        result = verify(args.trace, args.track02, args.syscard, args.bootstrap_follow)
    except (OSError, UnicodeError, ValueError) as error:
        raise SystemExit(f"FAIL: {error}") from error
    print(
        "PASS: source-mapped_rows={rows} post_call={post_call} "
        "nonzero_result_rts={nonzero_rts} indirect_target={indirect_target} "
        "e209={e209} e11d={e11d} e11d_next_pc={e11d_next_pc} "
        "target_follow_join={target_follow_join} terminal={terminal}".format(**result)
    )


if __name__ == "__main__":
    main()
