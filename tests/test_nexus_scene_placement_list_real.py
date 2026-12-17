#!/usr/bin/env python3
"""Compare the source placement list with the authenticated title hierarchy."""
import ctypes as C
import hashlib
import os
from pathlib import Path
import struct
import sys


class Placement(C.Structure):
    _fields_ = [
        ("family", C.c_uint32), ("source_index", C.c_uint32),
        ("mesh_index", C.c_uint32), ("next", C.c_uint32),
        ("grid_x", C.c_uint32), ("grid_z", C.c_uint32),
        ("grid_rotation", C.c_uint32), ("position", C.c_int32 * 3),
        ("angles", C.c_uint16 * 3),
    ]


class Rotation(C.Structure):
    _fields_ = [("angle", C.c_uint16), ("operation", C.c_uint8)]


class Node(C.Structure):
    _fields_ = [
        ("kind", C.c_uint16), ("translation", C.c_int32 * 3),
        ("mesh", C.c_uint32), ("sibling", C.c_uint32), ("child", C.c_uint32),
        ("rotation_count", C.c_size_t), ("rotations", Rotation * 3),
    ]


class SceneTransform(C.Structure):
    _fields_ = [("address", C.c_uint32), ("mesh", C.c_uint32),
                ("parent", C.c_uint32), ("matrix", C.c_int32 * 12)]


class TitleSceneNode(C.Structure):
    _fields_ = [("mesh_source", C.c_uint32), ("mesh_index", C.c_uint32),
                ("first_child", C.c_uint32), ("next", C.c_uint32),
                ("placement", Placement)]


