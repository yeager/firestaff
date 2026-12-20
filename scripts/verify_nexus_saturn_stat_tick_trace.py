#!/usr/bin/env python3
"""Verify the bounded Ymir party-stat write trace against retail SH-2 code."""
import argparse
import csv
import hashlib
from pathlib import Path

HASHES = {
    "before-wram-hi.bin": "79aba0651598d678b0b32085668e78bf75a9ee4b3e32210b429fd7c1525d84c5",
    "wram-hi.bin": "088eb9cc7cd83daded76c7d7d2906c42566f526f3602fc04a6389551de13c498",
    "sh2-memory-write-trace.csv": "1385cf8c8b1968e9531130fa5e45d179e25aa413fcc5d61a4dfb1ae3ea31c53f",
    "sh2-memory-write-trace-bundle.txt": "12a5ec50849556562a8426cb58b2127270f05a687ab3f6531531d44ea2379f3d",
}
DM_HASH = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
REGISTER_HASHES = {
    "cost": "607017606dc37e4c702e1376023ad93da0b9a5849a31ffb17c9ad3627cf76764",
    "mana": "b8536a255d5c9d9d3b116b0a5f48a2e978034cb3904fd191a5f7492ff7cc9aed",
}


def checked(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"Unrecognized file: {path}")
    return data


def verify(dm_path, root):
    dm = checked(dm_path, DM_HASH)
    data = {name: checked(root / name, digest) for name, digest in HASHES.items()}
    # Stamina subtraction, mana write and the periodic caller's branch.
    instructions = {
        0x6036102: "4e154f227ffc2f428b0762e3421189007203422142216e237e01",
        0x6036124: "903900dd88318f0a64034e158b0de30033e73e3e4e212ee88928a0060009604388198b024e158b003eec",
        0x603614e: "53d233e86e334e158d0a1d32e3001d32673364f2663365ebbd6d4521a005000953d33e378b0151d31d12",
        0x603625c: "53e454e534383b438901a00163b3634352e4323ca0131e24",
        0x6036158: "1d32e3001d32673364f2",
        0x6036272: "1e24013c",
        0x6036964: "bc2064d3",
    }
    for address, expected in instructions.items():
        code = bytes.fromhex(expected)
        offset = address - 0x6010000
        if dm[offset:offset + len(code)] != code:
            raise ValueError(f"Unexpected SH-2 code at {address:#x}")
    bundle = dict(line.split("=", 1) for line in
                  data["sh2-memory-write-trace-bundle.txt"].decode().splitlines())
    for key, value in {"bundle_complete": "1", "trace_file_complete": "1",
                       "master_dropped": "0", "slave_dropped": "0",
                       "address_begin": "0x607fba0",
                       "address_end_exclusive": "0x607ff6c"}.items():
        if bundle.get(key) != value:
            raise ValueError(f"Invalid trace receipt: {key}")
    rows = list(csv.DictReader(data["sh2-memory-write-trace.csv"].decode().splitlines()))
    if len(rows) != int(bundle["trace_rows"]):
        raise ValueError("Incomplete write trace")
    before = data["before-wram-hi.bin"]
    after = data["wram-hi.bin"]
    for slot in range(4):
        base = 0x7fba0 + slot * 0x13c
        if int.from_bytes(before[base + 0x114:base + 0x116], "big") != 0xffff:
            raise ValueError(f"Unexpected source modifier in slot {slot}")
        replay = bytearray(before[base:base + 24])
        observed = []
        for row in rows:
            address = int(row["address"], 0) - 0x6000000 - base
            if not 0 <= address < 24:
                continue
            width = int(row["width"])
            if row["sh2"] != "master" or row["origin"] != "cpu" or address + width > 24:
                raise ValueError("Unexpected stat write")
            pc = int(row["instruction_pc"], 0)
            if (address, pc, width) not in ((8, 0x6036158, 4), (16, 0x6036272, 4)):
                raise ValueError(f"Unexpected stat writer: {row}")
            value = int(row["value"], 0)
            replay[address:address + width] = value.to_bytes(width, "big")
            observed.append((int(row["vdp1_frame"]), address, value))
        start = 65 if slot == 0 else 66
        expected = [(939, 8, start + 1), (1963, 8, start - 2),
                    (1963, 16, 20), (1963, 8, start), (2987, 8, start + 1)]
        if observed != expected or replay != after[base:base + 24]:
            raise ValueError(f"Stat replay mismatch for slot {slot}: {observed}")


def verify_registers(path, kind):
    rows = list(csv.DictReader(checked(path, REGISTER_HASHES[kind]).decode().splitlines()))
    if kind == "cost":
        expected = [(frame, 0x607fba0 + slot * 0x13c, cost, scaled)
                    for frame, costs in ((939, ((-1, -1),)),
                                         (1963, ((11, 3), (-2, -2))),
                                         (2987, ((-1, -1),)))
                    for slot in range(4) for cost, scaled in costs]
        observed = []
        for row in rows:
            if row["registers_available"] != "1" or int(row["pc"], 0) != 0x603614e:
                raise ValueError("Invalid stamina register snapshot")
            def signed(name):
                value = int(row[name], 0)
                return value if value < 0x80000000 else value - 0x100000000
            observed.append((int(row["vdp1_frame"]), int(row["r13"], 0),
                             signed("r5"), signed("r14")))
        if observed != expected:
            raise ValueError("Unexpected stamina cost registers")
    else:
        observed = [(int(r["vdp1_frame"]), int(r["r14"], 0), int(r["r11"], 0))
                    for r in rows if r["registers_available"] == "1"
                    and int(r["pc"], 0) == 0x603625c]
        if observed != [(1963, 0x607fba0 + slot * 0x13c, 1) for slot in range(4)]:
            raise ValueError("Unexpected mana recovery registers")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("capture", type=Path, help="directory containing the pinned trace and RAM files")
    parser.add_argument("--cost-registers", type=Path)
    parser.add_argument("--mana-registers", type=Path)
    args = parser.parse_args()
    try:
        verify(args.dm, args.capture)
        if args.cost_registers:
            verify_registers(args.cost_registers, "cost")
        if args.mana_registers:
            verify_registers(args.mana_registers, "mana")
    except (OSError, ValueError, KeyError) as error:
        parser.exit(1, f"{error}\n")
    print("PASS: four retail champion stat write sequences and final RAM")


if __name__ == "__main__":
    main()
