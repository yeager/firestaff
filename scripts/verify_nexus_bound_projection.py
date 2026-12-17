#!/usr/bin/env python3
"""Run the native bound projection probe on the retained Nexus title capture."""
import argparse
import ctypes as C
import hashlib
from pathlib import Path
import subprocess

HASHES = {
    'wram': 'f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39',
    'dm': '3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124',
    'lev00': '24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a',
}


class Camera(C.Structure):
    _fields_ = [('first', C.c_int32 * 3), ('origin', C.c_int32 * 3),
                ('angles', C.c_uint16 * 3), ('order', C.c_uint32)]


class Node(C.Structure):
    _fields_ = [('address', C.c_uint32), ('mesh', C.c_uint32),
                ('parent', C.c_uint32), ('matrix', C.c_int32 * 12)]


def checked(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f'Unexpected SHA-256: {path}')
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('wram', 'dm', 'lev00', 'scene-library', 'probe'):
        parser.add_argument('--' + name, type=Path, required=True)
    args = parser.parse_args()
    ram = checked(args.wram, HASHES['wram'])
    dm = checked(args.dm, HASHES['dm'])
    checked(args.lev00, HASHES['lev00'])
    lib = C.CDLL(str(args.scene_library.resolve()))
    decode = lib.nexus_v1_scene_camera_decode
    decode.argtypes = [C.c_void_p, C.c_size_t, C.POINTER(Camera)]
    cam = Camera()
    if not decode(ram[0x9707c:], 36, C.byref(cam)):
        raise ValueError('Camera decode failed')
    matrix = C.c_int32 * 12
    identity = matrix(65536, 0, 0, 0, 0, 65536, 0, 0, 0, 0, 65536, 0)
    transform = lib.nexus_v1_scene_view_transforms
    transform.argtypes = [C.POINTER(Camera), C.POINTER(C.c_int32), C.c_void_p, C.c_size_t,
                          C.c_uint32, C.c_uint32, C.c_void_p, C.c_size_t, C.POINTER(C.c_int32),
                          C.POINTER(Node), C.c_size_t, C.POINTER(C.c_size_t)]
    inputs = (C.byref(cam), identity, ram, len(ram), 0x6000000, 0x6049b10, dm, len(dm), identity)
    count = C.c_size_t()
    if not transform(*inputs, None, 0, C.byref(count)) or count.value != 62:
        raise ValueError('Scene count failed')
    nodes = (Node * count.value)()
    if not transform(*inputs, nodes, count.value, C.byref(count)):
        raise ValueError('Scene transforms failed')
    lines = ''.join(' '.join(map(str, (n.address, n.mesh, *n.matrix))) + '\n' for n in nodes)
    result = subprocess.run([str(args.probe.resolve()), str(args.wram.resolve()),
                             str(args.lev00.resolve()), '0'], input=lines, text=True,
                            capture_output=True, check=True)
    if result.stdout.strip() != 'Nodes 62, bound and projected 59, faces 532':
        raise ValueError(f'Unexpected projection result: {result.stdout}')
    print(result.stdout.strip())


if __name__ == '__main__':
    main()
