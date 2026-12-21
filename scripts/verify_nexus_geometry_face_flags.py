#!/usr/bin/env python3
"""Compare typed scene face flags with the retail-memory bounds path."""
import argparse
import csv
import ctypes as c
import hashlib
from pathlib import Path

from verify_nexus_title_camera_sh2 import BASE
from verify_nexus_bounds_project_sh2 import RAM_HASH


class Vector(c.Structure):
    _fields_ = [(name, c.c_int32) for name in ('x', 'y', 'z')]


class Face(c.Structure):
    _fields_ = [('indexes', c.c_uint16 * 4), ('flags', c.c_uint8),
                ('raw', c.c_uint8), ('fill', c.c_uint16), ('triangle', c.c_int)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('ram', type=Path)
    parser.add_argument('library', type=Path)
    parser.add_argument('--capture', type=Path, help='Pinned scene-combined dump directory')
    args = parser.parse_args()
    ram = args.ram.read_bytes()
    if hashlib.sha256(ram).hexdigest() != RAM_HASH:
        raise ValueError('Retail RAM identity mismatch')

    def read(address, size=4, signed=False):
        offset = address - BASE
        if not 0 <= offset <= len(ram) - size:
            raise ValueError('Unmapped retail input')
        return int.from_bytes(ram[offset:offset+size], 'big', signed=signed)

    mesh = read(0x06067634 + 24)
    nv, nf = read(mesh+4, 2), read(mesh+6, 2)
    vertices, faces, normals = read(mesh+8), read(mesh+16), read(mesh+20)
    if nf != 121 or normals != 0x060700b4:
        raise ValueError('Unexpected retail mesh')
    node, context, camera, output = 0x060f0000, 0x060f0100, 0x060f1000, 0x060f8000
    matrix, direction = 0x06096a18, 0x06097070
    seed = bytearray(ram)

    def store(address, value):
        offset = address - BASE
        seed[offset:offset+4] = value.to_bytes(4, 'big')

    for address, value in ((node, nv), (node+4, nf), (node+8, faces),
                           (node+12, vertices), (node+16, normals),
                           (node+32, output), (node+40, camera),
                           (context+40, camera), (context+64, direction),
                           (context+68, matrix), (context+72, matrix)):
        store(address, value)
    lib = c.CDLL(str(args.library.resolve()))
    for name in ('nexus_v1_scene_bounds_transform_points', 'nexus_v1_scene_bounds_face_flags'):
        function = getattr(lib, name)
        function.argtypes = [c.c_void_p, c.c_size_t, c.c_int, c.c_uint32, c.c_uint32]
        function.restype = c.c_int
    memory = c.create_string_buffer(bytes(seed), len(seed))
    for function in (lib.nexus_v1_scene_bounds_transform_points, lib.nexus_v1_scene_bounds_face_flags):
        if not function(memory, len(seed), 1, node, context):
            raise ValueError('Bounds path rejected retail input')
    face_rows = (Face * nf)()
    normal_rows = (Vector * nf)()
    camera_rows = (Vector * nv)()
    for i in range(nf):
        face_rows[i].indexes[:] = [read(faces+12*i+2*j, 2) for j in range(4)]
        normal_rows[i] = Vector(*(read(normals+12*i+4*j, signed=True) for j in range(3)))
    transformed = memory.raw
    for i in range(nv):
        offset = camera - BASE + 12*i
        camera_rows[i] = Vector(*(int.from_bytes(transformed[offset+4*j:offset+4*j+4], 'big', signed=True)
                                  for j in range(3)))
    rotation = (c.c_int32 * 12)(*(read(matrix+4*i, signed=True) for i in range(12)))
    light = (c.c_int32 * 3)(*(read(direction+4*i, signed=True) for i in range(3)))
    flags = (c.c_uint32 * nf)()
    typed = lib.nexus_v1_scene_geometry_face_flags
    typed.argtypes = [c.POINTER(Face), c.c_size_t, c.POINTER(Vector), c.c_size_t,
                      c.POINTER(Vector), c.c_size_t, c.POINTER(c.c_int32),
                      c.POINTER(c.c_int32), c.POINTER(c.c_uint32), c.c_size_t]
    typed.restype = c.c_int
    if not typed(face_rows, nf, normal_rows, nf, camera_rows, nv, rotation, light, flags, nf):
        raise ValueError('Typed geometry rejected retail input')
    expected = memory.raw[output-BASE:output-BASE+4*nf]
    for i, flag in enumerate(flags):
        if flag != int.from_bytes(expected[4*i:4*i+4], 'big'):
            raise ValueError(f'Face {i} differs')
    # Compare the complete typed projection with the raw bounds projection.
    # The limits force the clipped branch, avoiding the hardware divider.
    screen, params = 0x060fa000, 0x060fb000
    for address, value in ((node+24, camera), (node+28, screen),
                           (context+20, params+16), (context+24, params+8),
                           (context+28, params), (params, 0x7fffffff), (params+4, 0),
                           (params+8, 0xffff0000), (params+12, 0xffff0000),
                           (params+16, 0x100), (params+20, 0x100)):
        store(address, value)
    seed[camera-BASE:camera-BASE+12*nv] = b'\x11' * (12*nv)
    seed[screen-BASE:screen-BASE+4*nv] = b'\x22' * (4*nv)
    memory = c.create_string_buffer(bytes(seed), len(seed))
    project = lib.nexus_v1_scene_bounds_project_vertices
    project.argtypes = lib.nexus_v1_scene_bounds_transform_points.argtypes
    project.restype = c.c_int
    if not project(memory, len(seed), 1, node, context) or not lib.nexus_v1_scene_bounds_face_flags(memory, len(seed), 1, node, context):
        raise ValueError('Bounds projection rejected retail input')
    vertices_address = vertices
    source_rows = (Vector * nv)(*(Vector(*(read(vertices_address+12*i+4*j, signed=True) for j in range(3)))
                                    for i in range(nv)))
    camera_rows = (Vector * nv)(*(Vector(0x11111111, 0x11111111, 0x11111111) for _ in range(nv)))
    screen_rows = ((c.c_uint16 * 2) * nv)(*((c.c_uint16 * 2)(0x2222, 0x2222) for _ in range(nv)))
    masks = (c.c_uint * nv)()
    projected_flags = (c.c_uint32 * nf)()
    project_typed = lib.nexus_v1_scene_project_geometry
    project_typed.argtypes = [c.POINTER(Vector), c.c_size_t, c.POINTER(Face), c.c_size_t,
        c.POINTER(Vector), c.c_size_t, c.POINTER(c.c_int32), c.POINTER(c.c_int32)] + [c.c_int32]*6 + [
        c.POINTER(Vector), c.POINTER(c.c_uint16 * 2), c.POINTER(c.c_uint), c.c_size_t,
        c.POINTER(c.c_uint32), c.c_size_t]
    project_typed.restype = c.c_int
    if not project_typed(source_rows, nv, face_rows, nf, normal_rows, nf, rotation, light,
            0x7fffffff, 0, -65536, -65536, 0x100, 0x100, camera_rows, screen_rows,
            masks, nv, projected_flags, nf):
        raise ValueError('Typed projection rejected retail input')
    result = memory.raw
    for i in range(nv):
        offset = camera-BASE+12*i
        xyz = tuple(int.from_bytes(result[offset+4*j:offset+4*j+4], 'big', signed=True) for j in range(3))
        offset = screen-BASE+4*i
        xy = tuple(int.from_bytes(result[offset+2*j:offset+2*j+2], 'big') for j in range(2))
        if xyz != (camera_rows[i].x, camera_rows[i].y, camera_rows[i].z) or xy != tuple(screen_rows[i]):
            raise ValueError(f'Projection differs at vertex {i}')
    for i in range(nf):
        offset = output-BASE+4*i
        if projected_flags[i] != int.from_bytes(result[offset:offset+4], 'big'):
            raise ValueError(f'Projected face {i} differs')
    print(f'PASS: {nf} retail face flags and {nv} projected vertices agree across typed and bounds paths')
    if args.capture:
        compare_captured_projections(args.capture, lib, seed, store, node, context,
            camera, screen, output, light, source_rows, face_rows, normal_rows,
            project, project_typed, nf, nv, params)



def compare_captured_projections(directory, lib, seed, store, node, context,
                                 camera, screen, output, light, vertices, faces, normals,
                                 project, typed, nf, nv, params):
    # The captured matrices and projection arguments are real. Replaying them
    # against this different retail mesh tests wiring, not historical ownership.
    from verify_nexus_bounds_project_batch import HASHES
    for name, digest in HASHES.items():
        if hashlib.sha256((directory/name).read_bytes()).hexdigest() != digest:
            raise ValueError(f'Capture identity differs: {name}')
    captured = (directory/'wram-hi.bin').read_bytes()
    with (directory/'sh2-memory-read-register-snapshots.csv').open() as stream:
        rows = list(csv.DictReader(stream))
    cases = set()
    for row in rows:
        if row['sh2'] != 'master' or int(row['instruction_pc'], 0) != 0x608ed2c:
            continue
        offset = int(row['r4'], 0) - 32 - BASE
        if not 0 <= offset <= len(captured)-48:
            raise ValueError('Unmapped captured matrix')
        bounds = tuple(c.c_int32(int(row[f'r{i}'], 0)).value for i in (13, 14, 11, 12, 9, 10))
        cases.add((captured[offset:offset+48], bounds))
    if not cases:
        raise ValueError('No captured projection arguments')
    matrix_address = 0x060fc000
    accepted = rejected = full = 0
    initial = bytearray(seed)
    for matrix_bytes, bounds in sorted(cases):
        seed[:] = initial
        offset = matrix_address - BASE
        seed[offset:offset+48] = matrix_bytes
        store(context+68, matrix_address)
        for i, value in enumerate(bounds):
            store(params+4*i, value & 0xffffffff)
        seed[camera-BASE:camera-BASE+12*nv] = b'\x11' * (12*nv)
        seed[screen-BASE:screen-BASE+4*nv] = b'\x22' * (4*nv)
        memory = c.create_string_buffer(bytes(seed), len(seed))
        camera_rows = (Vector * nv)(*(Vector(0x11111111, 0x11111111, 0x11111111) for _ in range(nv)))
        screen_rows = ((c.c_uint16 * 2) * nv)(*((c.c_uint16 * 2)(0x2222, 0x2222) for _ in range(nv)))
        masks, flags = (c.c_uint * nv)(), (c.c_uint32 * nf)()
        matrix = (c.c_int32 * 12)(*(int.from_bytes(matrix_bytes[4*i:4*i+4], 'big', signed=True) for i in range(12)))
        raw_ok = project(memory, len(seed), 1, node, context)
        typed_ok = typed(vertices, nv, faces, nf, normals, nf, matrix, light, *bounds,
                         camera_rows, screen_rows, masks, nv, flags, nf)
        if bool(raw_ok) != bool(typed_ok):
            raise ValueError('Typed and bounds projection acceptance differs')
        if not raw_ok:
            if memory.raw != seed:
                raise ValueError('Rejected bounds projection changed RAM')
            rejected += 1
            continue
        face_flags = lib.nexus_v1_scene_bounds_face_flags
        if not face_flags(memory, len(seed), 1, node, context):
            raise ValueError('Bounds face flags rejected projection')
        result = memory.raw
        for i in range(nv):
            offset = camera-BASE+12*i
            xyz = tuple(int.from_bytes(result[offset+4*j:offset+4*j+4], 'big', signed=True) for j in range(3))
            offset = screen-BASE+4*i
            xy = tuple(int.from_bytes(result[offset+2*j:offset+2*j+2], 'big') for j in range(2))
            if xyz != (camera_rows[i].x, camera_rows[i].y, camera_rows[i].z) or xy != tuple(screen_rows[i]):
                raise ValueError(f'Captured-parameter projection differs at vertex {i}')
        for i in range(nf):
            offset = output-BASE+4*i
            if flags[i] != int.from_bytes(result[offset:offset+4], 'big'):
                raise ValueError(f'Captured-parameter face differs at {i}')
        accepted += 1
        full += sum(bool(mask & 24) for mask in masks)
    if not accepted or not full:
        raise ValueError('No accepted screen writes exercised')
    print(f'PASS: {accepted} captured parameter sets, {full} screen vertices, {rejected} rejected')


if __name__ == '__main__':
    main()
