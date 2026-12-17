#!/usr/bin/env python3
"""Compare independently matched scene instances against Ymir face commands."""
import argparse
import collections
import ctypes
import csv
import subprocess
from pathlib import Path

from nexus_ymir_face_texture import FaceTextureVerifier
from nexus_ymir_vdp1_face_join import (load_vdp1_faces, match_vdp1_face, verify_vdp1_packet, PacketState)

from verify_nexus_ymir_scene_clip_face import INITIAL, capture, signed32
from verify_nexus_ymir_scene_face_candidate import Output, U8, P8
from verify_nexus_ymir_scene_material_binding import load_headers
from verify_nexus_ymir_scene_project_node import load_scene_nodes
from verify_nexus_ymir_scene_texture_command import Words, load_commands
from verify_nexus_ymir_scene_texture_face import Bounds, Face, U16x2


class Receipt(ctypes.Structure):
    _fields_ = [(k, ctypes.c_int) for k in (
        "entry_index", "vertex_count", "face_count", "normal_count",
        "vertex_capacity_sufficient", "face_capacity_sufficient",
        "normal_capacity_sufficient", "source_identity_valid", "valid",
        "transform_or_draw_semantics_proven")]


class Projection(ctypes.Structure):
    _fields_ = [("vertices", ctypes.c_void_p), ("normals", ctypes.c_void_p),
                ("faces", ctypes.POINTER(Face)), ("vertex_capacity", ctypes.c_int),
                ("face_capacity", ctypes.c_int), ("normal_capacity", ctypes.c_int),
                ("camera", ctypes.c_void_p), ("screen", ctypes.POINTER(U16x2)),
                ("masks", ctypes.c_void_p), ("projected_vertex_capacity", ctypes.c_size_t),
                ("flags", ctypes.POINTER(ctypes.c_uint32)),
                ("projected_face_capacity", ctypes.c_size_t)]


