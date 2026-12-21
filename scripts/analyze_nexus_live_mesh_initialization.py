#!/usr/bin/env python3
"""Join Nexus scene traversal to live renderer mesh initialization."""
import argparse
import collections
import csv
import hashlib
from pathlib import Path

BASE = 0x06000000
HASHES = {
    'sh2-memory-read-register-snapshots.csv': '4037c8e7d7b70b3eb7831e91e779dcaa435b8fed8afba72915e8458438645f7c',
    'sh2-memory-read-trace-bundle.txt': 'a33311c4d57d66d6c4d313f8fd8ae225c7b412b7ad2e5b3c94a8dd4570be2031',
    'sh2-memory-write-trace.csv': '456bc10e1f526bf6d3cfc1c3f758627ba2ca4d8a72c1fa26373deef90704fc0f',
    'sh2-memory-write-trace-bundle.txt': 'f1b5d4db82bb68d24a9d4f06578990584d0eda4e6ce460a26d85cf633a182db8',
    'wram-hi.bin': '1d1ea2910cc0bd5f5fce27b8bba4e10c5cf122b7ce7928eb0528cd6d11a0629b',
}


def number(row, field):
    return int(row[field], 0)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    args = parser.parse_args()
    for name, digest in HASHES.items():
        if hashlib.sha256((args.capture / name).read_bytes()).hexdigest() != digest:
            raise ValueError(f'Unexpected capture identity: {name}')
    for kind in ('read', 'write'):
        receipt = dict(line.split('=', 1) for line in
                       (args.capture / f'sh2-memory-{kind}-trace-bundle.txt').read_text().splitlines())
        if (receipt['bundle_complete'] != '1' or receipt['master_dropped'] != '0' or
                receipt['slave_dropped'] != '0'):
            raise ValueError(f'Incomplete {kind} trace')
    def rows(name):
        with (args.capture / name).open(newline='') as stream:
            return list(csv.DictReader(stream))

    reads = rows('sh2-memory-read-register-snapshots.csv')
    writes = rows('sh2-memory-write-trace.csv')
    ram = (args.capture / 'wram-hi.bin').read_bytes()

    def read(address, size):
        offset = address - BASE
        if offset < 0 or offset + size > len(ram):
            raise ValueError('Address outside high work RAM')
        return int.from_bytes(ram[offset:offset+size], 'big')

    if any(r['sh2'] != 'master' or r['registers_available'] != '1' or
           number(r, 'instruction_pc') != 0x6089ec4 or
           number(r, 'address') != number(r, 'r4') + 2 or
           number(r, 'r4') != number(r, 'r10') or
           (number(r, 'r7'), number(r, 'r12'), number(r, 'r13')) !=
           (0x60969ac, 0x6096924, 0x6096954) for r in reads):
        raise ValueError('Unexpected renderer initialization operands')
    if any(w['sh2'] != 'master' or number(w, 'instruction_pc') != 0x6089cd8 or
           number(w, 'address') != 0x6097110 or w['width'] != '4' for w in writes):
        raise ValueError('Unexpected scene traversal stores')
    previous = None
    for frame in ('0', '1'):
        init = [r for r in reads if r['vdp1_frame'] == frame]
        traversal = [w for w in writes if w['vdp1_frame'] == frame]
        if len(init) != 61 or len(traversal) != 62 or number(traversal[0], 'value') != 0x6049b10:
            raise ValueError('Unexpected scene traversal length')
        pairs = []
        for r, w in zip(init, traversal[1:]):
            scene, mesh = number(w, 'value'), number(r, 'r4')
            if read(scene + 24, 4) != mesh:
                raise ValueError('Scene mesh and renderer initialization differ')
            vertices, faces = read(mesh + 4, 2), read(mesh + 6, 2)
            for pointer, size in ((read(mesh + 8, 4), vertices * 12),
                                  (read(mesh + 16, 4), faces * 12),
                                  (read(mesh + 20, 4), faces * 12)):
                read(pointer, size)
            pairs.append((scene, mesh, vertices, faces))
        if len({p[0] for p in pairs}) != 61:
            raise ValueError('Repeated scene node')
        if previous is not None and pairs != previous:
            raise ValueError('Scene initialization differs between frames')
        previous = pairs
        print('Frame', frame, 'scene nodes', len(pairs), 'distinct meshes',
              len({p[1] for p in pairs}), 'faces across instances', sum(p[3] for p in pairs))
    if len(reads) != 122 or len(writes) != 124:
        raise ValueError('Unexpected additional trace rows')
    print('All ordered renderer mesh arguments match scene-node mesh pointers')


if __name__ == '__main__':
    main()
