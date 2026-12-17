#!/usr/bin/env python3
"""Compare generated flat-grid geometry with authenticated title VRAM inputs."""
import ctypes as C
import hashlib
import os
from pathlib import Path
import struct
import sys


class Vertex(C.Structure):
    _fields_ = [(name, C.c_int32) for name in ("x", "y", "z")]


class Material(C.Structure):
    _fields_ = [("flags", C.c_uint16), ("selector", C.c_uint16)]


class Face(C.Structure):
    _fields_ = [("vertex", C.c_uint16 * 4), ("normal", C.c_int32 * 3)]


class Placement(C.Structure):
    _fields_ = [("structure1a_index", C.c_uint32), ("structure3_index", C.c_uint32),
                ("position", C.c_int32 * 3), ("angles", C.c_uint16 * 3),
                ("grid_rotation", C.c_uint32)]


class FloorPlacement(C.Structure):
    _fields_ = [("record_index", C.c_uint32), ("structure3_index", C.c_uint32),
                ("position", C.c_int32 * 3), ("angles", C.c_uint16 * 3)]


def main():
    bundle = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE")
    lev00 = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_LEV00")
    if not bundle or not lev00 or len(sys.argv) != 2:
        print("Nexus title scene evidence not configured")
        return 77
    paths = (Path(bundle) / "wram-hi.bin", Path(lev00))
    hashes = (
        "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
        "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a",
    )
    ram, dgn = [p.read_bytes() for p in paths]
    if any(hashlib.sha256(d).hexdigest() != h for d, h in zip((ram, dgn), hashes)):
        raise ValueError("Unexpected Nexus evidence hash")
    lib = C.CDLL(str(Path(sys.argv[1]).resolve()))
    fn = lib.nexus_v1_flat_grid_geometry
    fn.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32, C.c_uint32,
                   C.c_uint32, C.POINTER(Vertex), C.c_size_t, C.POINTER(Face), C.c_size_t]
    vertices, faces = (Vertex * 484)(), (Face * 121)()
    if not fn(dgn, len(dgn), 27, 26, 11, 11, vertices, 484, faces, 121):
        raise ValueError("Flat grid rejected")
    terrain = lib.nexus_v1_grid_geometry
    terrain.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32,
                        C.c_uint32, C.c_uint32, C.POINTER(Vertex), C.c_size_t,
                        C.POINTER(Face), C.c_size_t]
    stepped_vertices, stepped_faces = (Vertex * 484)(), (Face * 121)()
    if not terrain(dgn, len(dgn), 27, 26, 11, 11, stepped_vertices, 484, stepped_faces, 121):
        raise ValueError("General terrain rejected the title window")
    if bytes(stepped_vertices) != bytes(vertices) or bytes(stepped_faces) != bytes(faces):
        raise ValueError("General terrain differs from captured flat geometry")
    def read(address, fmt):
        return struct.unpack_from(">" + fmt, ram, address - 0x06000000)
    for i, v in enumerate(vertices):
        if (v.x, v.y, v.z) != read(0x0606ce38 + 12*i, "3i"):
            raise ValueError(f"Vertex mismatch at {i}")
    for i, f in enumerate(faces):
        if tuple(f.vertex) != read(0x0606ee48 + 12*i, "4H") or tuple(f.normal) != read(
                0x060700b4 + 12*i, "3i"):
            raise ValueError(f"Face mismatch at {i}")
    # The table and selector base are captured runtime inputs for this check.
    material = lib.nexus_v1_flat_grid_material
    material.argtypes = [C.c_void_p, C.c_size_t, C.c_uint16,
                         C.POINTER(C.c_uint16), C.POINTER(Material)]
    flags = (C.c_uint16 * 32)(*(read(0x06064588 + 2*i, "H")[0] for i in range(32)))
    selector_base, = read(0x06049b0a, "H")
    start = struct.unpack_from(">H", dgn, 12)[0] * 2048
    grid = start + struct.unpack_from(">I", dgn, start + 0x14)[0]
    for i in range(121):
        cell_offset = grid + 8 * ((26 + i // 11) * 64 + 27 + i % 11)
        cell = dgn[cell_offset:cell_offset + 8]
        result = Material()
        if not material(cell, len(cell), selector_base, flags, C.byref(result)):
            raise ValueError(f"Flat material rejected at {i}")
        if (result.flags, result.selector) != read(0x0606ee48 + 12*i + 8, "2H"):
            raise ValueError(f"Material mismatch at {i}")
    result = Material(0x1234, 0x5678)
    if material(b"\0" * 7, 7, selector_base, flags, C.byref(result)) or (
            result.flags, result.selector) != (0x1234, 0x5678):
        raise ValueError("Invalid material input changed output")
    vertices[0].x = -1
    if fn(dgn, len(dgn), 27, 26, 11, 11, vertices, 483, faces, 121) or vertices[0].x != -1:
        raise ValueError("Insufficient capacity changed output")
    if fn(dgn, len(dgn), 63, 63, 1, 1, vertices, 484, faces, 121):
        raise ValueError("Out-of-range grid accepted")
    # The SH-2 height extraction masks the low ten bits of the word at +2.
    # Perturb an authenticated flat cell to exercise the upper two bits.
    raised = bytearray(dgn)
    cell_offset = grid + 8 * (26 * 64 + 27)
    raised[cell_offset + 2] |= 1
    raised = bytes(raised)
    if fn(raised, len(raised), 27, 26, 11, 11, vertices, 484, faces, 121):
        raise ValueError("Nonzero high height bits accepted as flat")
    if not material(raised[cell_offset:cell_offset + 8], 8, selector_base, flags, C.byref(result)):
        raise ValueError("Height changed flat material selection")
    def check_grid_edges(data):
        # The source clamps the adjacent height at the final row/column.
        # Compare both complete edge strips with the per-cell decoder.
        cell_fn = lib.nexus_v1_grid_cell_vertices
        cell_fn.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32,
                            C.POINTER(Vertex)]
        empty = lib.nexus_v1_grid_empty_ceiling
        empty.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32,
                          C.c_uint32, C.c_uint32]
        start = struct.unpack_from(">H", data, 12)[0] * 2048
        grid = start + struct.unpack_from(">I", data, start + 0x14)[0]
        for x0, z0, width, height in ((0, 63, 64, 1), (63, 0, 1, 64)):
            quad, faces = (Vertex * 256)(), (Face * 64)()
            if not terrain(data, len(data), x0, z0, width, height, quad, 256, faces, 64):
                raise ValueError("Retail boundary terrain rejected")
            has_ceiling = False
            for i in range(64):
                x, z = x0 + i % width, z0 + i // width
                corners = (Vertex * 4)()
                if not cell_fn(data, len(data), x, z, corners):
                    raise ValueError("Boundary cell rejected")
                if any((a.x, a.y, a.z) != (b.x, b.y, b.z)
                       for a, b in zip(quad[4*i:4*i+4], corners)):
                    raise ValueError("Boundary cell geometry mismatch")
                cell = data[grid + 8*(z*64+x):grid + 8*(z*64+x)+8]
                rotation = cell[0] >> 6
                if list(faces[i].vertex) != [4*i + ((j+4-rotation)&3) for j in range(4)]:
                    raise ValueError("Boundary face rotation mismatch")
                if (cell[1] & 0x20) and any(v.y != corners[0].y for v in corners):
                    raise ValueError("Boundary height did not clamp")
                texture = data[start + 8 + ((cell[1] >> 1) & 3)]
                has_ceiling |= texture not in (0, 255)
            if bool(empty(data, len(data), x0, z0, width, height)) == has_ceiling:
                raise ValueError("Boundary ceiling classification mismatch")
        if terrain(data, len(data), 63, 63, 2, 1, quad, 256, faces, 64):
            raise ValueError("Out-of-range boundary accepted")

    level01 = os.environ.get("FIRESTAFF_NEXUS_GRID_LEVEL01")
    if level01:
        elevated = Path(level01).read_bytes()
        if hashlib.sha256(elevated).hexdigest() != (
                "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723"):
            raise ValueError("Unexpected LEV01 hash")
        check_grid_edges(elevated)
        if not fn(elevated, len(elevated), 14, 6, 1, 1, vertices, 484, faces, 121):
            raise ValueError("Uniform elevated retail cell rejected")
        expected = ((14 * 0x14000, 0x10000, 6 * 0x14000),
                    (15 * 0x14000, 0x10000, 6 * 0x14000),
                    (15 * 0x14000, 0x10000, 7 * 0x14000),
                    (14 * 0x14000, 0x10000, 7 * 0x14000))
        if tuple((v.x, v.y, v.z) for v in vertices[:4]) != expected:
            raise ValueError("Uniform elevated cell has incorrect vertices")
        place = lib.nexus_v1_flat_scene_placement
        place.argtypes = [C.c_void_p, C.c_size_t, C.c_uint, C.c_uint, C.POINTER(Placement)]
        placement = Placement()
        if not place(elevated, len(elevated), 14, 6, C.byref(placement)):
            raise ValueError("Elevated retail placement rejected")
        structure = struct.unpack_from(">H", elevated, 12)[0] * 2048
        model = structure + struct.unpack_from(">I", elevated, structure + 16)[0]
        model_y = struct.unpack_from(">i", elevated, model + 24 * placement.structure1a_index + 8)[0]
        if placement.position[1] != model_y + 0x10000:
            raise ValueError("Elevated placement has incorrect height")
        if not place(elevated, len(elevated), 18, 6, C.byref(placement)):
            raise ValueError("Flat cell beside a height change rejected")
        model_y = struct.unpack_from(">i", elevated, model + 24 * placement.structure1a_index + 8)[0]
        if placement.position[1] != model_y + 0x10000:
            raise ValueError("Flat cell used the adjacent height")
        # Exercise the directional averaging branch with a modified copy
        # of the retail cell and its real adjacent height.
        changed = bytearray(elevated)
        grid01 = structure + struct.unpack_from(">I", elevated, structure + 20)[0]
        changed[grid01 + 8 * (6 * 64 + 18) + 1] |= 0x20
        if not place(bytes(changed), len(changed), 18, 6, C.byref(placement)) or (
                placement.position[1] != model_y + 0x8000):
            raise ValueError("Directional placement height was not averaged")
        floor = lib.nexus_v1_floor_decoration_placement
        floor.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.POINTER(FloorPlacement)]
        decoration = FloorPlacement()
        if not floor(elevated, len(elevated), 0, C.byref(decoration)) or (
                tuple(decoration.position) != (17 * 0x14000 + 0xa000, 0x10000,
                                               32 * 0x14000 + 0xa000)):
            raise ValueError("Elevated retail floor decoration has incorrect position")
        ceiling = lib.nexus_v1_grid_empty_ceiling
        ceiling.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32, C.c_uint32, C.c_uint32]
        if not ceiling(elevated, len(elevated), 38, 12, 1, 1):
            raise ValueError("A sloped cell without a ceiling was rejected")
        cell_vertices = lib.nexus_v1_grid_cell_vertices
        cell_vertices.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32,
                                  C.POINTER(Vertex)]
        for x, z, heights in (
                (38, 12, (0, -40, -40, 0)),
                (17, 11, (16, 16, 0, 0))):
            corners = (Vertex * 4)()
            if not cell_vertices(elevated, len(elevated), x, z, corners):
                raise ValueError("Retail slope rejected")
            if tuple(v.y for v in corners) != tuple(h * 4096 for h in heights):
                raise ValueError("Retail slope heights differ from SH-2 decoding")
            quad, face = (Vertex * 4)(), (Face * 1)()
            if not terrain(elevated, len(elevated), x, z, 1, 1, quad, 4, face, 1):
                raise ValueError("Retail slope geometry rejected")
            if bytes(quad) != bytes(corners):
                raise ValueError("Retail slope vertices differ")
            # Reproduce the SH-2 06088e3c fixed-point operations, including
            # 32-bit overflow before the reciprocal-square-root clamp.
            def word32(n):
                return (n + 0x80000000) % 0x100000000 - 0x80000000

            def mul(a, b):
                return word32((a * b) >> 16)

            a = [(getattr(quad[1], axis) - getattr(quad[0], axis)) * 8
                 for axis in ("x", "y", "z")]
            b = [(getattr(quad[2], axis) - getattr(quad[1], axis)) * 8
                 for axis in ("x", "y", "z")]
            n = [word32(mul(a[(i+2)%3], b[(i+1)%3]) -
                        mul(a[(i+1)%3], b[(i+2)%3])) for i in range(3)]
            length = max(65, word32(sum(mul(v, v) for v in n)))
            shift = 0
            while length >= 65536:
                length >>= 2
                shift += 1
            while length <= 16384:
                length <<= 2
                shift -= 1
            reciprocal = 65536
            for _ in range(3):
                reciprocal = mul(reciprocal, word32(196608 - mul(length, mul(reciprocal, reciprocal)))) >> 1
            reciprocal = reciprocal >> shift if shift >= 0 else word32(reciprocal << -shift)
            expected = [mul(v, reciprocal) for v in n]
            if list(face[0].normal) != expected:
                raise ValueError(f"Incorrect source slope normal: {list(face[0].normal)} vs {expected}")
        corners = (Vertex * 4)()
        if cell_vertices(elevated, len(elevated), 64, 0, corners):
            raise ValueError("Out-of-range terrain cell accepted")
    level11 = os.environ.get("FIRESTAFF_NEXUS_GRID_LEVEL11")
    if level11:
        elevated = Path(level11).read_bytes()
        if hashlib.sha256(elevated).hexdigest() != (
                "59e8145166cfa3350f09c23141aad7ff5641c4d49b96eff1d898193646aa589e"):
            raise ValueError("Unexpected LEV11 hash")
        check_grid_edges(elevated)
        ceiling = lib.nexus_v1_grid_empty_ceiling
        ceiling.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32, C.c_uint32, C.c_uint32]
        if ceiling(elevated, len(elevated), 26, 21, 1, 1):
            raise ValueError("Retail ceiling cell accepted as empty")
        pair_fn = lib.nexus_v1_structure1e_placement
        pair_fn.argtypes = [C.c_void_p, C.c_size_t, C.c_uint, C.c_uint, C.POINTER(FloorPlacement)]
        pair = (FloorPlacement * 2)()
        if not pair_fn(elevated, len(elevated), 36, 38, pair):
            raise ValueError("Elevated retail Structure1E pair rejected")
        for i, placement in enumerate(pair):
            if tuple(placement.position) != (36 * 0x14000 + 0xa000, 100 * 4096,
                                               38 * 0x14000 + 0xa000):
                raise ValueError("Incorrect elevated Structure1E position")
            if tuple(placement.angles) != (0, i * 0x8000, 0):
                raise ValueError("Incorrect Structure1E pair rotation")
    print("484 vertices and 121 face indices, normals and materials match captured grid")
    return 0


if __name__ == "__main__":
    sys.exit(main())