class State(ctypes.Structure):
    _fields_ = [("bounds", Bounds), ("node_override", ctypes.c_uint32),
                ("material_base", ctypes.c_uint16), ("remap_bytes", P8),
                ("remap_size", ctypes.c_size_t), ("context_bytes", P8),
                ("context_size", ctypes.c_size_t), ("table_bytes", P8),
                ("table_size", ctypes.c_size_t), ("table_address", ctypes.c_uint32)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("bounds", "result", "command", "retail", "repo", "library", "scene", "dm-bin", "scene-library", "projection-probe", "visibility"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--root", type=lambda x: int(x, 0), required=True)
    parser.add_argument("--level", type=int, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--require-matches", type=int, default=1)
    parser.add_argument("--vdp1", type=Path, help="Optional VDP1 command trace directory")
    parser.add_argument("--packet-library", type=Path, help="Optional native VDP1 packet encoder")
    parser.add_argument("--face-texture-library", type=Path)
    args = parser.parse_args()
    if args.face_texture_library and not args.vdp1:
        parser.error("--face-texture-library requires --vdp1")
    texture_verifier = None
    if args.packet_library and not args.vdp1:
        parser.error("--packet-library requires --vdp1")
    packet_fn = None
    if args.packet_library:
        from verify_nexus_ymir_scene_face_candidate import Texture
        packet_lib = ctypes.CDLL(str(args.packet_library.resolve()))
        packet_fn = packet_lib.nexus_v1_scene_vdp1_packet
        packet_fn.argtypes = [ctypes.POINTER(Texture), ctypes.POINTER(PacketState), P8, ctypes.c_size_t]
    vdp1 = load_vdp1_faces(args.vdp1, args.frame) if args.vdp1 else None
    headers = load_headers(args.retail, args.repo, args.command)
    if args.face_texture_library:
        dgn = (args.retail / f"LEV{args.level:02d}.DGN").read_bytes()
        vram = (args.vdp1 / "vdp1-vram.bin").read_bytes()
        if len(vram) != 0x80000:
            raise ValueError("Unexpected VDP1 VRAM size")
        texture_verifier = FaceTextureVerifier(args.face_texture_library, dgn, vram, Face)
    nodes = load_scene_nodes(args.scene, args.dm_bin, args.scene_library, args.frame, args.root)
    # The direction is a vector at the address stored in the renderer context.
    directions = set()
    def get_direction(fields, r, read):
        ptr = read(int(r["r5"], 0) + 64, 4)
        directions.add(tuple(signed32(read(ptr + 4*i, 4)) for i in range(3)))
    load_commands(args.command, args.frame, get_direction)
    if len(directions) != 1:
        raise ValueError("Direction is not unique")
    direction = directions.pop()
    node_input = "".join(" ".join(str(x) for x in (n.address, n.mesh, *n.matrix)) + "\n" for n in nodes)
    projection = subprocess.run([str(args.projection_probe.resolve()), str(args.scene / "wram-hi.bin"),
                                 str(args.retail / f"LEV{args.level:02d}.DGN"), str(args.level),
                                 "--camera", *map(str, direction)],
                                input=node_input, text=True, capture_output=True, check=True)
    vertices, camera, normals, flags = ({} for _ in range(4))
    for line in projection.stdout.splitlines():
        tag, *values = line.split()
        node, mesh, entry, index, *rest = map(int, values)
        key = (mesh, entry, node, index)
        {"V": vertices, "C": camera, "N": normals, "F": flags}[tag][key] = tuple(rest)
    receipt = dict(line.split("=", 1) for line in
                   (args.visibility / "sh2-memory-read-trace-bundle.txt").read_text().splitlines()
                   if "=" in line)
    if receipt.get("bundle_complete") != "1" or any(
            receipt.get(k) != "0" for k in ("master_dropped", "slave_dropped")):
        raise ValueError("Incomplete visibility trace")
    write_receipt = dict(line.split("=", 1) for line in
                         (args.visibility / "sh2-memory-write-trace-bundle.txt").read_text().splitlines()
                         if "=" in line)
    if write_receipt.get("bundle_complete") != "1" or any(
            write_receipt.get(k) != "0" for k in ("master_dropped", "slave_dropped")):
        raise ValueError("Incomplete visibility write trace")
    reads = collections.defaultdict(list)
    with (args.visibility / "sh2-memory-read-register-snapshots.csv").open() as stream:
        for row in csv.DictReader(stream):
            if row["instruction_pc"] == "0x608ef82" and int(row["vdp1_frame"]) == args.frame:
                reads[row["sh2"]].append(row)
    for cpu, rows in reads.items():
        if len(rows) % 2:
            raise ValueError("Unpaired reads")
        for a,b in zip(rows[::2], rows[1::2]):
            if any(a[k] != b[k] for k in ("r5", "r7", "r8", "r10", "r11")):
                raise ValueError("Unpaired MAC")
        reads[cpu] = rows[::2]
    memory, observed, cursors = {}, collections.defaultdict(list), collections.Counter()
    def vector_at(ptr):
        return tuple(signed32(memory[ptr+4*i]) for i in range(3))
    with (args.visibility / "sh2-memory-write-trace.csv").open() as stream:
        for row in csv.DictReader(stream):
            cpu = row["sh2"]
            addr, value = int(row["address"], 0), int(row["value"], 0)
            if int(row["width"]) == 4:
                memory[addr] = value
            if row["instruction_pc"] != "0x608ef92" or int(row["vdp1_frame"]) != args.frame:
                continue
            i = cursors[cpu]
            if i >= len(reads[cpu]) or int(reads[cpu][i]["r7"], 0) != addr:
                continue
            r = reads[cpu][i]
            cursors[cpu] += 1
            try:
                normal = vector_at(int(r["r11"], 0))
                vertex = vector_at(int(r["r10"], 0))
            except KeyError:
                continue
            mac = int(r["mach"], 0) << 32 | int(r["macl"], 0)
            if sum(normal[j]*vertex[j] for j in range(2)) & ((1 << 64)-1) != mac:
                continue
            observed[(int(r["r5"], 0), int(r["r8"], 0))].append((normal, vertex, value))

    lib = ctypes.CDLL(str(args.library.resolve()))
    bind = lib.nexus_v1_scene_material_binding
    bind.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                     ctypes.c_size_t, ctypes.POINTER(ctypes.c_uint16)]
    fn = lib.nexus_v1_scene_projected_candidates
    fn.argtypes = [ctypes.POINTER(Receipt), ctypes.POINTER(Projection), ctypes.POINTER(State),
                   ctypes.POINTER(Output), ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
    bounds, writes = capture(args.bounds, args.frame, "0x608f37e")
    results, rw = capture(args.result, args.frame, "0x608f4d0")
    _, cw = capture(args.command, args.frame, "0x608f560")
    if writes != rw or writes != cw:
        raise ValueError("Captures have different staging writes")
    inputs, offsets = collections.defaultdict(list), {}
    stats = collections.Counter()

    def capture_input(fields, r, read):
        ptr = int(r["r9"], 0)
        matches = [h for h in headers if h[1] <= ptr < h[1]+h[2]*12 and (ptr-h[1]) % 12 == 0]
        if len(matches) != 1:
            inputs[r["sh2"]].append(None)
            return
        head, address, nf, level, entry, source, runtime = matches[0]
        if level != args.level:
            inputs[r["sh2"]].append(None)
            return
        if head not in offsets:
            base = ctypes.c_uint16()
            if not bind(source, len(source), runtime, len(runtime), nf, ctypes.byref(base)):
                raise ValueError("Material binding failed")
            offsets[head] = base.value
        row = source[ptr-address:ptr-address+12]
        if bytes(read(ptr+i, 1) for i in range(12)) != runtime[ptr-address:ptr-address+12]:
            raise ValueError("Runtime face differs from snapshot")
        ctx_address = int(r["r5"], 0)
        ctx = (U8 * 64)(*(read(ctx_address+i, 1) for i in range(64)))
        table_address = read(ctx_address+32, 4)
        descriptor = int(r["r3"], 0)
        offset = (fields.rotation_control & 0x7ff)*10
        if descriptor != table_address+offset:
            raise ValueError("Descriptor pointer mismatch")
        table = (U8 * (offset+8))()
        for i in range(8):
            table[offset+i] = read(descriptor+i, 1)
        inputs[r["sh2"]].append((row, offsets[head], read(int(r["r4"], 0)+44, 4),
                                  ctx, table, table_address, head, entry, ptr, read(int(r["r5"], 0) + 64, 4)))

    commands = load_commands(args.command, args.frame, capture_input)
    groups, current = collections.defaultdict(list), {}
    for cpu, pc, addr, value in writes:
        if pc == INITIAL[0]:
            group = {"base": addr, "initial": [], "final": [None]*4}
            groups[cpu].append(group)
            current[cpu] = group
        if cpu not in current:
            raise ValueError("Store without a staging record")
        group = current[cpu]
        slot = (addr-group["base"])//4
        if addr != group["base"]+slot*4 or not 0 <= slot < 4:
            raise ValueError("Store outside staging record")
        if pc in INITIAL:
            if slot != len(group["initial"]):
                raise ValueError("Unexpected initial store order")
            group["initial"].append(value)
        group["final"][slot] = value

    if not set(groups) == set(commands) == set(inputs) == set(bounds) == set(results):
        raise ValueError("Unpaired CPUs")
    for cpu, records in groups.items():
        if not len(records) == len(bounds[cpu]) == len(results[cpu]) == len(commands[cpu]) == len(inputs[cpu]):
            raise ValueError("Unpaired records")
        for group, bound, result, command, source in zip(records, bounds[cpu], results[cpu], commands[cpu], inputs[cpu]):
            if source is None:
                stats["unresolved"] += 1
                continue
            fields, _, actual, _ = command
            row, base, override, ctx, table, address, head, entry, face_ptr, direction_ptr = source
            if int(bound["r2"], 0) != group["base"] or int(result["r2"], 0) != group["base"]:
                raise ValueError("Staging pointer mismatch")
            indexes = [int.from_bytes(row[j:j+2], "big") for j in (0, 2, 4, 6)]
            instances = []
            for key, word in flags.items():
                mesh, source_entry, node, ordinal = key
                if mesh != head or source_entry != entry or ordinal != (face_ptr-next(h[1] for h in headers if h[0] == head))//12:
                    continue
                points = {i: vertices[(mesh, entry, node, i)] for i in indexes
                          if (mesh, entry, node, i) in vertices}
                if len(points) != len(set(indexes)) or any(p[0] & 0x18 != 0x18 for p in points.values()):
                    continue
                first = camera[(mesh, entry, node, indexes[0])][0:3]
                if not first[2]:
                    first = camera[(mesh, entry, node, indexes[1])][0:3]
                normal = normals[key]
                possible = observed[(face_ptr, direction_ptr)]
                if any(n == normal and v == first and f == word[0] for n,v,f in possible):
                    instances.append((node, points, word[0]))
            if len(instances) != 1:
                stats["instance_unresolved" if not instances else "instance_ambiguous"] += 1
                continue
            node, points, flag = instances[0]
            if [(points[i][1] << 16) | points[i][2] for i in indexes] != group["initial"]:
                stats["projection_mismatch"] += 1
                continue
            stats["visibility_bound"] += 1
            screen = (U16x2 * (max(points) + 1))()
            for index, (_, x, y) in points.items():
                screen[index] = U16x2(x, y)
            face = Face((ctypes.c_uint16 * 4)(*indexes), row[8], row[9], int.from_bytes(row[10:], "big"), 0)
            b = Bounds(*(signed32(int(bound[k], 0)) for k in ("r1", "r3", "r7", "r13")))
            # Supply a bounded single-face view of the independently matched
            # projected node to the same candidate assembler used for meshes.
            receipt = Receipt(vertex_count=len(screen), face_count=1,
                              source_identity_valid=1, valid=1)
            flag_word = ctypes.c_uint32(flag)
            projection_view = Projection(faces=ctypes.pointer(face), vertex_capacity=len(screen),
                                         face_capacity=1, screen=screen,
                                         projected_vertex_capacity=len(screen),
                                         flags=ctypes.pointer(flag_word), projected_face_capacity=1)
            state = State(b, override, base, None, 0, ctx, 64, table, len(table), address)
            out, count = Output(), ctypes.c_size_t()
            if not fn(ctypes.byref(receipt), ctypes.byref(projection_view), ctypes.byref(state),
                      ctypes.byref(out), 1, ctypes.byref(count)) or count.value != 1:
                raise ValueError("Native projected candidate failed")
            if out.path == 3:
                stats["culled"] += 1
            words = [getattr(out.texture.words, k) for k, _ in Words._fields_]
            exact = (out.path == 2 and list(out.texture.corners) == group["final"] and
                     out.texture.descriptor_index == (fields.rotation_control & 0x7ff) and
                     words == [actual.get(i) for i in range(5)])
            stats["exact" if exact else "mismatch"] += 1
            if exact and vdp1 is not None:
                kind = match_vdp1_face(vdp1, words, out.texture.corners)
                stats["vdp1_" + kind] += 1
                if texture_verifier and kind == "unique":
                    image, palette = texture_verifier.compare(face, words)
                    stats["face_image_" + image] += 1
                    if palette is not None:
                        stats["face_palette_match" if palette else "face_palette_different"] += 1
                if packet_fn and kind == "unique":
                    verify_vdp1_packet(vdp1, words, out.texture, packet_fn)
                    stats["packet_exact"] += 1
    print("Scene instance face candidates", dict(stats))
    return int(stats["exact"] < args.require_matches or stats["mismatch"] != 0 or
               (vdp1 is not None and (stats["vdp1_missing"] or stats["vdp1_ambiguous"])))


if __name__ == "__main__":
    raise SystemExit(main())
