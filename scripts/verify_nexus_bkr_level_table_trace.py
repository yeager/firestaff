#!/usr/bin/env python3
"""Verify the bounded Ymir Continue trace against an original retail BKR."""

import argparse
import csv
import hashlib
from pathlib import Path

CARD_SHA = "3d60856119df55ffa4937d13b5dc7487157c7c6b131a999a2e61683316679634"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def word(data, offset):
    return int.from_bytes(data[offset:offset + 2], "big")


def retail_payload(path):
    card = path.read_bytes()
    require(len(card) == 32768 and hashlib.sha256(card).hexdigest() == CARD_SHA,
            "unexpected retail card")
    first = card.index(b"DMNEXUS__01") - 4
    size = int.from_bytes(card[first + 30:first + 34], "big")
    block, cursor, visited, references = first // 64, first + 34, 1, []
    while True:
        if cursor + 2 > (block + 1) * 64:
            block = references[visited - 1]
            visited += 1
            cursor = block * 64 + 4
            continue
        value = word(card, cursor)
        cursor += 2
        if not value:
            break
        references.append(value)
    payload = bytearray(card[cursor:(block + 1) * 64])
    index = visited - 1
    while len(payload) < size:
        block = references[index]
        index += 1
        payload.extend(card[block * 64 + 4:(block + 1) * 64])
    require(size == 20480, "unexpected payload size")
    return payload[:size]


def trace(directory):
    bundle = dict(line.split("=", 1) for line in
                  (directory / "sh2-memory-write-trace-bundle.txt").read_text().splitlines()
                  if "=" in line)
    require(bundle.get("format") == "ymir-sh2-memory-write-trace-bundle-v2" and
            bundle.get("trace_file_complete") == "1" and bundle.get("bundle_complete") == "1" and
            bundle.get("master_dropped") == "0" and bundle.get("slave_dropped") == "0",
            "incomplete trace bundle")
    with (directory / "sh2-memory-write-trace.csv").open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    require(len(rows) == int(bundle["trace_rows"]), "trace row count mismatch")
    return rows


def stores(rows, target, pc):
    return [r for r in rows if r["sh2"] == "master" and r["origin"] == "cpu" and
            int(r["caller_target"], 0) == target and int(r["instruction_pc"], 0) == pc]


def store_tuple(row):
    return tuple(int(row[key], 0) for key in ("address", "width", "value"))


def verify_returned_span(section, part, directory):
    bundle = dict(line.split("=", 1) for line in
                  (directory / "sh2-memory-read-trace-bundle.txt").read_text().splitlines()
                  if "=" in line)
    require(bundle.get("format") == "ymir-sh2-memory-read-trace-bundle-v3" and
            bundle.get("trace_file_complete") == "1" and bundle.get("bundle_complete") == "1" and
            bundle.get("master_dropped") == "0" and bundle.get("slave_dropped") == "0",
            "incomplete read trace")
    with (directory / "sh2-memory-read-trace.csv").open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    require(len(rows) == int(bundle["trace_rows"]) == 3 and part[1] == 3,
            "unexpected returned-span read count")
    for i, row in enumerate(rows):
        require(row["sh2"] == "master" and row["origin"] == "cpu" and
                int(row["instruction_pc"], 0) == 0x00200166 and
                int(row["address"], 0) == 0x0025dbbc + i * 4 and int(row["width"]) == 4,
                "returned-span read differs")
    wram = (directory / "wram-lo.bin").read_bytes()
    require(len(wram) == 0x100000 and hashlib.sha256(wram).hexdigest() ==
            "56025859f494a4dc68eb63a3815be2e0d923fc00da14247c86d7f0174ddde63d",
            "unexpected low WorkRAM snapshot")
    require(wram[0x5dbbc:0x5dbc8] == section[part[0]:part[0] + 12],
            "returned-span bytes differ")


def verify_objects(section, part, directory):
    offset, count = part
    stream = section[offset:offset + count]
    require(len(stream) == count == 0xa4 and stream[0] == 4 and stream[3] == 4 and
            stream[1] == stream[2] == 0, "unexpected object header")
    count = stream[3]
    records = stream[4:4 + count * 0x28]
    require(len(records) == count * 0x28, "truncated objects")
    rows = trace(directory)
    expected = {pc: [] for pc in (0x060313a0, 0x060313b4, 0x060313b8,
                                  0x060313c0, 0x060313c4)}
    for i in range(count):
        source = records[i * 0x28:(i + 1) * 0x28]
        base = 0x06080ce0 + i * 0x74
        for pc, field, width, value in (
                (0x060313a0, 0x0e, 2, word(source, 6)),
                (0x060313b4, 6, 1, source[2]),
                (0x060313b8, 0x6c, 2, source[3] | (0xff00 if source[3] & 0x80 else 0)),
                (0x060313c0, 0x6e, 2, source[4] | (0xff00 if source[4] & 0x80 else 0)),
                (0x060313c4, 8, 1, source[5])):
            expected[pc].append((base + field, width, value))
    for pc, values in expected.items():
        require([store_tuple(r) for r in stores(rows, 0x060312cc, pc)] == values,
                "object header stores differ")
    # These four retail objects take the 0xff skip path for all four pairs.
    pair_pcs = (0x060313f0, 0x06031400, 0x06031430, 0x06031440,
                0x06031470, 0x06031482, 0x060314b4, 0x060314c4)
    require(all(records[i * 0x28 + 8 + j * 2] == 0xff
                for i in range(count) for j in range(4)), "unexpected object pair")
    require(not any(stores(rows, 0x060312cc, pc) for pc in pair_pcs),
            "unexpected object pair store")


