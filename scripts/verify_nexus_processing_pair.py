#!/usr/bin/env python3
"""Verify native Nexus processing-slot binding against a pinned Ymir trace."""
import argparse
import csv
import ctypes as c
import hashlib
from pathlib import Path

BASE = 0x06000000
HASHES = {
    'sh2-memory-read-register-snapshots.csv': '4037c8e7d7b70b3eb7831e91e779dcaa435b8fed8afba72915e8458438645f7c',
    'sh2-memory-read-trace-bundle.txt': 'a33311c4d57d66d6c4d313f8fd8ae225c7b412b7ad2e5b3c94a8dd4570be2031',
    'sh2-memory-write-trace.csv': 'e31145bfbee70a37d61f33937e4085bb8fed612460877542604407ed069ddac8',
    'sh2-memory-write-trace-bundle.txt': '81a35071eca7129f11e2aae3f2a370ba19080e6fee34bdae0459b0a6b47ca062',
    'wram-hi.bin': 'acf0fb7776dc6a181386b481b2dfd78a6d22562a9e3cb0a12ca5f6279603f974',
}


class Pair(c.Structure):
    _fields_ = [(name, c.c_uint32) for name in ('mesh', 'faces', 'visibility', 'vertices', 'count', 'first')]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('library', type=Path)
    args = parser.parse_args()
    for name, digest in HASHES.items():
        if hashlib.sha256((args.capture / name).read_bytes()).hexdigest() != digest:
            raise ValueError(f'Unexpected capture identity: {name}')
    for kind in ('read', 'write'):
        receipt = dict(line.split('=', 1) for line in
                       (args.capture / f'sh2-memory-{kind}-trace-bundle.txt').read_text().splitlines())
        if receipt['bundle_complete'] != '1' or receipt['master_dropped'] != '0' or receipt['slave_dropped'] != '0':
            raise ValueError('Incomplete trace')
    def rows(name):
        with (args.capture / name).open(newline='') as stream:
            return list(csv.DictReader(stream))

    def number(row, field):
        return int(row[field], 0)

    ram = bytearray((args.capture / 'wram-hi.bin').read_bytes())
    image = (c.c_uint8 * len(ram)).from_buffer(ram)
    def read(address):
        offset = address - BASE
        if offset < 0 or offset + 4 > len(ram):
            raise ValueError('Invalid captured pointer')
        return int.from_bytes(ram[offset:offset+4], 'big')

    nodes, pending = [], [0x6049b10]
    while pending:
        address = pending.pop()
        if address in nodes or len(nodes) >= 4096:
            raise ValueError('Invalid scene graph')
        nodes.append(address)
        pending.extend(p for p in (read(address + 28), read(address + 32)) if p)
    if len(nodes) != 62:
        raise ValueError('Unexpected scene graph')
    reads = rows('sh2-memory-read-register-snapshots.csv')
    writes = rows('sh2-memory-write-trace.csv')
    pcs = (0x6089f02, 0x6089f0c, 0x6089f2c, 0x6089f34, 0x6089fa2, 0x6089faa)
    bind = c.CDLL(str(args.library.resolve())).nexus_v1_scene_processing_pair_bind
    bind.argtypes = [c.c_void_p, c.c_size_t, c.c_int, c.c_uint32, c.c_uint32, c.c_uint32, c.POINTER(Pair)]
    checked = 0
    for frame in ('0', '1'):
        init = [r for r in reads if r['vdp1_frame'] == frame]
        stores = [w for w in writes if w['vdp1_frame'] == frame and number(w, 'instruction_pc') in pcs]
        if len(init) != 61 or len(stores) != 61 * len(pcs):
            raise ValueError('Unexpected initialization count')
        for i, (row, scene) in enumerate(zip(init, nodes[1:])):
            group = stores[i * len(pcs):(i + 1) * len(pcs)]
            if (number(row, 'r4') != read(scene + 24) or
                    any(w['sh2'] != 'master' or w['width'] != '4' or number(w, 'instruction_pc') != pc
                        for w, pc in zip(group, pcs))):
                raise ValueError('Unexpected initialization sequence')
            first, second = number(row, 'r12'), number(row, 'r13')
            addresses = (first, second, first+4, second+4, first+8, second+8)
            for w, address in zip(group, addresses):
                if number(w, 'address') != address:
                    raise ValueError('Unexpected slot store address')
                offset = address - BASE
                ram[offset:offset+4] = number(w, 'value').to_bytes(4, 'big')
            result = Pair()
            if not bind(image, len(ram), 1, scene, first, second, c.byref(result)) or result.mesh != number(row, 'r4'):
                raise ValueError(f'Native binding failed at frame {frame}, node {scene:#x}')
            saved = bytes(result)
            offset = second + 4 - BASE
            old = ram[offset:offset+4]
            ram[offset:offset+4] = (result.faces + 2).to_bytes(4, 'big')
            if bind(image, len(ram), 1, scene, first, second, c.byref(result)) or bytes(result) != saved:
                raise ValueError('Invalid slot changed the result')
            ram[offset:offset+4] = old
            checked += 1
    print('PASS:', checked, 'captured scene and processing-slot pairs')


if __name__ == '__main__':
    main()
