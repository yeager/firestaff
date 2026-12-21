#!/usr/bin/env python3
"""Join retail SH-2 face command stores to the Ymir VDP1 command trace."""
import argparse
import collections
import csv
import hashlib
from pathlib import Path

HASHES = {
    'sh2-memory-write-trace.csv': 'b5f77e1bee6adbd36ee96d05c7a497d419b769a1dbb9dcafc4be03c978c137bb',
    'vdp1-command-trace.csv': '6cd2ef27a2e6b8d3e6c9c49edefb874b598aed6a750f65aa3559a93b3aa928e1',
}


def rows(root, name):
    path = root / name
    if hashlib.sha256(path.read_bytes()).hexdigest() != HASHES[name]:
        raise ValueError(f'Unexpected trace identity for {name}')
    with path.open(newline='') as stream:
        return list(csv.DictReader(stream))


def value(row, key):
    return int(row[key], 0)


def source_commands(writes):
    commands, active = [], {}
    for row in writes:
        pc, address, width = value(row, 'instruction_pc'), value(row, 'address'), int(row['width'])
        key = row['sh2'], row['vdp1_frame']
        if pc == 0x608f366:
            # 0608F366 stores the first packed corner at command offset 12.
            command = (address-12, bytearray(32), set())
            active[key] = command
            commands.append((key[1], command))
        if key not in active:
            continue
        slot, data, written = active[key]
        if 0x608f350 <= pc < 0x608f8ce and slot <= address and address+width <= slot+32:
            data[address-slot:address-slot+width] = value(row, 'value').to_bytes(width, 'big')
            written.update(range(address-slot, address-slot+width))
    return commands


def command_key(words):
    kind = words[0] & 15
    if kind not in (2, 3, 4):
        raise ValueError('Unexpected face command type')
    # Link and reserved words are changed or unused during transfer. Flat
    # polygons do not consume the texture source and size words.
    indices = (0, 2, 3, 4, 5, *range(6, 14)) if kind in (2, 3) else (0, 2, 3, *range(6, 14))
    return tuple(words[i] for i in indices)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    args = parser.parse_args()
    receipt = dict(line.split('=', 1) for line in
                   (args.capture / 'sh2-memory-write-trace-bundle.txt').read_text().splitlines())
    if receipt['bundle_complete'] != '1' or receipt['master_dropped'] != '0' or receipt['slave_dropped'] != '0':
        raise ValueError('Incomplete SH-2 write trace')
    writes = rows(args.capture, 'sh2-memory-write-trace.csv')
    if len(writes) != int(receipt['trace_rows']):
        raise ValueError('Write count differs from receipt')
    commands = source_commands(writes)
    target_rows = rows(args.capture, 'vdp1-command-trace.csv')
    sources, targets = {}, {}
    for frame in ('0', '1'):
        source, target = collections.defaultdict(list), collections.defaultdict(list)
        for f, (_, data, written) in commands:
            if f != frame:
                continue
            words = [int.from_bytes(data[i:i+2], 'big') for i in range(0, 32, 2)]
            required = set(range(0, 2)) | set(range(4, 8)) | set(range(12, 30))
            if words[0] & 15 in (2, 3):
                required.update(range(8, 12))
            if not required <= written:
                raise ValueError('Incomplete source command stores')
            source[command_key(words)].append(words[14])
        for row in target_rows:
            if row['frame'] != frame or value(row, 'word0') & 15 not in (2, 3, 4):
                continue
            words = [0 if i in (1, 15) else value(row, 'word'+str(i)) for i in range(16)]
            target[command_key(words)].append(words[14])
        sources[frame], targets[frame] = source, target
    for frame in ('0', '1'):
        for target_frame in ('0', '1'):
            source, target = sources[frame], targets[target_frame]
            expected_delta = 0 if frame != target_frame else (0x1870 if frame == '0' else -0x1870)
            counts = collections.Counter()
            for key, gourauds in source.items():
                if len(gourauds) != 1 or len(target.get(key, ())) != 1:
                    raise ValueError('Face command has no unique VDP1 match')
                kind = key[0] & 15
                delta = expected_delta if kind in (2, 3) else 0
                if (target[key][0] - gourauds[0]) & 0xffff != delta & 0xffff:
                    raise ValueError('Gouraud address difference changed')
                counts[kind] += 1
            if counts != {2: 132, 4: 28}:
                raise ValueError(f'Unexpected face counts for frame {frame}: {counts}')
            print('SH-2 frame', frame, 'VDP1 frame', target_frame, 'matched', dict(counts),
                  'texture Gouraud difference', hex(expected_delta))


if __name__ == '__main__':
    main()
