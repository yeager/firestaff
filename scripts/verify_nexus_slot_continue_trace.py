#!/usr/bin/env python3
"""Compare native slot initialization with the authenticated Ymir Continue trace."""

import argparse
import csv
import ctypes
import hashlib
from pathlib import Path

BASE = 0x06000000
SLOT = 0x060746c0
TRACE_SHA = "965368476372bd78fb22e434aad4b36389d63b9053a43a4a5e4de91d90eb366a"
BUNDLE_SHA = "c45e62a0517f882c9853672447c85a4f1a26b4ab4bdc23e4c83f7a43f2098e48"
RAM_SHA = "a9b1ccf5524734e9fc6e095b598538853e67e0e631748f682a5dec6eec9c9fd6"
READ_SHA = "0421cc939597219d2c37395753308413028b0314a82aa438a86728ff405f413b"
READ_BUNDLE_SHA = "9ba612b1799083fc8877a3a83591ae1522a11a6485c8c28fcd5153c8b5944a1c"
REGISTERS_SHA = "af8880f6aecfd8b83918ddefeede2bc5bd8c74af1e46dc308a1641727ca01a46"
DM_SHA = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
LEVEL_SHA = "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723"


def checked(path, digest):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Unexpected SHA-256 for {path.name}")
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("dm", type=Path)
    parser.add_argument("level", type=Path)
    parser.add_argument("--native-library", type=Path, required=True)
    args = parser.parse_args()
    trace = checked(args.capture / "sh2-memory-write-trace.csv", TRACE_SHA)
    checked(args.capture / "sh2-memory-write-trace-bundle.txt", BUNDLE_SHA)
    ram = checked(args.capture / "wram-hi.bin", RAM_SHA)
    reads = checked(args.capture / "sh2-memory-read-trace.csv", READ_SHA)
    checked(args.capture / "sh2-memory-read-trace-bundle.txt", READ_BUNDLE_SHA)
    registers = checked(args.capture / "sh2-memory-read-register-snapshots.csv", REGISTERS_SHA)
    dm = checked(args.dm, DM_SHA)
    level = checked(args.level, LEVEL_SHA)
    rows = list(csv.DictReader(trace.decode().splitlines()))
    read_rows = list(csv.DictReader(reads.decode().splitlines()))
    register_rows = list(csv.DictReader(registers.decode().splitlines()))
    if len(read_rows) != len(register_rows):
        raise ValueError("Read and register row counts differ")
    sources = []
    for read, reg in zip(read_rows, register_rows):
        if (read["sh2"] != "master" or read["origin"] != "cpu" or
                int(read["instruction_pc"], 0) != 0x06018968 or
                int(read["vdp1_frame"]) != 409 or int(reg["registers_available"]) != 1):
            raise ValueError("Unexpected source read")
        if int(reg["r14"], 0) == SLOT:
            address = int(read["address"], 0)
            if address != int(reg["r2"], 0) or address != int(reg["r5"], 0):
                raise ValueError("Position source register mismatch")
            sources.append(address)
    if len(sources) != 1 or not BASE <= sources[0] <= BASE + len(ram) - 20:
        raise ValueError("Missing or invalid slot source")
    writes = {}
    for row in rows:
        pc = int(row["instruction_pc"], 0)
        if int(row["vdp1_frame"]) == 409 and row["origin"] == "cpu":
            writes[pc] = (int(row["address"], 0), int(row["width"]), int(row["value"], 0))
    lib = ctypes.CDLL(str(args.native_library.resolve()))
    ptr, size, u32, integer = ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_int
    prepare = lib.nexus_v1_title_zero_slot_prepare
    prepare.argtypes = [ptr, size, ptr, size, integer, u32, ctypes.POINTER(u32)]
    copy = lib.nexus_v1_title_slot_copy_position
    copy.argtypes = [ptr, size, ptr, size, integer, u32, u32]
    finish = lib.nexus_v1_title_slot_finish_zero
    finish.argtypes = [ptr, size, ptr, size, integer, u32]
    height = lib.nexus_v1_grid_placement_height
    height.argtypes = [ptr, size, ptr, size, ctypes.POINTER(ctypes.c_int32)]
    for fn in (prepare, copy, finish, height):
        fn.restype = integer
    source = ctypes.create_string_buffer(dm)
    level_buffer = ctypes.create_string_buffer(level)
    memory = ctypes.create_string_buffer(ram, len(ram))
    offset = SLOT - BASE
    scratch = sources[0] - BASE

    def compare(pcs):
        for pc in pcs:
            address, width, value = writes[pc]
            start = address - BASE
            if not offset <= start <= offset + 64 - width:
                raise ValueError(f"Unexpected store address at {pc:x}")
            if int.from_bytes(memory.raw[start:start+width], "big") != value:
                raise ValueError(f"Native store differs at {pc:x}")

    angle = writes[0x06018952][2]
    slot = u32()
    if not prepare(source, len(dm), memory, len(ram), 1, angle, ctypes.byref(slot)) or slot.value != SLOT:
        raise ValueError("Native allocation failed")
    compare((0x06018944, 0x06018948, 0x0601894a, 0x0601894c, 0x0601894e,
             0x06018952, 0x06018956, 0x06018958, 0x0601895a, 0x0601895c))
    position = bytearray()
    for pc in range(0x0601896a, 0x0601897c, 4):
        address, width, value = writes[pc]
        if address != SLOT + 40 + len(position) or width != 4:
            raise ValueError("Unexpected position store")
        position.extend(value.to_bytes(4, "big"))
    ctypes.memmove(ctypes.addressof(memory) + scratch, bytes(position), 20)
    if not copy(source, len(dm), memory, len(ram), 1, SLOT, sources[0]):
        raise ValueError("Native position copy failed")
    compare(range(0x0601896a, 0x0601897c, 4))
    result = ctypes.c_int32()
    if not height(level_buffer, len(level), ctypes.byref(memory, offset + 40), 16, ctypes.byref(result)):
        raise ValueError("Native terrain height failed")
    address, width, value = writes[0x0601acbc]
    if address != SLOT + 56 or width != 4 or (result.value & 0xffffffff) != value:
        raise ValueError("Terrain height differs from Ymir")
    ctypes.memmove(ctypes.addressof(memory) + offset + 56, value.to_bytes(4, "big"), 4)
    if not finish(source, len(dm), memory, len(ram), 1, SLOT):
        raise ValueError("Native completion failed")
    compare((0x06018984, 0x06018986, 0x06018988, 0x0601898a, 0x06018990,
             0x060189c0, 0x060189c4, 0x060189c6, 0x060189ca))
    print("PASS: native slot stores and terrain height match Ymir frame 409")


if __name__ == "__main__":
    main()
