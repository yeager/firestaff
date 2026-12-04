#!/usr/bin/env python3
"""Verify partial authentic JP $EA9C CD-read/pointer/write event chains."""

from __future__ import annotations

import argparse
import hashlib
import re
import sys
from pathlib import Path

from verify_theron_jp_cd_data_port_trace import (
    JP_TRACK02_BIN,
    identify_trace_layout,
    verify as verify_data_port_trace,
)


READ_SUFFIX = ".cd-data-port-read"
CONSUMER_SUFFIX = ".main-ram-consumer"
WRITE_SUFFIX = ".pce-fast-main-ram-target-write"
CALLBACK_SUFFIX = ".cd-ram-target-write"
RECEIPT_SUFFIX = ".transition"
CONSUMER_HEADER = (
    "source=mednafen-pce-fast-main-ram-consumer-read "
    "event_sequence_source=TheronTraceCDSharedEventSequence"
)
WRITE_HEADER = "source=mednafen-pce-fast-main-ram-target-write-v2"
CALLBACK_HEADER = (
    "source=mednafen-pce-fast-cd-ram-target-write "
    "event_sequence_source=TheronTraceCDSharedEventSequence"
)
AUTHENTIC_SYSTEM_CARD_MD5 = "ff1a674273fe3540ccef576376407d1d"
AUTHENTIC_SYSTEM_CARD_RUNTIME_MD5 = "38179df8f4ac870017db21ebcbf53114"
EA9C_CODE_BYTES = "91faa5f8d002c6f9"
AUTHENTIC_TRACK02_SIZE = 8_102_640
AUTHENTIC_TRACK02_SHA256 = (
    "d076b2dd64476256803e84985f10c1b"
    "4460364dd064ba351c2b7bc89d70d09fb"
)
FIELDS = re.compile(r"([a-z0-9_]+)=([^ ]+)")


def fields(line: str, prefix: str, number: int) -> dict[str, str]:
    if not line.startswith(prefix + " "):
        raise ValueError(f"expected {prefix} row at line {number}")
    result = dict(FIELDS.findall(line[len(prefix) + 1 :]))
    if not result:
        raise ValueError(f"missing fields at line {number}")
    return result


def first_line(path: Path) -> str:
    with path.open(encoding="ascii") as stream:
        line = stream.readline()
    if not line:
        raise ValueError(f"empty capture artifact: {path.name}")
    return line.rstrip("\n")


def read_event_rows(
    path: Path, prefix: str, event_field: str = "event_sequence"
) -> tuple[dict[int, dict[str, str]], bool]:
    rows: dict[int, dict[str, str]] = {}
    truncated = False
    previous_event = -1
    previous_sequence = -1
    with path.open(encoding="ascii") as stream:
        next(stream, None)
        for number, line in enumerate(stream, 2):
            line = line.rstrip("\n")
            if not line:
                continue
            if "_truncated=" in line:
                truncated = True
                continue
            row = fields(line, prefix, number)
            try:
                event = int(row[event_field])
                sequence = int(row["sequence"])
            except (KeyError, ValueError) as error:
                raise ValueError(f"missing event/sequence at line {number}") from error
            if sequence != previous_sequence + 1 or event <= previous_event:
                raise ValueError(f"unordered {prefix} trace at line {number}")
            if event in rows:
                raise ValueError(f"duplicate {prefix} event {event}")
            rows[event] = row
            previous_sequence, previous_event = sequence, event
    return rows, truncated


def require_capture_pair(paths: list[Path]) -> None:
    suffixes = (
        READ_SUFFIX,
        CONSUMER_SUFFIX,
        WRITE_SUFFIX,
        CALLBACK_SUFFIX,
        RECEIPT_SUFFIX,
    )
    if len(paths) != len(suffixes):
        raise ValueError("expected one receipt and four sidecars")
    if len({path.parent.resolve() for path in paths}) != 1:
        raise ValueError("capture artifacts are not in one directory")
    stems = []
    for path, suffix in zip(paths, suffixes):
        if not path.name.endswith(suffix):
            raise ValueError(f"unexpected capture artifact name: {path.name}")
        stems.append(path.name[: -len(suffix)])
    if len(set(stems)) != 1:
        raise ValueError("capture artifact names do not share one prefix")


