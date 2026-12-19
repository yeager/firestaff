#!/usr/bin/env python3
"""Compare the native title camera and scene transforms with a retained capture."""
import argparse
import collections
import csv
import ctypes as C
import hashlib
from pathlib import Path
import struct

HASHES = {
    'wram-hi.bin': 'f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39',
    'scu-dsp-dma-trace.csv': 'd409658b1f7b80b81aa62e8c42aa146ea21bbdf383a38b4137043579f29b2301',
    'scu-dsp-dma-data.csv': '8782da5f118373cd08f7cc0544878bf79c4f881378be6bf7270a6c7d6cf383e9',
    'sh2-memory-write-trace.csv': 'b7b71e1184d31e73a50acb7918323efca4f1f57329b936c60f50cea9ab2d4362',
}
DM_HASH = '3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124'
DGN_HASH = '24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a'
REF_HASH = '35d111b479c41dfe8bd24ec598c250231f85fcb5500122adb451b690d1eccaad'


def checked(path, expected):
    data = Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f'Unexpected SHA-256: {path}')
    return data


class Camera(C.Structure):
    _fields_ = [('first', C.c_int32 * 3), ('origin', C.c_int32 * 3),
                ('angles', C.c_uint16 * 3), ('order', C.c_uint32)]


class Node(C.Structure):
    _fields_ = [('address', C.c_uint32), ('mesh', C.c_uint32),
                ('parent', C.c_uint32), ('matrix', C.c_int32 * 12)]


class Match(C.Structure):
    _fields_ = [('count', C.c_size_t), ('entry', C.c_uint32)]


M = C.c_int32 * 12


def rows(data):
    return list(csv.DictReader(data.decode().splitlines()))


