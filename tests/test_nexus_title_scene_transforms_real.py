#!/usr/bin/env python3
"""Compare source graph transforms against the authenticated Saturn hierarchy."""
import ctypes as C
import hashlib
import os
from pathlib import Path
import sys

from test_nexus_title_scene_graph_real import Node


class Camera(C.Structure):
    _fields_ = [('first', C.c_int32 * 3), ('origin', C.c_int32 * 3),
                ('angles', C.c_uint16 * 3), ('order', C.c_uint32)]


class Transform(C.Structure):
    _fields_ = [('node', Node), ('world', C.c_int32 * 12), ('view', C.c_int32 * 12)]


class Reference(C.Structure):
    _fields_ = [('address', C.c_uint32), ('mesh', C.c_uint32),
                ('parent', C.c_uint32), ('matrix', C.c_int32 * 12)]


def checked(path, expected):
    data = Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f'Unexpected SHA-256: {path}')
    return data


def main():
    bundle = os.environ.get('FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE')
    dgn = os.environ.get('FIRESTAFF_NEXUS_TITLE_CAMERA_LEV00')
    dm = os.environ.get('FIRESTAFF_NEXUS_TITLE_CAMERA_DM_BIN')
    if not all((bundle, dgn, dm)) or len(sys.argv) != 2:
        return 77
    ram = checked(Path(bundle) / 'wram-hi.bin',
                  'f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39')
    dgn = checked(dgn, '24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a')
    dm = checked(dm, '3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124')
    lib = C.CDLL(str(Path(sys.argv[1]).resolve()))
    matrix = C.POINTER(C.c_int32)
    identity = (C.c_int32 * 12)(65536, 0, 0, 0, 0, 65536, 0, 0, 0, 0, 65536, 0)
    decode = lib.nexus_v1_scene_camera_decode
    decode.argtypes = [C.c_void_p, C.c_size_t, C.POINTER(Camera)]
    camera = Camera()
    if not decode(ram[0x9707c:], 36, C.byref(camera)):
        raise ValueError('Camera decode failed')
    build = lib.nexus_v1_title_scene_transforms
    build.argtypes = [C.c_void_p, C.c_size_t, C.c_int32, C.c_int32, C.c_uint32,
                      C.POINTER(Camera), C.c_void_p, C.c_size_t, matrix, matrix,
                      C.POINTER(Transform), C.c_size_t, C.POINTER(C.c_size_t)]
    args = (dgn, len(dgn), 32, 31, 5, C.byref(camera), dm, len(dm), identity, identity)
    count = C.c_size_t()
    if not build(*args, None, 0, C.byref(count)) or count.value != 61:
        raise ValueError('Unexpected source graph size')
    output = (Transform * count.value)()
    output[0].world[0] = -1
    if build(*args, output, count.value - 1, C.byref(count)) or output[0].world[0] != -1:
        raise ValueError('Insufficient capacity changed output')
    if not build(*args, output, count.value, C.byref(count)):
        raise ValueError('Source transform failed')
    reference = lib.nexus_v1_scene_node_transforms
    reference.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32, C.c_void_p,
                          C.c_size_t, matrix, C.POINTER(Reference), C.c_size_t,
                          C.POINTER(C.c_size_t)]
    refs = (Reference * 62)()
    n = C.c_size_t()
    if not reference(ram, len(ram), 0x6000000, 0x6049b10, dm, len(dm),
                     identity, refs, 62, C.byref(n)) or n.value != 62:
        raise ValueError('Reference transform failed')
    for i, result in enumerate(output):
        ref = refs[i + 1]
        if ref.address != 0x6067634 + 52*i or list(result.world) != list(ref.matrix):
            raise ValueError(f'World transform mismatch at {i}: {list(result.world)} != {list(ref.matrix)}')
    camera_fn = lib.nexus_v1_scene_camera_transform
    camera_fn.argtypes = [C.POINTER(Camera), C.c_void_p, C.c_size_t, matrix, matrix]
    compose = lib.nexus_v1_fixed_compose
    compose.argtypes = [matrix, matrix, matrix]
    view = (C.c_int32 * 12)()
    if not camera_fn(C.byref(camera), dm, len(dm), identity, view):
        raise ValueError('Camera transform failed')
    for i, result in enumerate(output):
        expected = (C.c_int32 * 12)()
        if not compose(view, refs[i + 1].matrix, expected) or list(result.view) != list(expected):
            raise ValueError(f'View transform mismatch at {i}')
    print('61 source world matrices match the captured hierarchy; camera composition verified')
    return 0


if __name__ == '__main__':
    sys.exit(main())