def parse_receipt(path: Path) -> dict[str, str]:
    result: dict[str, str] = {}
    for number, line in enumerate(path.read_text(encoding="ascii").splitlines(), 1):
        if "=" not in line:
            continue
        key, value = line.split("=", 1)
        result[key] = value
    if result.get("source") != "authentic-mednafen-transition-receipt":
        raise ValueError("unexpected transition receipt")
    if result.get("track02_source_binding") != "passed":
        raise ValueError("receipt does not bind authentic Track 02")
    if result.get("system_card_md5") != AUTHENTIC_SYSTEM_CARD_MD5 or result.get(
        "system_card_runtime_md5"
    ) != AUTHENTIC_SYSTEM_CARD_RUNTIME_MD5:
        raise ValueError("receipt does not identify the authenticated JP System Card")
    if not re.fullmatch(r"[0-9a-f]{32}", result.get("capture_id", "")):
        raise ValueError("receipt has no valid capture ID")
    return result


def verify(
    raw_track02: Path,
    read_path: Path,
    consumer_path: Path,
    write_path: Path,
    callback_path: Path,
    receipt_path: Path,
) -> tuple[list[dict[str, str]], dict[str, int | str]]:
    require_capture_pair([read_path, consumer_path, write_path, callback_path, receipt_path])
    receipt = parse_receipt(receipt_path)
    write_header = first_line(write_path)
    header_fields = dict(FIELDS.findall(write_header))
    if not write_header.startswith(WRITE_HEADER + " "):
        raise ValueError("unexpected PCE Fast target-write header")
    if header_fields.get("capture_id") != receipt["capture_id"]:
        raise ValueError("target-write trace and receipt have different capture IDs")
    if first_line(read_path) != (
        "source=mednafen-pce-fast-cd-data-port-read-with-reader-mpr-context "
        "event_sequence_source=TheronTraceCDSharedEventSequence"
    ):
        raise ValueError("CD data-port trace lacks shared reader/MPR context")
    if first_line(consumer_path) != CONSUMER_HEADER:
        raise ValueError("unexpected direct-page consumer trace header")
    if first_line(callback_path) != CALLBACK_HEADER:
        raise ValueError("unexpected CD-RAM callback trace header")

    raw_bytes = raw_track02.read_bytes()
    if (
        len(raw_bytes) != AUTHENTIC_TRACK02_SIZE
        or hashlib.sha256(raw_bytes).hexdigest() != AUTHENTIC_TRACK02_SHA256
    ):
        raise ValueError("raw Track 02 does not match the authenticated JP image")
    _, read_rows = verify_data_port_trace(read_path, raw_track02)
    consumer, consumer_truncated = read_event_rows(
        consumer_path, "main_ram_consumer_read"
    )
    writes, write_truncated = read_event_rows(write_path, "main_ram_target_write")
    callbacks, _ = read_event_rows(callback_path, "cd_ram_target_write")
    receipt_counts = {
        "cd_data_port_reads": len(read_rows),
        "main_ram_consumer_reads": len(consumer),
        "pce_fast_main_ram_target_write_rows": len(writes),
        "cd_ram_target_writes": len(callbacks),
    }
    for key, actual in receipt_counts.items():
        if receipt.get(key) != str(actual):
            raise ValueError(f"receipt {key} does not match the paired trace")
    write_digest = hashlib.sha256(write_path.read_bytes()).hexdigest()
    if receipt.get("pce_fast_main_ram_target_write_sha256") != write_digest:
        raise ValueError("target-write trace hash does not match the receipt")

    first, last = (int(value, 16) for value in header_fields["range"].split("-"))
    eligible = [
        (event, row)
        for event, row in writes.items()
        if int(row.get("writer_pc", "-1"), 16) == 0xEA9C
        and first <= int(row["physical_address"], 16) <= last
    ]
    read_by_event = {row["event_sequence"]: row for row in read_rows}
    joined: list[dict[str, str]] = []
    missing = 0
    for event, write in eligible:
        read = read_by_event.get(event - 3)
        low = consumer.get(event - 2)
        high = consumer.get(event - 1)
        callback = callbacks.get(event + 1)
        if read is None or low is None or high is None or callback is None:
            missing += 1
            continue
        try:
            logical = int(write["logical_address"], 16)
            physical = int(write["physical_address"], 16)
            pointer_low = int(low["value"], 16)
            pointer_high = int(high["value"], 16)
            pointer = (pointer_high << 8) | pointer_low
            y_index = (logical - pointer) & 0xFFFF
            slot = logical >> 13
            mapped = (int(write[f"mpr{slot}"], 16) << 13) | (logical & 0x1FFF)
            layout = identify_trace_layout(read)
            lba = read["source_lba"]
            user_offset = read["source_user_offset"]
            if layout is None:
                raise ValueError("source read has unsupported Track 02 layout")
            if layout.sector_bytes == 2048 and layout.start_lba == 3738:
                raw_offset = (
                    JP_TRACK02_BIN.index1_file_offset
                    + (lba - layout.start_lba) * JP_TRACK02_BIN.sector_bytes
                    + JP_TRACK02_BIN.file_user_data_offset
                    + user_offset
                )
            else:
                raw_offset = (
                    layout.index1_file_offset
                    + (lba - layout.start_lba) * layout.sector_bytes
                    + layout.file_user_data_offset
                    + user_offset
                )
            expected = read["value"]
            valid = (
                read["source_valid"] == 1
                and read["reader_pc"] == 0xEA99
                and read["address"] == 0x1808
                and low["logical_address"] == "20fa"
                and high["logical_address"] == "20fb"
                and low["reader_pc"] == high["reader_pc"] == "ea9c"
                and low["reader_physical_pc"]
                == high["reader_physical_pc"]
                == "000a9c"
                and int(low["physical_address"], 16)
                == ((int(write["mpr1"], 16) << 13) | 0x0fa)
                and int(high["physical_address"], 16)
                == ((int(write["mpr1"], 16) << 13) | 0x0fb)
                and low["reader_code_bytes"]
                == high["reader_code_bytes"]
                == write["writer_code_bytes"]
                and write["writer_code_bytes"] == EA9C_CODE_BYTES
                and int(low["a"], 16) == int(high["a"], 16) == expected
                and int(write["writer_physical_pc"], 16) == 0x0A9C
                and 0 <= y_index <= 0xFF
                and mapped == physical
                and expected == int(write["value"], 16)
                and int(callback["writer_pc"], 16) == 0xEA9C
                and int(callback["writer_physical_pc"], 16) == 0x0A9C
                and int(callback["a"], 16) == expected
                and expected == int(callback["value"], 16)
                and callback["physical_address"] == write["physical_address"]
                and 0 <= raw_offset < len(raw_bytes)
                and raw_bytes[raw_offset] == expected
            )
        except (KeyError, ValueError) as error:
            raise ValueError(f"malformed five-event chain ending at event {event}") from error
        if not valid:
            raise ValueError(f"five-event source/pointer/address chain mismatch at event {event}")
        joined.append(
            {
                "event_sequence": str(event),
                "source_lba": str(lba),
                "source_user_offset": str(user_offset),
                "logical_address": f"{logical:04x}",
                "physical_address": f"{physical:06x}",
                "value": f"{expected:02x}",
                "inferred_y": str(y_index),
            }
        )

    stats: dict[str, int | str] = {
        "capture_id": receipt["capture_id"],
        "eligible_ea9c_writes": len(eligible),
        "joined_rows": len(joined),
        "incomplete_rows": missing,
        "cd_read_truncated": int(
            len(read_rows)
            >= int(receipt.get("cd_data_port_read_trace_limit", "0"))
        ),
        "consumer_truncated": int(
            consumer_truncated
            or receipt.get("main_ram_consumer_truncated", "0") != "0"
        ),
        "target_write_truncated": int(write_truncated),
    }
    return joined, stats


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw_track02", type=Path)
    parser.add_argument("read_trace", type=Path)
    parser.add_argument("consumer_trace", type=Path)
    parser.add_argument("write_trace", type=Path)
    parser.add_argument("callback_trace", type=Path)
    parser.add_argument("transition_receipt", type=Path)
    args = parser.parse_args()
    try:
        joined, stats = verify(
            args.raw_track02,
            args.read_trace,
            args.consumer_trace,
            args.write_trace,
            args.callback_trace,
            args.transition_receipt,
        )
    except (OSError, UnicodeError, ValueError, KeyError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print(
        "PARTIAL: "
        f"capture_id={stats['capture_id']} "
        f"eligible_ea9c_writes={stats['eligible_ea9c_writes']} "
        f"authenticated_five_event_joins={stats['joined_rows']} "
        f"missing_sidecar_rows={stats['incomplete_rows']} "
        f"cd_read_truncated={stats['cd_read_truncated']} "
        f"consumer_truncated={stats['consumer_truncated']} "
        f"target_write_truncated={stats['target_write_truncated']}"
    )
    if joined:
        print(
            f"first_join={joined[0]['event_sequence']}:{joined[0]['physical_address']} "
            f"last_join={joined[-1]['event_sequence']}:{joined[-1]['physical_address']}"
        )
    print(
        "LIMIT: partial firmware byte-flow evidence; "
        "no complete copy, handoff, or gameplay proof"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
