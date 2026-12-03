#!/usr/bin/env python3
"""Join an authentic JP CD byte window to ordered System Card RAM writes."""

from __future__ import annotations

import argparse
import hashlib
import re
import sys
from pathlib import Path


RAW_MD5 = "b7afb338ad31be1025b53f9aff12d73a"
RAW_SHA256 = "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"
RAW_SIZE = 8_102_640
ISO_MD5 = "62a39bbf43415c9739c41c2481080a49"
RAW_SECTOR_BYTES = 2_352
RAW_SECTOR_PREFIX = 224
RAW_USER_OFFSET = 16
ISO_SECTOR_BYTES = 2_048
ISO_SECTORS = 3_221
READ_HEADER = (
    "source=mednafen-pce-fast-cd-data-port-read-with-reader-mpr-context "
    "event_sequence_source=TheronTraceCDSharedEventSequence"
)
WRITE_HEADER = (
    "source=mednafen-pce-fast-main-ram-target-write-v2 "
    "event_sequence_source=TheronTraceCDSharedEventSequence"
)
FIELDS = re.compile(r"([a-z0-9_]+)=([^ ]+)")


def fail(message: str) -> int:
    print(f"FAIL: {message}", file=sys.stderr)
    return 1


def require_capture_pair(read_path: Path, write_path: Path) -> None:
    read_suffix = ".cd-data-port-read"
    write_suffix = ".pce-fast-main-ram-target-write"
    if read_path.parent.resolve() != write_path.parent.resolve():
        raise ValueError("trace files are not from one capture directory")
    if (
        not read_path.name.endswith(read_suffix)
        or not write_path.name.endswith(write_suffix)
        or read_path.name[: -len(read_suffix)]
        != write_path.name[: -len(write_suffix)]
    ):
        raise ValueError("trace files do not share one capture name")


def parse_fields(line: str, prefix: str, line_number: int) -> dict[str, str]:
    if not line.startswith(prefix + " "):
        raise ValueError(f"expected {prefix} at line {line_number}")
    fields = dict(FIELDS.findall(line[len(prefix) + 1 :]))
    if not fields:
        raise ValueError(f"missing fields at line {line_number}")
    return fields


def authenticate_raw(raw_path: Path) -> bytes:
    raw = raw_path.read_bytes()
    if len(raw) != RAW_SIZE:
        raise ValueError("JP Track 02 raw BIN has the wrong size")
    if hashlib.md5(raw).hexdigest() != RAW_MD5:
        raise ValueError("JP Track 02 raw BIN does not match the authenticated MD5")
    if hashlib.sha256(raw).hexdigest() != RAW_SHA256:
        raise ValueError("JP Track 02 raw BIN does not match the authenticated SHA-256")

    projection = hashlib.md5()
    first = RAW_SECTOR_PREFIX * RAW_SECTOR_BYTES
    for sector in range(ISO_SECTORS):
        start = first + sector * RAW_SECTOR_BYTES + RAW_USER_OFFSET
        projection.update(raw[start : start + ISO_SECTOR_BYTES])
    if projection.hexdigest() != ISO_MD5:
        raise ValueError("raw BIN does not produce the authenticated MODE1/2048 projection")
    return raw


