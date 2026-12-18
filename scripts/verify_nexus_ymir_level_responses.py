#!/usr/bin/env python3
"""Compare complete native level collision responses with paired Ymir traces."""

import argparse
import collections
import csv
import subprocess
from pathlib import Path

from verify_nexus_ymir_level_probes import receipt, require, signed


def verify(directory, executable, dm, level):
    write = receipt(directory / "sh2-memory-write-trace-bundle.txt")
    read = receipt(directory / "sh2-memory-read-trace-bundle.txt")
    for bundle in (write, read):
        require(bundle.get("bundle_complete") == bundle.get("trace_file_complete") == "1"
                and bundle.get("master_dropped") == bundle.get("slave_dropped") == "0",
                "Incomplete trace")
    require(read.get("register_snapshot_file_complete") == "1"
            and int(read["instruction_pc"], 0) == 0x6019442, "Unexpected response trace")
    memory = {}
    groups = collections.defaultdict(list)

    def word(address):
        if address not in memory or address + 1 not in memory:
            return None
        return (memory[address] << 8) | memory[address + 1]

    with (directory / "sh2-memory-write-trace.csv").open(newline="") as source:
        count = 0
        for row in csv.DictReader(source):
            count += 1
            pc, address, width, value = (int(row[key], 0) for key in
                                         ("instruction_pc", "address", "width", "value"))
            frame = row["vdp1_frame"]
            if pc == 0x601911c:
                groups[frame].append({"angle": value, "base": address - 20,
                                      "origin": {}, "vectors": [], "hits": [-1] * 5})
            if pc in (0x6019122, 0x6019126, 0x601912a, 0x601912e, 0x6019190,
                      0x6019242, 0x6019278, 0x601975a, 0x601975c):
                caller = int(row["caller_return_address"], 0)
                if pc not in (0x601975a, 0x601975c) or caller in (0x6019190, 0x60191ee):
                    require(groups[frame], "Missing source call")
                    group = groups[frame][-1]
                    base = group["base"]
                    if pc in (0x6019122, 0x6019126, 0x601912a, 0x601912e):
                        index = (pc - 0x6019122) // 4
                        require(address == 0x60ffea0 + index * 4 and index not in group["origin"],
                                "Unexpected origin store")
                        group["origin"][index] = value
                    elif pc == 0x6019190:
                        group["status"] = signed(value)
                    elif pc == 0x6019242:
                        index, remainder = divmod(address - base - 36, 2)
                        require(not remainder and 0 <= index < 5 and group["hits"][index] == -1,
                                "Unexpected hit store")
                        group["hits"][index] = value
                    elif pc == 0x6019278:
                        require("secondary" not in group, "Duplicate dispatch")
                        group["secondary"] = [word(base + 24 + 2 * i) for i in range(5)]
                        group["scratch"] = word(base + 34)
                    elif pc == 0x601975a:
                        group["vectors"].append([caller, value])
                    elif pc == 0x601975c:
                        require(group["vectors"] and len(group["vectors"][-1]) == 2,
                                "Unpaired vector angle")
                        group["vectors"][-1].append(value)
            if row["sh2"] == "master" and row["origin"] == "cpu":
                for i, byte in enumerate(value.to_bytes(width, "big")):
                    if 0x60ffe40 <= address + i < 0x60ffed8:
                        memory[address + i] = byte
        require(count == int(write["trace_rows"]), "Truncated write trace")
    returns = collections.defaultdict(list)
    with (directory / "sh2-memory-read-register-snapshots.csv").open(newline="") as source:
        for row in csv.DictReader(source):
            require(row["sh2"] == "master" and row["origin"] == "cpu"
                    and int(row["instruction_pc"], 0) == 0x6019442, "Unexpected return")
            returns[row["vdp1_frame"]].append((int(row["r12"], 0), int(row["r0"], 0)))
    require(groups and set(groups) == set(returns)
            and sum(map(len, returns.values())) == int(read["register_snapshot_rows"]),
            "Unpaired responses")
    lines = []
    for frame, calls in groups.items():
        require(len(calls) == len(returns[frame]), "Unpaired calls")
        for group, (mask, response) in zip(calls, returns[frame]):
            vectors = group["vectors"]
            require(set(group["origin"]) == set(range(4)) and len(vectors) == 6
                    and all(len(v) == 3 for v in vectors) and vectors[0][0] == 0x6019190
                    and all(v[0] == 0x60191ee for v in vectors[1:])
                    and (vectors[0][2] & 0xffff) == group["angle"], "Incomplete call")
            require(mask == sum(1 << i for i, hit in enumerate(group["hits"]) if hit != -1),
                    "Hit mask differs")
            used = ([1, 2, 3] if mask not in (0, 1, 2, 3, 8, 16, 24)
                    else [0, 1] if mask == 3 else [3, 4] if mask == 24
                    else [4] if mask == 16 else [0] if mask == 1
                    else [1] if mask == 2 else [])
            secondary = group.get("secondary", [None] * 5)
            scratch = group.get("scratch")
            require(all(secondary[i] is not None for i in used)
                    and (mask != 8 or scratch is not None), "Unobserved source scratch")
            words = " ".join(f"{group['origin'][i]:08x}" for i in range(4))
            retained = " ".join(f"{v if v is not None else 0xffff:x}" for v in secondary)
            lines.append(f"{words} {group['angle']:x} {vectors[0][1]} {vectors[3][1]} "
                         f"{retained} {scratch or 0:x} {response:x}\n")
    subprocess.run([str(executable.resolve()), "--response-stream", str(dm), str(level)],
                   input="".join(lines), text=True, check=True)
    return len(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("capture", "executable", "dm", "level"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(f"Verified {verify(args.capture, args.executable, args.dm, args.level)} Ymir responses")


if __name__ == "__main__":
    main()
