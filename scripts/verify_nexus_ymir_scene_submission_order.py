#!/usr/bin/env python3
"""Compare SH-2 scene staging order with a Firestaff bucket-ordered queue dump.

The Ymir capture must include register reads at 0608f364 and all WRAM writes
for the same frame. The queue is produced by FIRESTAFF_NEXUS_RETAINED_QUEUE_CSV.
Game data and captures remain external to the repository.
"""
import argparse
import collections
import csv
from pathlib import Path


def receipt(path):
    return dict(line.split("=", 1) for line in path.read_text().splitlines() if "=" in line)


def rows(path):
    with path.open(newline="") as stream:
        yield from csv.DictReader(stream)


def number(value):
    return int(value, 0)


def source_key(row):
    corners = tuple((int(row[f"x{i}"]), int(row[f"y{i}"])) for i in range(4))
    return (int(row["control"]), int(row["pmod"]), int(row["colour"]),
            int(row["source"]), int(row["size"]), corners)


def stage_key(data):
    word = lambda offset: int.from_bytes(data[offset:offset+2], "big")
    corners = tuple((word(12+4*i), word(14+4*i)) for i in range(4))
    return (word(0), word(4), word(6), word(8), word(10), corners)


def compare(dumps, queue, frame, details=False):
    for kind in ("read", "write"):
        info = receipt(dumps / f"sh2-memory-{kind}-trace-bundle.txt")
        if info.get("bundle_complete") != "1" or any(
                info.get(k) != "0" for k in ("master_dropped", "slave_dropped")):
            raise ValueError(f"Incomplete {kind} trace")
    read_info = receipt(dumps / "sh2-memory-read-trace-bundle.txt")
    if (read_info.get("instruction_pc") != "0x608f364" or
            read_info.get("register_snapshot_file_complete") != "1"):
        raise ValueError("Expected complete scene staging register snapshots")

    ram = (dumps / "wram-hi.bin").read_bytes()

    def ram_word(address):
        offset = address - 0x06000000
        if offset < 0 or offset + 4 > len(ram):
            raise ValueError("Scene context outside captured WRAM")
        return int.from_bytes(ram[offset:offset+4], "big")

    stages = []
    addresses = {}
    for row in rows(dumps / "sh2-memory-read-register-snapshots.csv"):
        if row["vdp1_frame"] != str(frame):
            continue
        if row["instruction_pc"] != "0x608f364" or row["registers_available"] != "1":
            raise ValueError("Unexpected staging snapshot")
        base = number(row["r12"])
        if base & 1:
            raise ValueError("Unaligned staging command")
        for offset in range(32):
            address = base + offset
            if (row["sh2"], address) in addresses:
                raise ValueError("Overlapping staging commands")
            addresses[row["sh2"], address] = (len(stages), offset)
        context = number(row["r4"])
        heads, commands = ram_word(context+20), ram_word(context+24)
        if base < commands or (base-commands) % 32:
            raise ValueError("Invalid scene command address")
        stages.append({"data": bytearray(32), "written": set(), "initial": [], "context": context,
                       "heads": heads, "command_index": (base-commands)//32, "bucket": None})
    if not stages:
        raise ValueError("No staging snapshots for requested frame")

    initial = ("0x608f366", "0x608f36a", "0x608f36e", "0x608f372")
    tails = {}

    for row in rows(dumps / "sh2-memory-write-trace.csv"):
        if row["vdp1_frame"] != str(frame):
            continue
        address, width = number(row["address"]), int(row["width"])
        if width not in (1, 2, 4):
            continue
        value = number(row["value"]) & ((1 << (8*width))-1)
        pc = row["instruction_pc"]
        if pc == "0x608f35e" and width == 2:
            tails[row["sh2"]] = (address, number(row["value"]))
        owner = addresses.get((row["sh2"], address))
        if owner is None:
            continue
        index, offset = owner
        if offset + width > 32:
            raise ValueError("Write crosses staging command boundary")
        stage = stages[index]
        if stage.get("complete"):
            continue
        stage["data"][offset:offset+width] = value.to_bytes(width, "big")
        stage["written"].update(range(offset, offset+width))
        if pc == "0x608f570":
            stage["complete"] = True
        if pc == initial[0]:
            tail = tails.pop(row["sh2"], None)
            if tail is None or tail[1] != stage["command_index"]:
                raise ValueError("Missing or inconsistent bucket append")
            delta = tail[0] - stage["heads"] - 2
            if delta < 0 or delta % 4:
                raise ValueError("Invalid bucket address")
            stage["bucket"] = delta // 4
        if pc in initial:
            slot = initial.index(pc)
            if width != 4 or offset != 12+4*slot or slot != len(stage["initial"]):
                raise ValueError("Unexpected initial corner store")
            stage["initial"].append(slot)

    source = collections.defaultdict(list)
    source_rows = list(rows(queue))
    if not source_rows or len({row["order"] for row in source_rows}) != len(source_rows):
        raise ValueError("Expected a nonempty queue with unique command orders")
    for row in source_rows:
        source[source_key(row)].append(row)
    matched, missing, ambiguous, incomplete = [], 0, 0, 0
    used = set()
    for index, stage in enumerate(stages):
        required = set(range(2)) | set(range(4, 28))
        if len(stage["initial"]) != 4 or stage["bucket"] is None or not required <= stage["written"]:
            incomplete += 1
            continue
        candidates = source.get(stage_key(stage["data"]), ())
        if not candidates:
            missing += 1
        elif len(candidates) != 1 or candidates[0]["order"] in used:
            ambiguous += 1
        else:
            row = candidates[0]
            used.add(row["order"])
            matched.append((index, row, stage["bucket"], stage["context"]))

    by_bucket = collections.defaultdict(list)
    bucket_deltas = collections.Counter()
    contexts = collections.OrderedDict()
    for index, row, native_bucket, context in matched:
        bucket_deltas[native_bucket - int(row["bucket"])] += 1
        by_bucket[int(row["bucket"])].append((index, int(row["order"])))
        contexts.setdefault(context, []).append((native_bucket, index, int(row["order"])))
    inversions = {}
    for bucket, entries in by_bucket.items():
        count = sum(a[1] > b[1] for i, a in enumerate(entries) for b in entries[i+1:])
        if count:
            inversions[bucket] = count
    order_details = {}
    if details:
        for bucket in inversions:
            order_details[bucket] = [
                (index, int(row["order"]), int(row["node"]), int(row["face"]), hex(context))
                for index, row, _, context in matched if int(row["bucket"]) == bucket]
    native_order = [order for _, _, order in sorted(
        entry for entries in contexts.values() for entry in entries)]
    native_inversions = sum(a > b for i, a in enumerate(native_order) for b in native_order[i+1:])
    return {"staged": len(stages), "source": len(source_rows), "matched": len(matched),
            "unmatched_staged": missing, "ambiguous": ambiguous, "incomplete": incomplete,
            "unmatched_source": len(source_rows)-len(used), "bucket_deltas": dict(bucket_deltas),
            "bucket_inversions": inversions, "native_contexts": len(contexts),
            "native_order_inversions": native_inversions,
            "order_details": order_details}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dumps", type=Path, required=True)
    parser.add_argument("--queue", type=Path, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--details", action="store_true", help="Show submissions in differing buckets")
    args = parser.parse_args()
    result = compare(args.dumps, args.queue, args.frame, args.details)
    print(result)
    return int(bool(result["ambiguous"] or result["unmatched_staged"] or
                    result["unmatched_source"] or result["bucket_inversions"] or
                    result["native_order_inversions"] or
                    any(delta != 0 for delta in result["bucket_deltas"])))


if __name__ == "__main__":
    raise SystemExit(main())
