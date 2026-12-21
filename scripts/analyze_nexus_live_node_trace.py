#!/usr/bin/env python3
"""Compare independently captured Nexus node-entry and face-gate reads."""
import argparse
import collections
import csv
import hashlib
from pathlib import Path

CAPTURES = {
    'node-entry-evidence': ('0x608f07c', '5bcdc0dc7037c8ceb2fff434eeda8fcf2afc032abb7ef817e291446d3e74569e'),
    'node-pointer-evidence': ('0x608f080', 'e9629e32c62a1e342e62f6197e0d5b2abc77a72d10b88f8bcf3270de5a0249b9'),
    'gate-evidence': ('0x608f0c2', '869085afd08fbabe41cef2891d029b36d3bed7d7353ba2dd44ea98792ebc372a'),
}
WRITE_HASH = 'e31145bfbee70a37d61f33937e4085bb8fed612460877542604407ed069ddac8'
NODES = {
    0x6096924: (0x6089f02, 0x6089f2c, 0x6089fa2),
    0x6096954: (0x6089f0c, 0x6089f34, 0x6089faa),
}


def read_capture(root, name):
    pc, digest = CAPTURES[name]
    path = root / name / 'sh2-memory-read-register-snapshots.csv'
    if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError(f'Unexpected trace identity for {name}')
    receipt = dict(line.split('=', 1) for line in
                   (path.parent / 'sh2-memory-read-trace-bundle.txt').read_text().splitlines())
    with path.open(newline='') as stream:
        rows = list(csv.DictReader(stream))
    if (receipt['bundle_complete'] != '1' or receipt['master_dropped'] != '0' or
            receipt['slave_dropped'] != '0' or int(receipt['register_snapshot_rows']) != len(rows) or
            any(r['instruction_pc'] != pc or r['registers_available'] != '1' for r in rows)):
        raise ValueError(f'Incomplete trace for {name}')
    return rows


def value(row, key):
    return int(row[key], 0)


def group(rows):
    result = collections.defaultdict(list)
    for row in rows:
        result[row['sh2'], row['vdp1_frame']].append(row)
    return result


def precedes(a, b):
    return a[0] < b[0] or (a[0] == b[0] and a[1] < b[1])


