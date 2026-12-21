#!/usr/bin/env python3
"""Compare saved champion word projection with retail SH-2 instructions."""
import argparse
import ctypes
import hashlib
from pathlib import Path

from verify_nexus_bkr_level_table_trace import retail_payload
from verify_nexus_bkr_position_sh2 import RAM_HASH
from verify_nexus_title_start_sh2 import BASE, CODE, DM_HASH, TitleMachine, signed


class ChampionMachine(TitleMachine):
    def plain(self, pc):
        op = self.read(pc, 2)
        n, m, d = (op >> 8) & 15, (op >> 4) & 15, op & 15
        if op >> 12 == 0 and d == 13:
            self.r[n] = signed(self.read((self.r[0] + self.r[m]) & 0xffffffff, 2), 16) & 0xffffffff
        elif op >> 8 == 0x81:
            address = self.r[m] + d * 2
            self.write(address, 2, self.r[0])
            self.stores.append((pc, address, 2, self.r[0] & 0xffff))
        else:
            super().plain(pc)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("card", type=Path)
    parser.add_argument("--native-library", type=Path, required=True)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if (hashlib.sha256(dm).hexdigest() != DM_HASH or
            hashlib.sha256(ram).hexdigest() != RAM_HASH or len(ram) != 0x100000):
        raise ValueError("Unexpected source identity")
    start, end = 0x0602ee76, 0x0602eedc
    if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
        raise ValueError("Active instructions differ from DM.BIN")
    payload = retail_payload(args.card)
    native = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_bkr_continue_project_champion_words
    ptr, size = ctypes.c_void_p, ctypes.c_size_t
    native.argtypes, native.restype = [ptr, size, ptr, size], ctypes.c_int
    for ordinal in range(2):
        saved = payload[0x11c + ordinal * 0xe0:0x11c + (ordinal + 1) * 0xe0]
        machine = ChampionMachine(bytearray(ram))
        source, target = BASE + 0x80000, BASE + 0x90000
        for i, byte in enumerate(saved):
            machine.write(source + i, 1, byte)
        initial = bytes(machine.read(target + i, 1) for i in range(0x13c))
        machine.r[14], machine.r[13] = source, target
        machine.run(start, {end})
        expected = bytes(machine.read(target + i, 1) for i in range(0x13c))
        source_buffer = ctypes.create_string_buffer(bytes(saved), len(saved))
        result = ctypes.create_string_buffer(initial, len(initial))
        if not native(source_buffer, len(saved), result, len(initial)) or result.raw != expected:
            differences = [(hex(i), hex(result.raw[i]), hex(expected[i]))
                           for i in range(len(expected)) if result.raw[i] != expected[i]]
            raise ValueError(f"Native champion word stores differ for record {ordinal}: {differences}")
    print("PASS: both retail champion word records match SH-2")


if __name__ == "__main__":
    main()
