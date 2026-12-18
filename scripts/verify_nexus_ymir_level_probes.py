#!/usr/bin/env python3
"""Compare the native level probes with paired Ymir SH-2 writes and returns."""

import argparse
import collections
import csv
import subprocess
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def receipt(path):
    return dict(line.split("=", 1) for line in path.read_text().splitlines() if "=" in line)


def signed(value):
    return value - (1 << 32) if value & (1 << 31) else value


def verify(directory, executable, dm, level):
    write = receipt(directory / "sh2-memory-write-trace-bundle.txt")
    read = receipt(directory / "sh2-memory-read-trace-bundle.txt")
    for bundle in (write, read):
        require(bundle.get("bundle_complete") == bundle.get("trace_file_complete") == "1"
                and bundle.get("master_dropped") == bundle.get("slave_dropped") == "0",
                "Incomplete trace")
    require(read.get("register_snapshot_file_complete") == "1"
            and int(read["instruction_pc"], 0) == 0x6019740, "Unexpected return trace")
    groups = collections.defaultdict(list)
    with (directory / "sh2-memory-write-trace.csv").open(newline="") as source:
        count = 0
        for row in csv.DictReader(source):
            count += 1
            pc = int(row["instruction_pc"], 0)
            if pc not in (0x601911c, 0x6019122, 0x6019126, 0x601912a,
                          0x601912e, 0x6019190, 0x6019248, 0x601975a, 0x601975c):
                continue
            frame = row["vdp1_frame"]
            require(row["sh2"] == "master" and row["origin"] == "cpu", "Unexpected writer")
            caller, address, value = (int(row[key], 0) for key in
                                      ("caller_return_address", "address", "value"))
            if pc == 0x601911c:
                groups[frame].append({"angle": value, "caller": caller, "base": address - 20, "words": {}, "vectors": [], "secondary": {}})
            if pc in (0x601975a, 0x601975c) and caller not in (0x6019190, 0x60191ee):
                continue
            require(frame in groups and groups[frame], "Missing call entry")
            group = groups[frame][-1]
            if pc not in (0x601975a, 0x601975c):
                require(caller == group["caller"], "Unexpected collision caller")
            if pc in (0x6019122, 0x6019126, 0x601912a, 0x601912e):
                index = (pc - 0x6019122) // 4
                require(index not in group["words"] and address == 0x60ffea0 + 4 * index,
                        "Unexpected origin store")
                group["words"][index] = value
            elif pc == 0x6019190:
                require("center" not in group, "Duplicate center status")
                group["center"] = signed(value)
            elif pc == 0x6019248:
                offset = address - group["base"] - 24
                require(offset in (0, 2, 4, 6, 8) and offset // 2 not in group["secondary"],
                        "Unexpected secondary word")
                group["secondary"][offset // 2] = value
            elif pc == 0x601975a:
                require(caller in (0x6019190, 0x60191ee), "Unexpected vector caller")
                group["vectors"].append([caller, value])
            elif pc == 0x601975c:
                require(group["vectors"] and len(group["vectors"][-1]) == 2,
                        "Unpaired vector angle")
                group["vectors"][-1].append(value)
        require(count == int(write["trace_rows"]), "Truncated write trace")
    returns = collections.defaultdict(list)
    with (directory / "sh2-memory-read-register-snapshots.csv").open(newline="") as source:
        for row in csv.DictReader(source):
            require(row["sh2"] == "master" and row["origin"] == "cpu"
                    and int(row["instruction_pc"], 0) == 0x6019740,
                    "Unexpected collision return")
            returns[row["vdp1_frame"]].append((int(row["r8"], 0), signed(int(row["r0"], 0))))
    require(sum(map(len, returns.values())) == int(read["register_snapshot_rows"])
            and set(groups) == set(returns) and groups, "Unpaired frames")
    lines = []
    for frame, calls in groups.items():
        require(len(returns[frame]) == 5 * len(calls), "Unpaired calls")
        for index, group in enumerate(calls):
            vectors = group["vectors"]
            observed = returns[frame][5 * index:5 * index + 5]
            require(set(group["words"]) == set(range(4)) and len(vectors) == 6
                    and all(len(v) == 3 for v in vectors) and vectors[0][0] == 0x6019190
                    and (vectors[0][2] & 0xffff) == group["angle"],
                    "Incomplete source call")
            require(all(v[0] == 0x60191ee and (v[2] & 0xffff) == (returned[0] & 0xffff)
                        for v, returned in zip(vectors[1:], observed)),
                    "Unpaired probe angles")
            words = " ".join(f"{group['words'][i]:08x}" for i in range(4))
            hits = " ".join(str(hit) for _, hit in observed)
            require(set(group["secondary"]) == {i for i, (_, hit) in enumerate(observed) if hit != -1},
                    "Secondary writes differ from hit mask")
            secondary = " ".join(str(group["secondary"].get(i, 0xffff)) for i in range(5))
            lines.append(f"{words} {group['angle']:x} {vectors[0][1]} {vectors[3][1]} "
                         f"{group['center']} {hits} {secondary}\n")
    subprocess.run([str(executable.resolve()), "--probe-stream", str(dm), str(level)],
                   input="".join(lines), text=True, check=True)
    return len(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("capture", "executable", "dm", "level"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(f"Verified {verify(args.capture, args.executable, args.dm, args.level)} Ymir calls")


if __name__ == "__main__":
    main()