def gate_candidates(gate, entries):
    result = set()
    for i, entry in enumerate(entries):
        if any(value(gate, a) != value(entry, b) for a, b in
               (('r4', 'r4'), ('r6', 'r6'), ('r3', 'r7'))):
            continue
        face_delta = value(gate, 'r9') - value(entry, 'r9')
        # 0608F098 has already advanced R8 by one visibility word.
        visibility_delta = value(gate, 'r8') - 4 - value(entry, 'r8')
        if face_delta >= 0 and face_delta % 12 == 0 and visibility_delta == face_delta // 12 * 4:
            result.add((i, face_delta // 12))
    return result


def read_node_initializations(root):
    captures = ('pointer-writes', 'gate-writes')
    read_hashes = (CAPTURES['node-pointer-evidence'][1], CAPTURES['gate-evidence'][1])
    for name, read_hash in zip(captures, read_hashes):
        path = root / name / 'sh2-memory-write-trace.csv'
        if hashlib.sha256(path.read_bytes()).hexdigest() != WRITE_HASH:
            raise ValueError(f'Unexpected write trace identity for {name}')
        read_path = path.parent / 'sh2-memory-read-register-snapshots.csv'
        if hashlib.sha256(read_path.read_bytes()).hexdigest() != read_hash:
            raise ValueError(f'Paired read trace differs for {name}')
        receipt = dict(line.split('=', 1) for line in
                       (path.parent / 'sh2-memory-write-trace-bundle.txt').read_text().splitlines())
        if receipt['bundle_complete'] != '1' or receipt['master_dropped'] != '0' or receipt['slave_dropped'] != '0':
            raise ValueError(f'Incomplete write trace for {name}')
    with (root / captures[0] / 'sh2-memory-write-trace.csv').open(newline='') as stream:
        writes = list(csv.DictReader(stream))
    result = collections.defaultdict(list)
    for i, row in enumerate(writes):
        node = value(row, 'address')
        if node not in NODES or value(row, 'instruction_pc') != NODES[node][0]:
            continue
        fields = []
        for offset, pc in zip((4, 8), NODES[node][1:]):
            matches = [r for r in writes[i+1:i+16] if r['sh2'] == row['sh2'] and
                       r['vdp1_frame'] == row['vdp1_frame'] and value(r, 'address') == node+offset and
                       value(r, 'instruction_pc') == pc and r['width'] == '4']
            if not matches:
                raise ValueError('Incomplete node initialization')
            fields.append(value(matches[0], 'value'))
        result[node, row['vdp1_frame']].append((*fields, value(row, 'value')))
    return result


def entry_limits(pointer, initializations):
    limits = {}
    for key, entries in pointer.items():
        nodes = {value(r, 'r4') for r in entries}
        if len(nodes) != 1:
            raise ValueError('A CPU/frame group uses multiple nodes')
        node = nodes.pop()
        records = initializations[node, key[1]]
        if len(records) != len(entries):
            raise ValueError('Node initialization count differs')
        for entry, (face, visibility, _) in zip(entries, records):
            if (value(entry, 'r9'), value(entry, 'r8')) != (face, visibility):
                raise ValueError('Node initialization pointers differ')
        limits[key] = [count for _, _, count in records]
    return limits


def check_command_counts(root):
    with (root / 'gate-writes/sh2-memory-write-trace.csv').open(newline='') as stream:
        writes = list(csv.DictReader(stream))
    resets = {0x6096924: 0x6089a5c, 0x6096954: 0x6089a78}
    total = 0
    for node, reset_pc in resets.items():
        for frame in ('0', '1'):
            rows = [r for r in writes if value(r, 'address') == node+28 and r['vdp1_frame'] == frame]
            reset = [r for r in rows if value(r, 'instruction_pc') == reset_pc]
            increments = [r for r in rows if value(r, 'instruction_pc') == 0x608f32e]
            if len(reset) != 1 or len(rows) != len(increments)+1:
                raise ValueError('Unexpected command count stores')
            count = value(reset[0], 'value')
            for row in increments:
                count += 1
                if value(row, 'value') != count:
                    raise ValueError('Command count did not increment')
            total += len(increments)
    return total


def ordered_candidates(candidates):
    if not candidates or any(not row for row in candidates):
        raise ValueError('A gate has no candidate entry')
    forward = [candidates[0]]
    for row in candidates[1:]:
        forward.append({b for b in row if any(precedes(a, b) for a in forward[-1])})
    backward = [set() for _ in candidates]
    backward[-1] = candidates[-1]
    for i in range(len(candidates)-2, -1, -1):
        backward[i] = {a for a in candidates[i] if any(precedes(a, b) for b in backward[i+1])}
    possible = [a & b for a, b in zip(forward, backward)]
    if any(not row for row in possible):
        raise ValueError('No source-ordered correspondence')
    return collections.Counter(map(len, possible))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture_root', type=Path)
    args = parser.parse_args()
    entry, pointer, gate = (group(read_capture(args.capture_root, name)) for name in CAPTURES)
    limits = entry_limits(pointer, read_node_initializations(args.capture_root))
    commands = check_command_counts(args.capture_root)
    if entry.keys() != pointer.keys() or entry.keys() != gate.keys():
        raise ValueError('CPU/frame groups differ')
    total = collections.Counter()
    for key in sorted(entry):
        if len(entry[key]) != len(pointer[key]):
            raise ValueError('Node entry counts differ')
        for a, b in zip(entry[key], pointer[key]):
            if (value(a, 'address') != value(a, 'r4') + 8 or value(b, 'address') != value(b, 'r4') or
                    any(value(a, k) != value(b, k) for k in ('r4', 'r6', 'r7'))):
                raise ValueError('Node entry operands differ')
        candidates = [{(i, face) for i, face in gate_candidates(r, pointer[key]) if face < limits[key][i]}
                      for r in gate[key]]
        counts = ordered_candidates(candidates)
        total.update(counts)
        print(key, 'entries', len(entry[key]), 'gates', len(gate[key]), 'candidate counts', dict(sorted(counts.items())))
    print('Total candidate counts', dict(sorted(total.items())))
    print('Observed command allocations', commands)


if __name__ == '__main__':
    main()