def main():
    bundle = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE")
    lev00 = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_LEV00")
    dm_path = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_DM_BIN")
    if not bundle or not lev00 or not dm_path or len(sys.argv) != 2:
        print("Nexus title scene evidence not configured")
        return 77
    paths = (Path(bundle) / "wram-hi.bin", Path(lev00))
    expected = (
        "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
        "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a",
    )
    data = [p.read_bytes() for p in paths]
    if any(hashlib.sha256(d).hexdigest() != h for d, h in zip(data, expected)):
        raise ValueError("Unexpected Nexus evidence hash")
    ram, dgn = data
    dm = Path(dm_path).read_bytes()
    if hashlib.sha256(dm).hexdigest() != "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124":
        raise ValueError("Unexpected DM.BIN hash")
    lib = C.CDLL(str(Path(sys.argv[1]).resolve()))
    fn = lib.nexus_v1_scene_placement_list
    fn.argtypes = [C.c_void_p, C.c_size_t, C.c_uint, C.c_uint, C.c_uint,
                   C.c_uint, C.POINTER(Placement), C.c_size_t, C.POINTER(C.c_size_t)]
    fn.restype = C.c_int
    transform = lib.nexus_v1_scene_placement_transform
    transform.argtypes = [C.POINTER(Placement), C.c_void_p, C.c_size_t,
                          C.POINTER(C.c_int32), C.POINTER(C.c_int32)]
    decode = lib.nexus_v1_scene_node_decode
    decode.argtypes = [C.c_void_p, C.c_size_t, C.POINTER(Node)]
    node_transform = lib.nexus_v1_scene_node_transform
    node_transform.argtypes = [C.POINTER(Node), C.c_void_p, C.c_size_t,
                               C.POINTER(C.c_int32), C.POINTER(C.c_int32)]
    append_node = lib.nexus_v1_scene_node_append
    append_node.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.POINTER(C.c_size_t),
                            C.c_uint32, C.c_int, C.c_void_p, C.c_size_t,
                            C.POINTER(C.c_uint32)]
    append_placement = lib.nexus_v1_scene_placement_append
    append_placement.argtypes = [C.POINTER(Placement), C.c_uint16, C.c_uint32,
                                 C.c_void_p, C.c_size_t, C.c_uint32,
                                 C.POINTER(C.c_size_t), C.c_uint32, C.c_int,
                                 C.POINTER(C.c_uint32)]
    graph_transforms = lib.nexus_v1_scene_node_transforms
    graph_transforms.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32,
                                 C.c_void_p, C.c_size_t, C.POINTER(C.c_int32),
                                 C.POINTER(SceneTransform), C.c_size_t,
                                 C.POINTER(C.c_size_t)]
    title_graph = lib.nexus_v1_title_scene_graph
    title_graph.argtypes = [C.c_void_p, C.c_size_t, C.c_int32, C.c_int32, C.c_uint32,
                            C.POINTER(TitleSceneNode), C.c_size_t, C.POINTER(C.c_size_t)]
    build_pool = lib.nexus_v1_title_scene_build_pool
    build_pool.argtypes = [C.POINTER(TitleSceneNode), C.c_size_t,
                           C.POINTER(C.c_uint32), C.c_void_p, C.c_size_t, C.c_uint32]
    link_root = lib.nexus_v1_title_scene_link_root
    link_root.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_void_p, C.c_size_t]
    relocate = lib.nexus_v1_scene_directory_relocate_headers
    relocate.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_void_p, C.c_size_t]
    entry_address = lib.nexus_v1_scene_directory_entry_address
    entry_address.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32,
                              C.POINTER(C.c_uint32)]
    bind_directory = lib.nexus_v1_relocated_scene_directory_bind
    bind_directory.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32,
                               C.c_void_p, C.c_size_t, C.c_uint32, C.POINTER(C.c_uint32)]
    Matrix = C.c_int32 * 12
    parent = Matrix(65536, 0, 0, 0, 0, 65536, 0, 0, 0, 0, 65536, 0)
    n = C.c_size_t()
    rect = (27, 26, 37, 36)
    if not fn(dgn, len(dgn), *rect, None, 0, C.byref(n)) or n.value != 59:
        raise ValueError("Unexpected source placement count")
    result = (Placement * n.value)()
    result[0].source_index = 0xffffffff
    if fn(dgn, len(dgn), *rect, result, n.value - 1, C.byref(n)):
        raise ValueError("Insufficient capacity accepted")
    if result[0].source_index != 0xffffffff:
        raise ValueError("Insufficient capacity changed output")
    if not fn(dgn, len(dgn), *rect, result, len(result), C.byref(n)):
        raise ValueError("Source placement list failed")
    if fn(dgn, 16, *rect, None, 0, C.byref(n)) or fn(
            dgn, len(dgn), 34, 26, 30, 36, None, 0, C.byref(n)):
        raise ValueError("Invalid source or rectangle accepted")

    def read(address, fmt):
        return struct.unpack_from(">" + fmt, ram, address - 0x06000000)

    directory = 0x060d0564
    count, = read(directory, "I")
    meshes = {read(directory + 4 + 4*i, "I")[0]: i for i in range(count)}
    node, = read(0x06067634 + 32, "I")
    pool = C.create_string_buffer(60 * 0x34)
    used, address = C.c_size_t(), C.c_uint32()
    root = ram[0x67634:0x67634 + 36]
    if not append_node(pool, len(pool), 0x06067634, C.byref(used), 0, 0,
                       root, len(root), C.byref(address)):
        raise ValueError("Root pool initialization failed")
    previous = address.value
    families = [0, 0, 0]
    for i, placement in enumerate(result):
        if not node:
            raise ValueError("Captured sibling chain ended early")
        mesh, = read(node + 24, "I")
        position = read(node + 12, "3i")
        angles = read(node + 4, "3H")
        if (meshes.get(mesh) != placement.mesh_index or position != tuple(placement.position)
                or angles != tuple(placement.angles)
                or placement.next != (i + 1 if i + 1 < len(result) else 0xffffffff)):
            raise ValueError(f"Placement or sibling mismatch at {i}")
        if read(node + 32, "I")[0]:
            raise ValueError("Unexpected child in captured placement chain")
        captured = Node()
        a, b = Matrix(), Matrix()
        raw = ram[node - 0x06000000:node - 0x06000000 + 36]
        header, = read(node, "H")
        if not append_placement(C.byref(placement), header, mesh, pool, len(pool),
                                0x06067634, C.byref(used), previous, int(i != 0),
                                C.byref(address)):
            raise ValueError(f"Placement append failed at {i}")
        offset = address.value - 0x06067634
        if address.value != node or pool.raw[offset:offset + 28] != raw[:28]:
            raise ValueError(f"Constructed node prefix differs at {i}")
        previous = address.value
        if (not decode(raw, len(raw), C.byref(captured)) or captured.kind != 0
                or not transform(C.byref(placement), dm, len(dm), parent, a)
                or not node_transform(C.byref(captured), dm, len(dm), parent, b)
                or tuple(a) != tuple(b)):
            raise ValueError(f"Placement transform mismatch at {i}")
        families[placement.family] += 1
        node, = read(node + 28, "I")
    if not node or read(node + 28, "I")[0] or families != [25, 2, 32]:
        raise ValueError("Unexpected trailing node or family counts")
    # The constructed graph excludes the external tail. Compare its matrices
    # with independent transforms of the captured root and each source node.
    transforms = (SceneTransform * 60)()
    graph_count = C.c_size_t()
    if not graph_transforms(pool, len(pool), 0x06067634, 0x06067634, dm, len(dm),
                            parent, transforms, len(transforms), C.byref(graph_count)):
        raise ValueError("Constructed graph transform failed")
    if graph_count.value != 60:
        raise ValueError("Unexpected constructed graph size")
    root_node = Node()
    if not decode(root, len(root), C.byref(root_node)):
        raise ValueError("Captured root decode failed")
    root_matrix = Matrix()
    if not node_transform(C.byref(root_node), dm, len(dm), parent, root_matrix):
        raise ValueError("Captured root transform failed")
    for i, transform_row in enumerate(transforms):
        raw = ram[transform_row.address - 0x06000000:
                  transform_row.address - 0x06000000 + 36]
        captured, expected_matrix = Node(), Matrix()
        if (not decode(raw, len(raw), C.byref(captured)) or
                not node_transform(C.byref(captured), dm, len(dm),
                                   parent if i == 0 else root_matrix, expected_matrix) or
                tuple(transform_row.matrix) != tuple(expected_matrix)):
            raise ValueError(f"Constructed graph transform mismatch at {i}")
    title_nodes = (TitleSceneNode * 61)()
    title_count = C.c_size_t()
    if not title_graph(dgn, len(dgn), 32, 31, 5, title_nodes, 61, C.byref(title_count)) \
            or title_count.value != 61:
        raise ValueError("Title graph construction failed")
    captured_nodes, mesh_addresses = [], (C.c_uint32 * 61)()
    current = 0x06067634
    for i in range(61):
        if not current:
            raise ValueError("Captured title graph ended early")
        captured_nodes.append(current)
        mesh_addresses[i], = read(current + 24, "I")
        current, = read(current + (32 if i == 0 else 28), "I")
    if current:
        raise ValueError("Captured title graph has an unexpected tail")
    # Resolve retail mesh addresses from the source directory. The capture
    # supplies only the two built-in mesh addresses and the comparison target.
    block, = struct.unpack_from(">H", dgn, 0x1c)
    payload_size, = struct.unpack_from(">I", dgn, 0x20)
    payload = dgn[block * 2048:block * 2048 + payload_size]
    relocated = C.create_string_buffer(payload_size)
    directory_base = 0x060d0564
    if not relocate(payload, len(payload), directory_base, relocated, len(relocated)):
        raise ValueError("Source mesh directory relocation failed")
    for i in range(1, 60):
        resolved = C.c_uint32()
        if not entry_address(relocated, len(relocated), directory_base,
                             title_nodes[i].mesh_index, C.byref(resolved)) or \
                resolved.value != mesh_addresses[i]:
            raise ValueError(f"Source mesh address differs at {i}")
        bound = C.c_uint32()
        if bind_directory(relocated, len(relocated), directory_base, directory_base,
                          payload, len(payload), resolved.value, C.byref(bound)) != 2 or \
                bound.value != title_nodes[i].mesh_index:
            raise ValueError(f"Relocated source mesh failed binding at {i}")
        mesh_addresses[i] = resolved.value
    bad_payload = C.create_string_buffer(payload)
    C.memset(C.addressof(bad_payload) + 4, 0xff, 4)
    unchanged = C.create_string_buffer(b"x" * payload_size, payload_size)
    if relocate(bad_payload, payload_size, directory_base, unchanged, payload_size) or \
            unchanged.raw != b"x" * payload_size:
        raise ValueError("Invalid source directory changed the output")
    title_pool = C.create_string_buffer(61 * 0x34)
    if not build_pool(title_nodes, 61, mesh_addresses, title_pool, len(title_pool), 0x06067634):
        raise ValueError("Title traversal pool construction failed")
    for i, address in enumerate(captured_nodes):
        offset = i * 0x34
        if address != 0x06067634 + offset or title_pool.raw[offset:offset + 36] != \
                ram[address - 0x06000000:address - 0x06000000 + 36]:
            raise ValueError(f"Title traversal pool mismatch at {i}")
    root_address, pool_address = 0x06049b10, 0x06067634
    root_node_bytes = C.create_string_buffer(36)
    if not link_root(dm, len(dm), pool_address, root_node_bytes, len(root_node_bytes)) or \
            root_node_bytes.raw != ram[root_address - 0x06000000:
                                       root_address - 0x06000000 + 36]:
        raise ValueError("Source root differs from captured root")
    scene_memory = C.create_string_buffer(pool_address - root_address + len(title_pool))
    C.memmove(scene_memory, root_node_bytes, len(root_node_bytes))
    C.memmove(C.addressof(scene_memory) + pool_address - root_address,
              title_pool, len(title_pool))
    actual, reference = (SceneTransform * 62)(), (SceneTransform * 62)()
    actual_count, reference_count = C.c_size_t(), C.c_size_t()
    if (not graph_transforms(scene_memory, len(scene_memory), root_address, root_address,
                             dm, len(dm), parent, actual, 62, C.byref(actual_count)) or
            not graph_transforms(ram, len(ram), 0x06000000, root_address, dm, len(dm),
                                 parent, reference, 62, C.byref(reference_count)) or
            actual_count.value != 62 or reference_count.value != 62):
        raise ValueError("Full source scene traversal failed")
    for a, b in zip(actual, reference):
        if (a.address, a.mesh, a.parent, tuple(a.matrix)) != \
                (b.address, b.mesh, b.parent, tuple(b.matrix)):
            raise ValueError("Full source scene transform differs from capture")
    title_nodes[1].next = 99
    before = title_pool.raw
    if build_pool(title_nodes, 61, mesh_addresses, title_pool, len(title_pool), 0x06067634) \
            or title_pool.raw != before:
        raise ValueError("Invalid title links changed the pool")
    print("61 title traversal nodes and 59 source placements match the captured hierarchy")
    return 0


if __name__ == "__main__":
    sys.exit(main())
