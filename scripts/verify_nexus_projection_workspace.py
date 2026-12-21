#!/usr/bin/env python3
"""Check projection workspace binding with relocated rows from a pinned Ymir capture."""
import argparse
import csv
import ctypes as c
import hashlib
from pathlib import Path

BASE = 0x06000000
U16, U32, I32 = c.c_uint16, c.c_uint32, c.c_int32


class Vector(c.Structure):
    _fields_ = [(name, I32) for name in ('x', 'y', 'z')]


class Face(c.Structure):
    _fields_ = [('indexes', U16 * 4), ('flags', c.c_uint8), ('raw', c.c_uint8),
                ('fill', U16), ('triangle', c.c_int)]


class Buffers(c.Structure):
    _fields_ = [('vertices', c.POINTER(Vector)), ('normals', c.POINTER(Vector)),
                ('faces', c.POINTER(Face)), ('vc', c.c_int), ('fc', c.c_int), ('nc', c.c_int),
                ('camera', c.POINTER(Vector)), ('screen', c.POINTER(U16 * 2)),
                ('masks', c.POINTER(c.c_uint)), ('pc', c.c_size_t),
                ('flags', c.POINTER(U32)), ('fcap', c.c_size_t)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('library', type=Path)
    args = parser.parse_args()
    original = (args.capture / 'wram-hi.bin').read_bytes()
    if hashlib.sha256(original).hexdigest() != 'a7a2de3b5eb22fae665faba46190ad5932fa4678a2956e7a3424042352632cc3':
        raise ValueError('Unexpected Ymir RAM identity')
    trace = args.capture / 'sh2-memory-read-register-snapshots.csv'
    digest = hashlib.sha256()
    with trace.open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b''):
            digest.update(chunk)
    if digest.hexdigest() != 'eb73bbb1069c12bc407aee72f5e93c98cc0cf8ceba1e25e0f804cc2305db9b1c':
        raise ValueError('Unexpected Ymir trace identity')
    with trace.open(newline='') as stream:
        for row in csv.DictReader(stream):
            if row['instruction_pc'] != '0x608f0c2':
                continue
            face, screen, camera = (int(row[k], 0) - BASE for k in ('r9', 'r3', 'r6'))
            if not (0 <= face <= len(original)-12 and 0 <= screen < len(original) and 0 <= camera < len(original)):
                continue
            indexes = [int.from_bytes(original[face+i*2:face+i*2+2], 'big') for i in range(4)]
            count = max(indexes) + 1
            if count <= 64 and screen+count*4 <= len(original) and camera+count*12 <= len(original):
                break
        else:
            raise ValueError('No bounded captured face')

    # Relocate captured rows into a controlled renderer layout. This checks
    # serialization and failure handling, without asserting projection parity.
    ram = bytearray(original)
    def put(offset, value, width=4):
        ram[offset:offset+width] = value.to_bytes(width, 'big')
    node, cam, scr, vis, dstface = 0xd0000, 0xd0100, 0xd0500, 0xd0600, 0xd0700
    for offset, value in ((node, 1), (node+4, BASE+dstface), (node+8, BASE+vis),
                          (0x96880+40, BASE+cam), (0x96880+44, BASE+scr)):
        put(offset, value)
    ram[cam:cam+count*12] = original[camera:camera+count*12]
    ram[scr:scr+count*4] = original[screen:screen+count*4]
    ram[dstface:dstface+12] = original[face:face+12]
    put(vis, int(row['r1'], 0))
    camera_rows, screen_rows = (Vector * count)(), ((U16 * 2) * count)()
    masks, flags, faces = (c.c_uint * count)(), (U32 * 1)(), (Face * 1)()
    buffers = Buffers(None, None, faces, count, 1, 0, camera_rows, screen_rows, masks, count, flags, 1)
    for i, index in enumerate(indexes):
        faces[0].indexes[i] = index
    lib = c.CDLL(str(args.library.resolve()))
    load, store = (getattr(lib, 'nexus_v1_scene_projection_workspace_' + name) for name in ('load', 'store'))
    for fn in (load, store):
        fn.argtypes = [c.c_void_p, c.c_size_t, c.c_int, U32, c.c_size_t, c.c_size_t, c.POINTER(Buffers)]
    image = (c.c_uint8 * len(ram)).from_buffer(ram)
    def call(fn, verified=1):
        return fn(image, len(ram), verified, BASE+node, count, 1, c.byref(buffers))
    if not call(load) or not call(store):
        raise ValueError('Workspace round trip failed')
    before = bytes(ram)
    masks[0], camera_rows[0].x, screen_rows[0][1], flags[0] = 17, -123, 0x1234, 0x87654321
    if not call(store):
        raise ValueError('Masked store failed')
    expected = bytearray(before)
    expected[cam:cam+4] = (0xffffff85).to_bytes(4, 'big')
    expected[scr+2:scr+4] = (0x1234).to_bytes(2, 'big')
    expected[vis:vis+4] = (0x87654321).to_bytes(4, 'big')
    if ram != expected:
        raise ValueError('Masked store changed unexpected bytes')
    for failure in ('unverified', 'mask', 'unwritten', 'face'):
        if failure == 'mask': masks[0] = 32
        if failure == 'unwritten':
            masks[0] = 0
            camera_rows[0].x ^= 1
        if failure == 'face':
            masks[0] = 31
            faces[0].indexes[0] ^= 1
        snapshot = bytes(ram)
        if call(store, int(failure != 'unverified')) or ram != snapshot:
            raise ValueError('Invalid store changed state: ' + failure)
    print('Captured projection workspace binding and rejection checks passed')


if __name__ == '__main__':
    main()
