#!/usr/bin/env python3
"""Compare packet order with the retail two-worker bucket linker."""
import argparse
import ctypes
import hashlib
import random
from pathlib import Path

from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, signed
from verify_nexus_title_render_context_sh2 import ContextMachine

RAM_HASH = "3ee642a910e59cee979fa3c039ae5f8352fd9db9a45e165f15cf4ec321859100"


class Links(ctypes.Structure):
    _fields_ = [("last_packet", ctypes.c_uint32), ("first_link", ctypes.c_uint32),
                ("count", ctypes.c_size_t)]


class LinkMachine(ContextMachine):
    def plain(self, pc):
        op = self.read(pc, 2)
        n, m = (op >> 8) & 15, (op >> 4) & 15
        if op & 0xf00f == 0x3000:
            self.t = self.r[n] == self.r[m]
        elif op & 0xf00f == 0x3002:
            self.t = self.r[n] >= self.r[m]
        elif op & 0xf00f == 0x600f:
            self.r[n] = signed(self.r[m] & 0xffff, 16) & 0xffffffff
        elif op & 0xff00 == 0x8800:
            self.t = self.r[0] == (signed(op & 255, 8) & 0xffffffff)
        else:
            super().plain(pc)


def fixture(ram, chains):
    seed = bytearray(ram)
    def put(address, value, width):
        offset = address - BASE
        seed[offset:offset+width] = value.to_bytes(width, "big")
    pools = (0x060a0000, 0x060a1000)
    tables = (0x060a2000, 0x060a2100)
    counts = tuple(sum(len(pair[w]) for pair in chains) for w in range(2))
    for address, value in ((0x060951bc, len(chains)), (0x060951c0, 5),
                           (0x060951d8, pools[0]), (0x060951e4, pools[1]),
                           (0x060951d4, tables[0]), (0x060951e0, tables[1]),
                           (0x060951dc, counts[0]), (0x060951e8, counts[1])):
        put(address, value, 4)
    put(0x060951d0, 0x100, 2)
    for bucket, pair in enumerate(chains):
        for worker, indices in enumerate(pair):
            entry = tables[worker] + bucket * 4
            put(entry, indices[0] if indices else 0xffff, 2)
            put(entry + 2, indices[-1] if indices else 0xffff, 2)
            for i, index in enumerate(indices):
                put(pools[worker] + index * 32 + 2,
                    indices[i+1] if i+1 < len(indices) else 0xffff, 2)
    return seed, pools, tables, counts


def verify(native, ram, chains, command_count=5, link_word=0x100):
    seed, pools, tables, counts = fixture(ram, chains)
    seed[0x951c0:0x951c4] = command_count.to_bytes(4, "big")
    seed[0x951d0:0x951d2] = link_word.to_bytes(2, "big")
    machine = LinkMachine(seed)
    machine.r[4:8] = [len(chains), tables[0], tables[1], 0x060ff100]
    machine.r[15] = 0x060ff000
    machine.run(0x0608d678, {0x0608d822})
    signed_word = link_word if link_word < 0x8000 else link_word - 0x10000
    link_base = (signed_word + command_count * 4) & 0xffffffff
    link = machine.r[0]
    expected = []
    for _ in range(sum(counts)):
        delta = (link - link_base) & 0xffff
        if delta % 4:
            raise ValueError("Invalid retail command link")
        index = delta // 4
        worker = int(index >= counts[0])
        if worker:
            index -= counts[0]
        if index >= counts[worker]:
            raise ValueError("Retail link exceeds packet pool")
        address = pools[worker] + index * 32
        if address in expected:
            raise ValueError("Retail link cycle")
        expected.append(address)
        link = machine.read(address + 2, 2)
    native.nexus_v1_scene_bucket_sequence.argtypes = [
        ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.POINTER(ctypes.c_uint32),
        ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
    fn = native.nexus_v1_scene_bucket_sequence
    image = ctypes.create_string_buffer(bytes(seed), len(seed))
    count = ctypes.c_size_t()
    if not fn(image, len(seed), 1, None, 0, ctypes.byref(count)) or count.value != len(expected):
        raise ValueError("Packet count differs")
    output = (ctypes.c_uint32 * count.value)()
    if not fn(image, len(seed), 1, output, len(output), ctypes.byref(count)) or list(output) != expected:
        raise ValueError("Packet order differs from retail linker")
    if image.raw != seed:
        raise ValueError("Read-only sequence changed RAM")
    apply = native.nexus_v1_scene_bucket_link
    apply.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.POINTER(Links)]
    result = Links()
    if not apply(image, len(seed), 1, ctypes.byref(result)):
        raise ValueError("Native linker rejected valid buckets")
    if (result.first_link != machine.r[0] or result.last_packet != machine.read(0x060ff100, 4)
            or result.count != len(expected)):
        raise ValueError("Linker result differs from retail SH-2")
    reference = bytearray(seed)
    for address, value in machine.mem.items():
        # Stack and the caller's last-packet output are not scene storage.
        if not (0x060fef00 <= address < 0x060ff104):
            reference[address - BASE] = value
    if image.raw != reference:
        differences = [hex(BASE + i) for i, (a, b) in enumerate(zip(image.raw, reference)) if a != b]
        raise ValueError(f"Linked RAM differs from retail SH-2 at {differences[:12]}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH or hashlib.sha256(ram).hexdigest() != RAM_HASH:
        raise ValueError("Input identity mismatch")
    if ram[0x8d678:0x8d830] != dm[0x7d678:0x7d830]:
        raise ValueError("Retail linker code differs")
    native = ctypes.CDLL(str(args.library.resolve()))
    # Controlled index chains exercise ordering and ties against retail code.
    for chains in (
        [([2, 0], [1]), ([4], [4, 0]), ([], []), ([1, 5, 3], [3, 2])],
        [([], [0, 1]), ([0], []), ([1, 2], [2]), ([], [])],
    ):
        verify(native, ram, chains)
        verify(native, ram, chains, 0x06054644, 0)
        verify(native, ram, chains, 0x06054644, 0x8000)
    rng = random.Random(678)
    for _ in range(24):
        buckets = [[[], []] for _ in range(rng.randrange(2, 10))]
        for worker in range(2):
            for index in range(rng.randrange(1, 7)):
                buckets[rng.randrange(len(buckets))][worker].append(index)
        verify(native, ram, buckets)
    print("Packet linking matches retail SH-2 for 30 controlled bucket layouts")


if __name__ == "__main__":
    main()
