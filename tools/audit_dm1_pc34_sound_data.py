#!/usr/bin/env python3
"""Read-only I34E SOUND_DATA numeric audit; never writes decoded/media bytes.

Newly authored bounded LZ91 load-module reader, not a pcrecomp invocation or
an EXE reconstruction. The LZEXE91 format uses interleaved little-endian16-bit
control words, literals and signed backward matches; long-match escape0 ends
and escape1 changes segment without output. Eager control-word refill is part
of that stream layout. MZ relocation reconstruction is unnecessary for these
static numeric rows. Source cross-check: ReDMCSB DATA.C1264-1274, DEFS.H35-47;
STARTUP2.C569-577 excludes I34 from Graphic562 initialization.

The hard-pinned input edition and five-row/12-byte signature avoid treating
an arbitrary decoded byte occurrence as an edition-independent table proof.
This verifies data, not executable behavior or a runtime write trace.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys

MAX_PACKED = 262144
MAX_DECODED = 1048576
EXPECTED = {
    'program': '389051e0d53398ef7dbc109d49f8e3ac',
    'loader': 'a7d61d6127cca1b5068110f531b988b8',
    'graphics': 'fa6b1aa29e191418713bf2cda93d962e',
}
MAX_GRAPHICS = 4194304

def require(condition, message):
    if not condition:
        raise ValueError(message)

def bounded_read(path, bound):
    path = path.resolve(strict=True)
    require(path.is_file() and 0 < path.stat().st_size <= bound, 'input size/type bound')
    with path.open('rb') as stream:
        data = stream.read(bound + 1)
    require(0 < len(data) <= bound, 'input changed beyond size bound')
    return path, data

def md5(data):
    return hashlib.md5(data).hexdigest()

def decode_lz91_module(data):
    require(32 <= len(data) <= MAX_PACKED and data[:2] == b'MZ', 'bounded MZ input required')
    header = struct.unpack_from('<14H', data)
    require(data[28:32] == b'LZ91', 'LZ91 marker required')
    require(header[1] < 512 and header[2] > 0, 'invalid MZ size fields')
    declared = (header[2] - 1) * 512 + header[1] if header[1] else header[2] * 512
    require(declared == len(data), 'unexpected MZ overlay/truncation')
    header_bytes = header[4] * 16
    info_offset = (header[11] + header[4]) * 16
    require(32 <= header_bytes <= info_offset and info_offset + 16 <= len(data), 'MZ/LZ91 info bounds')
    info = struct.unpack_from('<8H', data, info_offset)
    position = (header[11] - info[4] + header[4]) * 16
    require(header_bytes <= position and position + 2 <= info_offset, 'compressed stream bounds')
    start = position

    def byte():
        nonlocal position
        require(position < info_offset, 'compressed stream crossed decompressor boundary')
        value = data[position]
        position += 1
        return value

    bits = byte() | (byte() << 8)
    remaining = 16

    def bit():
        nonlocal bits, remaining
        value = bits & 1
        bits >>= 1
        remaining -= 1
        if not remaining:
            bits = byte() | (byte() << 8)
            remaining = 16
        return value

    output = bytearray()
    commands = 0
    while True:
        commands += 1
        require(commands <= MAX_DECODED * 2, 'decoder command bound')
        if bit():
            require(len(output) < MAX_DECODED, 'decoded output bound')
            output.append(byte())
            continue
        if not bit():
            length = ((bit() << 1) | bit()) + 2
            span = byte() | 0xFF00
        else:
            span = byte()
            length = byte()
            span |= ((length & 0xF8) << 5) | 0xE000
            length = (length & 7) + 2
            if length == 2:
                length = byte()
                if length == 0:
                    break
                if length == 1:
                    continue
                length += 1
        span -= 65536
        require(0 < length <= 256 and span < 0 and len(output) + length <= MAX_DECODED, 'match bounds')
        for _ in range(length):
            source = len(output) + span
            require(0 <= source < len(output), 'invalid backward match')
            output.append(output[source])
    require(output, 'empty decoded module')
    return output, start, position

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--program', type=Path, required=True, help='local original FIRES')
    parser.add_argument('--loader', type=Path, required=True, help='paired local original DM.EXE')
    parser.add_argument('--graphics', type=Path, required=True, help='paired local original GRAPHICS.DAT')
    args = parser.parse_args()
    files = {}
    inputs = {}
    for key in ('program', 'loader', 'graphics'):
        path, data = bounded_read(getattr(args, key), MAX_GRAPHICS if key == 'graphics' else MAX_PACKED)
        require(md5(data) == EXPECTED[key], 'input edition hash mismatch: ' + key)
        files[key] = {'path': str(path), 'length': len(data), 'md5': md5(data), 'sha256': hashlib.sha256(data).hexdigest()}
        inputs[key] = data
    module, start, consumed = decode_lz91_module(inputs['program'])
    signature = struct.pack('<H6B', 671, 0, 112, 11, 0, 3, 6)
    offset = module.find(signature)
    require(offset >= 0 and module.find(signature, offset + 1) < 0, 'table signature must be unique')
    require(offset + 5 * 12 <= len(module), 'sound table bounds')
    rows = []
    for index in range(5):
        row_offset = offset + index * 12
        graphic, unused_a, period, priority, unused_b, loud, soft, buffer = struct.unpack_from('<H6BI', module, row_offset)
        require(unused_a == unused_b == buffer == 0, 'unexpected initialized SOUND_DATA padding/buffer')
        rows.append({'source_index': index, 'decoded_load_module_offset': row_offset,
                     'priority_offset': row_offset + 4, 'graphic_index': graphic,
                     'period': period, 'priority': priority, 'loud': loud,
                     'soft': soft, 'null_initial_buffer': buffer == 0})
    require([r['graphic_index'] for r in rows] == [671, 672, 673, 673, 674], 'I34E graphic index sequence')
    require([r['priority'] for r in rows] == [11, 15, 72, 72, 10], 'I34E source priority sequence')
    require([r['period'] for r in rows] == [112, 112, 112, 145, 112], 'I34E source period sequence')
    print(json.dumps({'edition': 'DM1 DOS English3.4; actual I34E data only, I34M source-only',
                      'inputs': files, 'decoder': 'source-only bounded in-memory LZ91 module reader',
                      'compressed_stream_start': start, 'compressed_stream_consumed_end': consumed,
                      'decoded_load_module_length': len(module),
                      'decoded_load_module_sha256': hashlib.sha256(module).hexdigest(),
                      'sound_row_stride': 12, 'rows': rows,
                      'limits': 'No decoded/media-byte output, file writes, relocation reconstruction, execution or runtime write trace.'}, indent=2))

if __name__ == '__main__':
    try:
        main()
    except (ValueError, OSError, struct.error) as error:
        print('audit rejected: ' + str(error), file=sys.stderr)
        sys.exit(2)
