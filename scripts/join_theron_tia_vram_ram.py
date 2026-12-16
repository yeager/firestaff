#!/usr/bin/env python3
"""Join shared-event TIA byte reads, RAM writes and CPU VWR commits.

Only the traced TIA instruction range is covered. A match proves a byte
transport observation, without assigning tile, map or pose meaning.
"""
import argparse
import heapq
import re
import sys
from collections import Counter
from pathlib import Path

from merge_theron_pce_fast_source_graphics_events import records
from verify_theron_tia_ram_source_trace import (
    RAM_WRITE, TIA_BYTE, TIA_HEADERS, WRITER_HEADER,
)

VWR = re.compile(
    r"vram_commit sequence=(\d+) chip=(\d+) display_counter=(\d+) "
    r"logical_pc=([0-9a-f]{4}) physical_pc=([0-9a-f]{6}) "
    r"mpr_slot=(\d+) mpr_bank=([0-9a-f]{2}) "
    r"code_mpr_banks=([0-9a-f]{16}) code_bytes=([0-9a-f]{16}) "
    r"address=([0-9a-f]{4}) value=([0-9a-f]{4}) "
    r"low=([0-9a-f]{2}) high=([0-9a-f]{2}) event_sequence=(\d+)"
)


def tia_rows(path):
    previous = -1
    with path.open(encoding="ascii") as stream:
        header = stream.readline().rstrip("\n")
        v3 = ("source=mednafen-pce-fast-theron-tia-byte-trace-v3 "
              "event_sequence_source=TheronTraceCDSharedEventSequence "
              "target_pc_range=4600-46ff,syscard-0000-read-fcbf-write-bit20")
        if header not in TIA_HEADERS and header != v3:
            raise ValueError("unexpected TIA header")
        for line in stream:
            line = line.rstrip("\n")
            if line.startswith(("tia_truncated ", "tia_zero_page_truncated ")):
                raise ValueError("TIA trace is truncated")
            if line.startswith(("tia_start ", "tia_zero_page_access ")):
                continue
            if header == v3 and line.startswith("syscard_flag_access "):
                continue
            match = TIA_BYTE.fullmatch(line)
            if not match:
                raise ValueError("malformed or truncated TIA trace")
            f = match.groups()
            event = int(f[0])
            src, slot, bank, physical = (int(f[i], 16) for i in (4, 5, 6, 7))
            dst, dslot, dbank, dphysical, value = (
                int(f[i], 16) for i in (8, 9, 10, 11, 12))
            if (event <= previous or slot != src >> 13 or dslot != dst >> 13 or
                physical != (bank << 13 | src & 0x1fff) or
                dphysical != (dbank << 13 | dst & 0x1fff)):
                raise ValueError("invalid TIA order or address mapping")
            previous = event
            yield event, "tia", (int(f[1]), int(f[2]), int(f[3], 16),
                                 physical, dphysical, value)


def ram_rows(path):
    previous = -1
    sequence = 0
    with path.open(encoding="ascii") as stream:
        if stream.readline().rstrip("\n") != WRITER_HEADER:
            raise ValueError("unexpected RAM writer header")
        for line in stream:
            if line.startswith("main_ram_target_write_truncated="):
                raise ValueError("RAM writer trace is truncated")
            match = RAM_WRITE.fullmatch(line.rstrip("\n"))
            if not match:
                raise ValueError("malformed or truncated RAM writer trace")
            f = match.groups()
            seq, event = int(f[0]), int(f[1])
            logical, physical, value = (int(f[i], 16) for i in (2, 3, 4))
            bank = int(f[8 + (logical >> 13)], 16)
            if (seq != sequence or event <= previous or
                physical != (bank << 13 | logical & 0x1fff)):
                raise ValueError("invalid RAM writer order or address mapping")
            previous, sequence = event, sequence + 1
            yield event, "ram", (physical, value)


def vwr_rows(path):
    for event, line, _ in records(path, "vram_commit"):
        match = VWR.fullmatch(line)
        if not match:
            raise ValueError("malformed VWR commit")
        f = match.groups()
        pc, physical = int(f[3], 16), int(f[4], 16)
        slot, bank = int(f[5]), int(f[6], 16)
        value, low, high = (int(f[i], 16) for i in (10, 11, 12))
        if (slot != pc >> 13 or physical != (bank << 13 | pc & 0x1fff) or
            value != low | high << 8):
            raise ValueError("invalid VWR PC mapping or word")
        yield event, "vwr", (pc, low, high)


def join(tia_path, ram_path, vwr_path):
    latest = {}
    pending = {}
    previous_tia = None
    counts = Counter()
    streams = (tia_rows(tia_path), ram_rows(ram_path), vwr_rows(vwr_path))
    previous_event = -1
    for event, kind, data in heapq.merge(*streams, key=lambda row: row[0]):
        if event <= previous_event:
            raise ValueError("duplicate or unordered shared event")
        previous_event = event
        if kind == "ram":
            address, value = data
            latest[address] = (event, value)
        elif kind == "vwr":
            counts["vwr_commits"] += 1
            pending = {event: data}
        else:
            move, row, pc, source, dest, value = data
            counts["tia_bytes"] += 1
            # The TIA observer emits its row after WrMem. The high-byte
            # VWR commit occurs inside WrMem immediately before that row.
            if dest == 0x1fe003 and event - 1 in pending and previous_tia:
                vpc, low, high = pending[event - 1]
                pe, pm, pr, ppc, ps, pd, pv = previous_tia
                if (pc == vpc and pe == event - 2 and pm == move and
                    pr + 1 == row and ppc == pc and pd == 0x1fe002 and
                    pv == low and value == high):
                    counts["tia_vwr_words"] += 1
                    for address, byte, read_event in (
                        (ps, pv, pe), (source, value, event - 1)
                    ):
                        prior = latest.get(address)
                        if prior is None:
                            counts["missing_ram_writer"] += 1
                        elif prior[1] != byte or prior[0] >= read_event:
                            counts["ram_writer_mismatch"] += 1
                        else:
                            counts["matched_ram_bytes"] += 1
            previous_tia = (event, move, row, pc, source, dest, value)
    return counts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tia", type=Path)
    parser.add_argument("ram_writes", type=Path)
    parser.add_argument("vram_commits", type=Path)
    args = parser.parse_args()
    try:
        counts = join(args.tia, args.ram_writes, args.vram_commits)
    except (OSError, UnicodeError, ValueError) as exc:
        print(f"FAIL: {exc}", file=sys.stderr)
        return 1
    for key in ("vwr_commits", "tia_bytes", "tia_vwr_words", "matched_ram_bytes",
                "missing_ram_writer", "ram_writer_mismatch"):
        print(f"{key}={counts[key]}")
    if not counts["tia_vwr_words"]:
        print("No joined TIA-to-VWR words in the retained streams.", file=sys.stderr)
        return 1
    return int(bool(counts["missing_ram_writer"] or counts["ram_writer_mismatch"]))


if __name__ == "__main__":
    raise SystemExit(main())
