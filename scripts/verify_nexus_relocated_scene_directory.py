#!/usr/bin/env python3
"""Verify relocated Nexus Structure3 directory binding against retained data."""
import argparse
import collections
import ctypes as C
import hashlib
from pathlib import Path
import struct

HASHES = (
    'f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39',
    '24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a',
)
BASE = 0x6000000
ROOT = 0x6049b10
DIRECTORY = 0x60d0564


def u32(data, offset):
    return struct.unpack_from('>I', data, offset)[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('wram', 'lev00', 'library'):
        parser.add_argument('--' + name, type=Path, required=True)
    args = parser.parse_args()
    ram, dgn = args.wram.read_bytes(), args.lev00.read_bytes()
    for data, digest in zip((ram, dgn), HASHES):
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError('Unexpected capture or retail source hash')
    off = struct.unpack_from('>H', dgn, 0x1c)[0] * 2048
    size = struct.unpack_from('>H', dgn, 0x1e)[0] * 2048
    payload = dgn[off:off + size]
    lib = C.CDLL(str(args.library.resolve()))
    bind = lib.nexus_v1_relocated_scene_directory_bind
    bind.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32,
                     C.c_void_p, C.c_size_t, C.c_uint32, C.POINTER(C.c_uint32)]
    bind.restype = C.c_int
    pending, visited = [ROOT], set()
    counts = collections.Counter()
    entries = set()
    while pending:
        addr = pending.pop()
        if not addr:
            continue
        if addr in visited or addr % 4 or not BASE <= addr <= BASE + len(ram) - 36:
            raise ValueError('Invalid scene node')
        visited.add(addr)
        off = addr - BASE
        mesh = u32(ram, off + 24)
        pending.extend([u32(ram, off + 28), u32(ram, off + 32)])
        if not mesh:
            counts['meshless'] += 1
            continue
        index = C.c_uint32(0xffffffff)
        status = bind(ram, len(ram), BASE, DIRECTORY, payload, len(payload), mesh, C.byref(index))
        if status == 2:
            counts['bound'] += 1
            entries.add(index.value)
            if mesh != DIRECTORY + u32(payload, 4 + 4 * index.value):
                raise ValueError('Incorrect entry')
        elif status == 1 and index.value == 0xffffffff:
            counts['external'] += 1
        else:
            raise ValueError('Directory rejected')
    if counts != {'bound': 59, 'external': 2, 'meshless': 1}:
        raise ValueError(f'Unexpected node counts: {counts}')
    damaged = bytearray(ram)
    damaged[DIRECTORY - BASE + 4] ^= 1
    index = C.c_uint32(0xffffffff)
    if bind(bytes(damaged), len(damaged), BASE, DIRECTORY, payload, len(payload),
            DIRECTORY + u32(payload, 4), C.byref(index)) != 0 or index.value != 0xffffffff:
        raise ValueError('Corrupt directory was accepted')
    print(f'{len(visited)} nodes, {dict(counts)}, {len(entries)} distinct bound entries')
    damaged = bytearray(ram)
    mesh = DIRECTORY + u32(payload, 4)
    vertex = u32(damaged, mesh - BASE + 8)
    damaged[vertex - BASE] ^= 1
    if bind(bytes(damaged), len(damaged), BASE, DIRECTORY, payload, len(payload),
            mesh, C.byref(index)) != 0 or index.value != 0xffffffff:
        raise ValueError('Corrupt geometry was accepted')
    print('Corrupt directory and geometry rejected')


if __name__ == '__main__':
    main()
