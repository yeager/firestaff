#!/usr/bin/env python3
"""Verify same-run JP map-reader scratch write/read ordering in a trace."""

from __future__ import annotations

import argparse
import hashlib
import re
from collections import Counter, defaultdict
from pathlib import Path
from typing import Dict, List, Tuple, Union


ROW_PREFIXES = ("map_reader_scratch_write ", "map_reader_scratch_read ")
HEX_FIELDS = (
    "logical_address", "physical_address", "value",
    "pc", "pc_mpr", "physical_pc", "mpr0", "mpr1", "mpr2", "mpr3",
    "mpr4", "mpr5", "mpr6", "mpr7",
)


Row = Dict[str, Union[int, str]]


def parse_trace(path: Path) -> Tuple[str, str, List[Row], List[int]]:
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    lines = path.read_text(encoding="ascii").splitlines()
    if not lines or not lines[0].startswith("source="):
        raise ValueError("trace header is missing")
    header = dict(re.findall(r"([a-z0-9_]+)=([^ ]+)", lines[0]))
    source = header.get("source", "")
    sequence_source = header.get("event_sequence_source", "")
    if not source.startswith("mednafen-pce-fast-theron-movement-context-"):
        raise ValueError("trace is not a Theron PCE Fast movement-context trace")
    if sequence_source != "TheronTraceCDSharedEventSequence":
        raise ValueError("trace does not use the shared CD event sequence")

    rows: List[Row] = []
    event_sequences: List[int] = []
    for line in lines[1:]:
        common_fields = dict(re.findall(r"([a-z0-9_]+)=([0-9a-fA-F]+)", line))
        if "event_sequence" in common_fields:
            # TheronTraceCDSharedEventSequence is printed with %u in the
            # instrumenter. Treating it as hexadecimal distorts deltas when
            # its decimal digit count changes (for example 999 -> 1000).
            event_sequences.append(int(common_fields["event_sequence"], 10))
        prefix = next((p for p in ROW_PREFIXES if line.startswith(p)), None)
        if prefix is None:
            if "map_reader_scratch_truncated" in line:
                raise ValueError("scratch trace is truncated")
            continue
        fields = dict(re.findall(r"([a-z0-9_]+)=([0-9a-fA-F]+)", line))
        kind = prefix.split()[0]
        required = ("event_sequence", "logical_address", "physical_address",
                    "value", "pc", "pc_mpr", "physical_pc", *HEX_FIELDS[6:])
        missing = [key for key in required if key not in fields]
        if missing:
            raise ValueError(f"missing fields {missing}: {line[:160]}")
        row: Row = {"kind": kind}
        for key in HEX_FIELDS:
            row[key] = int(fields[key], 16)
        row["event_sequence"] = int(fields["event_sequence"], 10)
        rows.append(row)
    return digest, source, rows, event_sequences


def verify(rows: List[Row], event_sequences: List[int]):
    writes: Dict[int, List[Row]] = defaultdict(list)
    for row in rows:
        if row["kind"] == "map_reader_scratch_write":
            address = int(row["logical_address"])
            if not 0xAEC0 <= address <= 0xAEC2:
                raise ValueError(f"scratch write outside observed range: {address:#x}")
            writes[address].append(row)

    consumers: Counter = Counter()
    deltas: Dict[int, List[int]] = defaultdict(list)
    intervening_events: Dict[int, List[int]] = defaultdict(list)
    for row in rows:
        if row["kind"] != "map_reader_scratch_read":
            continue
        address = int(row["logical_address"])
        if not 0xAEC0 <= address <= 0xAEC2:
            raise ValueError(f"scratch read outside observed range: {address:#x}")
        preceding = [w for w in writes[address]
                     if int(w["event_sequence"]) < int(row["event_sequence"])]
        if not preceding:
            raise ValueError(f"read at event {row['event_sequence']} has no preceding write")
        latest = max(preceding, key=lambda w: int(w["event_sequence"]))
        if (int(latest["value"]) != int(row["value"]) or
                int(latest["physical_address"]) != int(row["physical_address"])):
            raise ValueError(f"read at event {row['event_sequence']} differs from latest write")
        if int(row["event_sequence"]) <= int(latest["event_sequence"]):
            raise ValueError("shared event sequence is not strictly increasing")
        consumers[(address, int(row["pc"]), int(row["pc_mpr"]),
                   int(row["physical_pc"]))] += 1
        deltas[address].append(int(row["event_sequence"]) -
                               int(latest["event_sequence"]))
        intervening_events[address].append(sum(
            int(latest["event_sequence"]) < event < int(row["event_sequence"])
            for event in event_sequences
        ))
    return consumers, deltas, intervening_events


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path, help="read-only PCE Fast trace")
    args = parser.parse_args()
    try:
        digest, source, rows, event_sequences = parse_trace(args.trace)
        consumers, deltas, intervening_events = verify(rows, event_sequences)
    except (OSError, UnicodeError, ValueError) as exc:
        parser.error(str(exc))
    writes = sum(row["kind"] == "map_reader_scratch_write" for row in rows)
    reads = sum(row["kind"] == "map_reader_scratch_read" for row in rows)
    if writes == 0 or reads == 0:
        parser.error("trace contains no complete scratch write/read observations")
    print(f"source={source}")
    print(f"trace_sha256={digest}")
    print(f"writes={writes} reads={reads} matched_reads={sum(consumers.values())}")
    for (address, pc, pc_mpr, physical_pc), count in sorted(consumers.items()):
        samples = deltas[address]
        print(f"address=${address:04X} consumer_pc=${pc:04X} pc_mpr=${pc_mpr:02X} "
              f"physical_pc=${physical_pc:06X} reads={count} "
              f"event_sequence_delta_min={min(samples)} "
              f"event_sequence_delta_max={max(samples)} "
              f"intervening_trace_events_min={min(intervening_events[address])} "
              f"intervening_trace_events_max={max(intervening_events[address])}")
    print("result=PASS; byte-flow ordering only; no gameplay semantics assigned")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