def parse_target_writes(
    path: Path,
    start_address: int,
    expected: bytes,
    write_event_stride: int,
    writer_pc: int,
) -> tuple[str, list[dict[str, str]]]:
    rows: list[dict[str, str]] = []
    with path.open(encoding="ascii") as stream:
        header = stream.readline().rstrip("\n")
        if not header.startswith(WRITE_HEADER + " "):
            raise ValueError("unexpected main-RAM target-write trace header")
        header_fields = dict(FIELDS.findall(header))
        capture_id = header_fields.get("capture_id", "")
        if not re.fullmatch(r"[0-9a-f]{32}", capture_id):
            raise ValueError("target-write trace has no valid capture ID")
        expected_range = (
            f"{start_address:06x}-"
            f"{start_address + len(expected) - 1:06x}"
        )
        if header_fields.get("range") != expected_range:
            raise ValueError("target-write trace range does not match the requested window")
        prior_sequence = -1
        prior_event = -1
        for line_number, line in enumerate(stream, 2):
            line = line.rstrip("\n")
            if not line:
                continue
            if line.startswith("main_ram_target_write_truncated="):
                raise ValueError("main-RAM target-write trace is truncated")
            row = parse_fields(line, "main_ram_target_write", line_number)
            sequence = int(row["sequence"])
            event = int(row["event_sequence"])
            if sequence != prior_sequence + 1 or event <= prior_event:
                raise ValueError(
                    f"target-write rows are not strictly ordered at line {line_number}"
                )
            prior_sequence, prior_event = sequence, event
            address = int(row["physical_address"], 16)
            if not start_address <= address < start_address + len(expected):
                continue
            rows.append(row)

    matches: list[list[dict[str, str]]] = []
    for index, row in enumerate(rows):
        if int(row["physical_address"], 16) != start_address:
            continue
        group = rows[index : index + len(expected)]
        if len(group) != len(expected):
            continue
        if any(
            int(item["sequence"]) != int(group[0]["sequence"]) + offset
            or int(item["physical_address"], 16) != start_address + offset
            or int(item["value"], 16) != expected[offset]
            or int(item["writer_pc"], 16) != writer_pc
            or int(item["writer_physical_pc"], 16) != 0x000A9C
            or int(item["event_sequence"])
            != int(group[0]["event_sequence"]) + write_event_stride * offset
            for offset, item in enumerate(group)
        ):
            continue
        matches.append(group)
    if len(matches) != 1:
        raise ValueError(f"expected one complete target byte window, found {len(matches)}")
    return capture_id, matches[0]


