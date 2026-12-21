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
        counts = ordered_candidates([gate_candidates(r, pointer[key]) for r in gate[key]])
        total.update(counts)
        print(key, 'entries', len(entry[key]), 'gates', len(gate[key]), 'candidate counts', dict(sorted(counts.items())))
    print('Total candidate counts', dict(sorted(total.items())))


if __name__ == '__main__':
    main()