def verify(card, root):
    level = word(card, 0x30)
    section = card[level:level + word(card, 0x32)]
    require(len(section) == 0x148, "unexpected level section")
    parts = [(word(section, 4 + i * 4), word(section, 6 + i * 4)) for i in range(9)]
    initial = trace(root / "initial")
    offset, count = parts[0]
    require(count == 8, "unexpected initial record count")
    base = 0x060675d4
    expected = {pc: [] for pc in (0x06021964, 0x06021970, 0x0602198a,
                                  0x06021990, 0x06021998, 0x060219a6, 0x060219b4)}
    for i in range(count):
        source = section[offset + i * 4:offset + (i + 1) * 4]
        for pc, field, width, value in (
                (0x06021964, 0, 1, 0x10), (0x06021970, 1, 1, source[1] & 7),
                (0x0602198a, 6, 1, source[2]), (0x06021990, 7, 1, (i & 15) << 4),
                (0x06021998, 14, 2, source[3]), (0x060219a6, 8, 1, int(bool(source[1] & 8)))):
            expected[pc].append((base + field, width, value))
        expected[0x060219b4].extend((base + field, 1, 0) for field in range(9, 14))
    for pc, values in expected.items():
        require([store_tuple(r) for r in stores(initial, 0x06021926, pc)] == values,
                "initial scratch stores differ")
    entity = trace(root / "entity")
    pairs = section[parts[1][0]:parts[1][0] + parts[1][1] * 2]
    first = stores(entity, 0x060219e6, 0x06021a00)
    second = stores(entity, 0x060219e6, 0x06021a08)
    require(len(pairs) == 2 and len(first) == len(second) == 1, "unexpected pair count")
    require(store_tuple(first[0]) == (0x06065058, 1, pairs[0]) and
            store_tuple(second[0]) == (0x0606505a, 2, pairs[1]), "pair stores differ")
    states = section[parts[2][0]:parts[2][0] + parts[2][1]]
    writes = [r for r in entity if r["sh2"] == "master" and r["origin"] == "cpu" and
              int(r["caller_target"], 0) == 0x06021a22 and
              int(r["instruction_pc"], 0) in (0x06021a60, 0x06021a8a)]
    require(len(writes) == len(states) == 46, "unexpected entity state count")
    previous = -1
    for value, row in zip(states, writes):
        address, width, actual = store_tuple(row)
        pc = int(row["instruction_pc"], 0)
        field = 7 if pc == 0x06021a60 else 9
        offset = address - 0x06064dd4 - field
        require(offset >= 0 and offset % 20 == 0 and offset // 20 > previous and
                width == 1 and actual == value, "entity state store differs")
        previous = offset // 20
    entries = trace(root / "entries")
    states = section[parts[3][0]:parts[3][0] + parts[3][1]]
    initial = stores(entries, 0x06090ce2, 0x06090d00)
    words = stores(entries, 0x06021ac4, 0x06021b4e)
    flags = stores(entries, 0x06021ac4, 0x06021b58)
    require(len(states) == len(words) == len(flags) == 8 and len(initial) == 36,
            "unexpected level entry count")
    base = 0x060d1b44
    starts = {store_tuple(r)[0]: store_tuple(r)[2] for r in initial if store_tuple(r)[1] == 4}
    require(starts.get(base + 8 * 16, 0) >> 24 == 0xff, "missing entry terminator")
    for i, value in enumerate(states):
        start = base + i * 16
        state = value & 0xf0
        require(state != 0x60 and start in starts, "unsupported entry state")
        low = (starts[start] >> 8) & 0x0f
        require(store_tuple(words[i]) == (start + 8, 4, 0x01000000 if state == 0x10 else 0) and
                store_tuple(flags[i]) == (start + 2, 1, state | low), "level entry store differs")
    verify_returned_span(section, parts[4], root / "return")
    verify_objects(section, parts[8], root / "objects")
    print("PASS: level scratch, entity, entry and object stores and returned span match Ymir")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("card", type=Path)
    parser.add_argument("evidence", type=Path)
    args = parser.parse_args()
    try:
        verify(retail_payload(args.card), args.evidence)
    except (OSError, ValueError, KeyError, IndexError) as error:
        parser.exit(1, f"FAIL: {error}\n")


if __name__ == "__main__":
    main()