def verify_reads(
    path: Path,
    raw: bytes,
    expected: bytes,
    writes: list[dict[str, str]],
    target_start: int,
    track02_start_lba: int,
    event_delta: int,
    reader_pc: int,
) -> tuple[int, int, int]:
    wanted_events = {
        int(row["event_sequence"]) - event_delta for row in writes
    }
    found: dict[int, dict[str, str]] = {}
    with path.open(encoding="ascii") as stream:
        if stream.readline().rstrip("\n") != READ_HEADER:
            raise ValueError("unexpected CD data-port read trace header")
        previous_sequence = -1
        previous_event = -1
        for line_number, line in enumerate(stream, 2):
            line = line.rstrip("\n")
            if not line:
                continue
            if line.startswith("cd_data_port_read_truncated"):
                raise ValueError("CD data-port read trace is truncated")
            row = parse_fields(line, "cd_data_port_read", line_number)
            event = int(row["event_sequence"])
            sequence = int(row["sequence"])
            if sequence != previous_sequence + 1 or event <= previous_event:
                raise ValueError(
                    f"CD data-port rows are not strictly ordered at line {line_number}"
                )
            previous_sequence, previous_event = sequence, event
            if event not in wanted_events:
                continue
            if event in found:
                raise ValueError(f"duplicate source read at event {event}")
            found[event] = row

    expected_lba: int | None = None
    first_user_offset: int | None = None
    first_raw_offset: int | None = None
    for index, write in enumerate(writes):
        write_event = int(write["event_sequence"])
        read_event = write_event - event_delta
        read = found.get(read_event)
        if read is None:
            raise ValueError(f"missing source read at event {read_event}")
        address = target_start + index
        logical = int(write["logical_address"], 16)
        physical = int(write["physical_address"], 16)
        slot = logical >> 13
        mpr = int(write[f"mpr{slot}"], 16)
        if physical != (mpr << 13) | (logical & 0x1FFF):
            raise ValueError(f"logical/physical target mapping mismatch at byte {index}")
        if physical != address or int(write["value"], 16) != expected[index]:
            raise ValueError(f"target address or value mismatch at byte {index}")
        if (
            read.get("address") != "1808"
            or int(read.get("reader_pc", "-1"), 16) != reader_pc
            or int(read.get("reader_physical_pc", "-1"), 16) != 0x000A99
            or read.get("source_valid") != "1"
            or int(read.get("value", "-1"), 16) != expected[index]
        ):
            raise ValueError(f"source read does not match target byte {index}")
        lba = int(read["source_lba"])
        user_offset = int(read["source_user_offset"])
        raw_file_offset = int(read["track02_raw_file_offset"])
        if (
            int(read["track02_start_lba"]) != track02_start_lba
            or int(read["track02_index1_file_offset"]) != 0
            or int(read["track02_sector_bytes"]) != ISO_SECTOR_BYTES
            or raw_file_offset != (lba - track02_start_lba) * ISO_SECTOR_BYTES + user_offset
            or lba < track02_start_lba
            or not 0 <= user_offset < ISO_SECTOR_BYTES
        ):
            raise ValueError(f"unexpected Track 02 source mapping at byte {index}")
        raw_sector = RAW_SECTOR_PREFIX + (lba - track02_start_lba)
        raw_offset = raw_sector * RAW_SECTOR_BYTES + RAW_USER_OFFSET + user_offset
        if raw_offset >= len(raw) or raw[raw_offset] != expected[index]:
            raise ValueError(f"authentic raw BIN byte mismatch at byte {index}")
        if expected_lba is None:
            expected_lba = lba
            first_user_offset = user_offset
            first_raw_offset = raw_offset
        if (
            lba != expected_lba
            or user_offset != first_user_offset + index
            or raw_offset != first_raw_offset + index
        ):
            raise ValueError("source bytes do not form one ordered Track 02 range")

    if expected_lba is None or first_user_offset is None or first_raw_offset is None:
        raise ValueError("source read join produced no bytes")
    return expected_lba, first_user_offset, first_raw_offset


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw_track02", type=Path)
    parser.add_argument("cd_data_port_read_trace", type=Path)
    parser.add_argument("main_ram_target_write_trace", type=Path)
    parser.add_argument("--physical-address", type=lambda value: int(value, 0), required=True)
    parser.add_argument(
        "--bytes",
        dest="byte_text",
        required=True,
        help="expected byte window as hexadecimal",
    )
    parser.add_argument("--track02-start-lba", type=int, default=3738)
    parser.add_argument("--source-read-to-write-event-delta", type=int, default=3)
    parser.add_argument("--write-event-stride", type=int, default=6)
    parser.add_argument("--writer-pc", type=lambda value: int(value, 0), default=0xEA9C)
    parser.add_argument("--reader-pc", type=lambda value: int(value, 0), default=0xEA99)
    args = parser.parse_args()
    try:
        expected = bytes.fromhex(args.byte_text)
        if not expected:
            raise ValueError("expected byte window must not be empty")
        if args.physical_address < 0x1F0000 or args.physical_address + len(expected) > 0x200000:
            raise ValueError("target range must fit BaseRAM physical addresses $1F0000-$1FFFFF")
        if args.source_read_to_write_event_delta < 1 or args.write_event_stride < 1:
            raise ValueError(
                "source-read-to-write event delta and write event stride must be positive"
            )
        raw = authenticate_raw(args.raw_track02)
        require_capture_pair(
            args.cd_data_port_read_trace, args.main_ram_target_write_trace
        )
        occurrences = []
        search_offset = 0
        while True:
            offset = raw.find(expected, search_offset)
            if offset < 0:
                break
            occurrences.append(offset)
            search_offset = offset + 1
        if len(occurrences) != 1:
            raise ValueError(
                "expected byte window occurs once in authentic raw BIN, "
                f"found {len(occurrences)}"
            )
        capture_id, writes = parse_target_writes(
            args.main_ram_target_write_trace,
            args.physical_address,
            expected,
            args.write_event_stride,
            args.writer_pc,
        )
        lba, user_offset, raw_offset = verify_reads(
            args.cd_data_port_read_trace,
            raw,
            expected,
            writes,
            args.physical_address,
            args.track02_start_lba,
            args.source_read_to_write_event_delta,
            args.reader_pc,
        )
        if raw_offset != occurrences[0]:
            raise ValueError("dynamic source range does not equal the unique raw BIN occurrence")
    except (OSError, UnicodeError, ValueError, KeyError) as error:
        return fail(str(error))

    print(
        f"PASS: capture={capture_id} bytes={len(expected)} "
        f"source_lba={lba} source_user_offset={user_offset} "
        f"track02_raw_file_offset={raw_offset} "
        f"physical_destination={args.physical_address:06x} "
        f"writer_pc={args.writer_pc:04x}"
    )
    print(
        "LIMIT: the join proves this traced byte copy only; it does not assign "
        "buffer semantics, establish the $D365 code source, handoff, or gameplay"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