def require(condition, message):
    if not condition:
        raise ValueError(message)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('bundle', 'dm-bin', 'lev00', 'reference-wram', 'library'):
        parser.add_argument('--' + name, required=True, type=Path)
    args = parser.parse_args()
    files = {name: checked(args.bundle / name, digest) for name, digest in HASHES.items()}
    dm = checked(args.dm_bin, DM_HASH)
    dgn = checked(args.lev00, DGN_HASH)
    ref = checked(args.reference_wram, REF_HASH)
    ram = files['wram-hi.bin']
    require(ram[0x9707c:0x970a0] == ref[0x9707c:0x970a0], 'Camera differs from reference')
    lib = C.CDLL(str(args.library.resolve()))
    decode = lib.nexus_v1_scene_camera_decode
    decode.argtypes = [C.c_void_p, C.c_size_t, C.POINTER(Camera)]
    transform = lib.nexus_v1_scene_camera_transform
    transform.argtypes = [C.POINTER(Camera), C.c_void_p, C.c_size_t, C.POINTER(C.c_int32), C.POINTER(C.c_int32)]
    initial_parent = lib.nexus_v1_scene_initial_parent
    initial_parent.argtypes = [C.POINTER(C.c_int32)]
    initial_parent.restype = None
    identity = M()
    initial_parent(identity)
    # The camera overlay is relocated from DM.BIN to 06010000 + file offset.
    # The shared matrix-copy routine remains at 06004000 + file offset.
    require(dm[0x7a0ac:0x7a0b8] == bytes.fromhex('d62a7ff8d42ad32b430be501') and
            dm[0x7a158:0x7a15c] == bytes.fromhex('060969d4') and
            dm[0x7a2e0:0x7a2e4] == bytes.fromhex('0609704c') and
            dm[0x84916:0x84920] == bytes.fromhex('430b64c3640352f184d2'),
            'Camera initialization instructions differ')
    require(ram[0x97724:0x97754] == struct.pack('>12i', *identity),
            'Captured identity constant differs from the native parent')
    nodes = lib.nexus_v1_scene_node_transforms
    nodes.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32, C.c_void_p, C.c_size_t,
                      C.POINTER(C.c_int32), C.POINTER(Node), C.c_size_t, C.POINTER(C.c_size_t)]
    match = lib.nexus_v1_scene_mesh_match
    match.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32, C.c_void_p, C.c_size_t, C.POINTER(Match)]
    cam = Camera()
    require(decode(ram[0x9707c:], 36, C.byref(cam)), 'Camera decode failed')
    starts = rows(files['scu-dsp-dma-trace.csv'])
    data = collections.defaultdict(list)
    for row in rows(files['scu-dsp-dma-data.csv']):
        data[int(row['transfer'])].append(row)
    writes = rows(files['sh2-memory-write-trace.csv'])
    scene_pairs = None
    for frame in range(8035, 8039):
        events = [r for r in starts if int(r['vdp1_frame']) == frame]
        require(len(events) == 126, 'Unexpected transfer count')
        pairs = []
        for a, b in zip(events[::2], events[1::2]):
            addr = int(a['bus_address'], 0)
            require(addr == int(b['bus_address'], 0) and a['to_bus'] == '0' and b['to_bus'] == '1', 'Invalid DMA pair')
            values = []
            for event in (a, b):
                require(event['count'] == '12' and event['increment'] == '4' and event['dsp_address'] == '2', 'Unexpected DMA shape')
                words = data[int(event['transfer'])]
                require(len(words) == 12, 'Incomplete DMA')
                require(all(int(w['bus_address'], 0) == addr + i * 4 and int(w['offset']) == i and w['bank'] == '2'
                            for i, w in enumerate(words)), 'Invalid DMA word')
                values.append([int(w['value'], 0) for w in words])
            pairs.append((addr, *values))
        require(pairs[0][0] == 0x60969d4, 'Unexpected camera DMA address')
        require(pairs[0][1] == list(identity) and pairs[1][1] == list(identity),
                'Camera or scene initializer differs from the native identity')
        out = M()
        require(transform(C.byref(cam), dm, len(dm), identity, out), 'Camera transform failed')
        require([v & 0xffffffff for v in out] == pairs[0][2], 'Camera DMA mismatch')
        ptrs = [r for r in writes if int(r['vdp1_frame']) == frame and r['instruction_pc'] == '0x6089b32']
        require([int(r['value'], 0) << 2 for r in ptrs] == [p[0] for p in pairs[1:]], 'Scene DMA pointer mismatch')
        print(f'Frame {frame}: camera 12/12 words, scene pointers {len(ptrs)}/62')
        if frame == 8037:
            scene_pairs = pairs
    count = C.c_size_t()
    params = (ram, len(ram), 0x6000000, 0x6049b10, dm, len(dm), identity)
    require(nodes(*params, None, 0, C.byref(count)), 'Scene count failed')
    require(count.value == 62, 'Unexpected scene node count')
    result = (Node * count.value)()
    require(nodes(*params, result, count.value, C.byref(count)), 'Scene transform failed')
    require(all([v & 0xffffffff for v in n.matrix] == p[2] for n, p in zip(result, scene_pairs[1:])), 'Scene DMA matrix mismatch')
    print('Frame 8037: scene matrices 62/62')
    offset = struct.unpack_from('>H', dgn, 0x1c)[0] * 2048
    size = struct.unpack_from('>H', dgn, 0x1e)[0] * 2048
    payload = dgn[offset:offset + size]
    counts = collections.Counter()
    for n in result:
        if not n.mesh:
            counts['no mesh'] += 1
            continue
        m = Match()
        if not match(ram, len(ram), 0x6000000, n.mesh, payload, len(payload), C.byref(m)):
            counts['invalid'] += 1
        else:
            counts['unique' if m.count == 1 else 'ambiguous' if m.count else 'unmatched'] += 1
    require(counts == {'no mesh': 1, 'invalid': 1, 'unique': 24, 'ambiguous': 35, 'unmatched': 1}, 'Mesh join changed')
    print('LEV00 geometry join:', dict(counts))


if __name__ == '__main__':
    main()
