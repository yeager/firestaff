#!/usr/bin/env python3
"""Verify the targeted Mednafen pre-TII diagnostic and motion receipt."""
import argparse
from pathlib import Path
import re
import hashlib

def fields(line):
    return dict(re.findall(r'(\w+)=([\w]+)', line))

def verify(data, trace, log):
    def require(condition, message):
        if not condition:
            raise ValueError(message)
    require(len(data) == 8207, 'wrong diagnostic length')
    require(int.from_bytes(data[:2], 'little') == 0xc1fc, 'wrong PC')
    require(data[2:7] == bytes.fromhex('ff 03 01 13 eb'), 'wrong CPU registers')
    require(data[7:15] == bytes.fromhex('ff f8 68 74 79 70 6e 00'),
            'wrong MPR mapping')
    ram = data[15:]
    require(ram[0x40:0x42] == bytes((2, 3)), 'wrong source coordinates')
    require(ram[0xb4:0xb6] == bytes((1, 3)), 'wrong staged coordinates')
    before = [fields(l) for l in trace.splitlines() if l.startswith('event=tii_before ')]
    after = [fields(l) for l in trace.splitlines() if l.startswith('event=tii_after ')]
    matches = [(b, a) for b in before for a in after
               if b.get('seq', '').isdigit() and a.get('seq', '').isdigit()
               and int(a['seq']) == int(b['seq']) + 1
               and b.get('pc') == 'c1fc' and a.get('pc') == 'c203'
               and b.get('sp') == f'{data[6]:02x}' and a.get('sp') == b.get('sp')
               and b.get('x') == '02' and b.get('y') == '03'
               and b.get('staged_x') == '01' and b.get('staged_y') == '03'
               and a.get('x') == '01' and a.get('y') == '03'
               and b.get('mpr') == data[7:15].hex()
               and b.get('host') == '0042'
               and b.get('read0_host') == '0042' and b.get('read1_host') == '0042'
               and b.get('read0_nibble') == 'd' and b.get('read1_nibble') == 'b'
               and b.get('frame') == b.get('read0_frame') == b.get('read1_frame')
               and a.get('frame') == b.get('frame')]
    require(len(matches) == 1, 'missing or ambiguous matching TII receipt')
    b, _ = matches[0]
    diagnostics = [fields(l) for l in log.splitlines() if l.startswith('THERON_PRE_TII ')]
    require(len(diagnostics) == 1, 'missing or ambiguous capture log')
    d = diagnostics[0]
    for key in ('frame', 'host', 'read0_frame', 'read0_host', 'read0_nibble',
                'read1_frame', 'read1_host', 'read1_nibble'):
        require(d.get(key) == b.get(key), 'capture log mismatch: ' + key)
    return hashlib.sha256(data).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('snapshot', type=Path)
    parser.add_argument('trace', type=Path)
    parser.add_argument('log', type=Path)
    args = parser.parse_args()
    try:
        print(verify(args.snapshot.read_bytes(), args.trace.read_text(), args.log.read_text()))
    except (ValueError, OSError) as exc:
        parser.exit(1, str(exc) + '\n')

if __name__ == '__main__':
    main()
