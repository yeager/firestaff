#!/usr/bin/env python3
"""Join the retained Nexus menu SH-2 face reads to grid and retail rows."""
import argparse
import collections
import csv
import hashlib
from pathlib import Path


PINS = {
    "wram-hi.bin": "1dc5fa9c227ea42d8668e4bb58e5c0a1be2ccfe9be688df8cb72f255de13db3a",
    "sh2-memory-read-trace.csv": "7f4a157ade97d6760f8f18e6539cf40eae7555dd6acb9b0aa2c8fb3f483d45c5",
    "sh2-memory-read-register-snapshots.csv": "f33d150c296d58f976f594b9d3c3123cdc1b69961de9b4b3377dac25dc5f8b11",
    "sh2-memory-read-trace-bundle.txt": "eef672ec771e4121eca4eb1170b7cdd4ad80517d7ccc9eceede6634677b8d76d",
    "vdp1-capture-bundle.txt": "4f9b017e8ef9002b6696b324d65e0326f140577d37f96051dd2c2e09e5582482",
}
DGN_SHA = "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a"


def word(data, offset, size=2):
    if offset < 0 or offset + size > len(data):
        raise ValueError(f"Read outside data at {offset:#x}")
    return int.from_bytes(data[offset:offset + size], "big")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dumps", type=Path)
    parser.add_argument("lev00", type=Path)
    args = parser.parse_args()
    for path, digest in [(args.dumps / n, h) for n, h in PINS.items()] + [(args.lev00, DGN_SHA)]:
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError(f"Unexpected SHA-256: {path}")
    ram = (args.dumps / "wram-hi.bin").read_bytes()
    dgn = args.lev00.read_bytes()
    if len(ram) != 0x100000:
        raise ValueError("Invalid high work RAM size")
    base = word(dgn, 0x1C) * 2048
    size = word(dgn, 0x1E) * 2048
    if not base or base + size > len(dgn):
        raise ValueError("Invalid Structure3 envelope")
    count = word(dgn, base, 4)
    if not 0 < count <= 4096 or 4 + 4 * count > size:
        raise ValueError("Invalid Structure3 directory")
    ranges = []
    for entry in range(count):
        header = base + word(dgn, base + 4 + 4 * entry, 4)
        if not base <= header <= base + size - 40:
            raise ValueError("Invalid Structure3 entry")
        n = word(dgn, header + 6)
        start = base + word(dgn, header + 16, 4)
        if not base <= start <= start + 12 * n <= base + size:
            raise ValueError("Invalid Structure3 face span")
        ranges.append((start, start + 12 * n, entry))
    with (args.dumps / "sh2-memory-read-trace.csv").open(newline="") as stream:
        reads = list(csv.DictReader(stream))
    with (args.dumps / "sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
        registers = list(csv.DictReader(stream))
    if len(reads) != 324 or len(registers) != len(reads):
        raise ValueError("Incomplete read/register trace")
    retail, grid, offsets = [], [], None
    for i, (read, reg) in enumerate(zip(reads, registers)):
        if (reg["read_row"] != str(i if reg["sh2"] == "master" else
                                   i - 183) or
                read["sh2"] != reg["sh2"] or read["vdp1_frame"] != "8050" or
                reg["vdp1_frame"] != "8050" or read["origin"] != "cpu" or
                reg["registers_available"] != "1" or
                int(read["instruction_pc"], 0) != 0x0608F0C2 or
                read["instruction_pc"] != reg["instruction_pc"] or
                read["address"] != reg["address"] or
                read["width"] != "4" or reg["width"] != "4"):
            raise ValueError(f"Invalid trace join at row {i}")
        index_offset = int(reg["r0"], 0)
        ptr = int(reg["r7"], 0) - 0x06000000 - 2
        if (index_offset & 3 or int(reg["r3"], 0) + index_offset != int(read["address"], 0)
                or word(ram, ptr) != index_offset // 4):
            raise ValueError(f"Face index mismatch at row {i}")
        if 0x6EE48 <= ptr < 0x6EE48 + 121 * 12 and (ptr - 0x6EE48) % 12 == 0:
            grid.append((reg["sh2"], ptr))
            continue
        needle = ram[ptr:ptr + 10]
        hits, start = set(), 0
        while (match := dgn.find(needle, start)) >= 0:
            hits.add(ptr - match)
            start = match + 1
        offsets = hits if offsets is None else offsets & hits
        retail.append((reg["sh2"], ptr, needle))
    if len(grid) != 59 or len(retail) != 265 or offsets is None or len(offsets) != 1:
        raise ValueError("Unexpected grid/retail mapping")
    offset = offsets.pop()
    entries = collections.Counter()
    for cpu, ptr, needle in retail:
        source = ptr - offset
        matches = [(entry, (source - start) // 12) for start, end, entry in ranges
                   if start <= source < end and (source - start) % 12 == 0]
        if len(matches) != 1 or dgn[source:source + 10] != needle:
            raise ValueError(f"Unresolved Structure3 row at {ptr:#x}")
        entries[cpu, matches[0][0]] += 1
    print(f"face_index_reads={len(reads)} grid_rows={len(grid)} retail_rows={len(retail)}")
    print(f"unique_retail_ram_offset={offset:#x} retail_face_prefix_matches={len(retail)}")
    print(f"distinct_structure3_entries={len({entry for _, entry in entries})}")
    print("cpu_rows=" + ",".join(f"{cpu}:{n}" for cpu, n in
          sorted(collections.Counter(r["sh2"] for r in registers).items())))
    print("cross_cpu_order=unproven instance_ownership=unproven")


if __name__ == "__main__":
    main()
