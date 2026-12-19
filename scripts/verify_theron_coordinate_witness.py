#!/usr/bin/env python3
"""Verify the specific privately retained witness receipt and source hashes."""
import argparse, hashlib
from pathlib import Path

p = argparse.ArgumentParser()
p.add_argument('witness', type=Path)
p.add_argument('--source', type=Path)
p.add_argument('--track', type=Path)
a = p.parse_args()
def check_hash(path, digest):
    h = hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda: f.read(1024*1024), b''):
            h.update(chunk)
    if h.hexdigest() != digest:
        raise SystemExit(f'SHA-256 mismatch: {path}')
check_hash(a.witness, 'bcd70d3d4a70b3aa747353d2908178a3db179b461dda464b967b4093a1d69de0')
if a.track:
    check_hash(a.track, '9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5')
if a.source:
    for name, digest in {
        'theron_v1_native_scene_main_init.c': '86b3643846d51028628494d4fff713e19423af505fc06e7806446a7d79bf15c5',
        'theron_v1_native_game_command.c': '386a8cdda2827d0713c7f83eb7f5c91e2e9b5c0db47edaa01225568a0ee2f1d4',
        'theron_v1_native_boot_pointer.c': 'df08f1d47c853a64d2123f07adb39ca7176f3efbd6af273c636e3fe5a0c43a82',
    }.items():
        check_hash(a.source/'src'/'theron'/name, digest)
lines = a.witness.read_text().splitlines()
if lines[0] != 'source=mednafen-1.32.1-pce-fast-theron-witness-v1':
    raise SystemExit('wrong receipt source')
rows = [dict(part.split('=', 1) for part in line.split()) for line in lines[1:]]
if any(int(row['seq']) != i or row['event'] != 'change' for i, row in enumerate(rows)):
    raise SystemExit('invalid sequence or truncated receipt')
expected = [
    ('6d','44dc','28b8','b0','42'),
    ('6d','cea6','2045','02','01'),
    ('6d','ceaa','2046','04','03'),
    ('6e','c16f','20b4','20','01'),
    ('6e','c16f','20b5','20','03'),
    ('6e','c1fc','2040','02','01'),
]
last = -1
for bank, pc, addr, old, value in expected:
    matches = [i for i, r in enumerate(rows) if i > last and
        (r['prev_bank'], r['prev_pc'], r['addr'], r['old'], r['value']) ==
        (bank, pc, addr, old, value) and
        (r['frame'], r['host'], r['read0_frame'], r['read0_host'], r['read0_nibble'],
         r['read1_frame'], r['read1_host'], r['read1_nibble']) ==
        ('3900','0042','3900','0042','d','3900','0042','b')]
    if len(matches) != 1:
        raise SystemExit(f'missing or ambiguous observation: {bank}:{pc} {addr}')
    last = matches[0]
print(f'PASS: locked witness; {len(expected)} ordered changes, frame 3900')
