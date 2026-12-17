#!/usr/bin/env python3
"""Compare the composed material and textured-face path with Ymir."""
import argparse
import collections
import ctypes
from pathlib import Path

from verify_nexus_ymir_scene_clip_face import INITIAL, capture, signed32
from verify_nexus_ymir_scene_texture_command import Words, load_commands
from verify_nexus_ymir_scene_texture_face import Bounds, Face, U16x2

U8 = ctypes.c_uint8
P8 = ctypes.POINTER(U8)


class MaterialInput(ctypes.Structure):
    _fields_ = [("node_override", ctypes.c_uint32), ("face_flags", ctypes.c_uint16),
                ("face_material", ctypes.c_uint16), ("remap_bytes", P8),
                ("remap_size", ctypes.c_size_t)]


class Material(ctypes.Structure):
    _fields_ = [("material_control", ctypes.c_uint32)] + [
        (k, ctypes.c_uint16) for k in ("projection_mode", "state_pmod", "palette_mode",
                                      "replacement_flags", "replacement_material")] + [
        ("write_back", ctypes.c_int), ("continue_candidate", ctypes.c_int)]


class Texture(ctypes.Structure):
    _fields_ = [("corners", ctypes.c_uint32 * 4), ("descriptor_index", ctypes.c_uint16),
                ("words", Words)]


class Input(ctypes.Structure):
    _fields_ = [("material", MaterialInput), ("face", ctypes.POINTER(Face)),
                ("screen", ctypes.POINTER(U16x2)), ("vertex_count", ctypes.c_size_t),
                ("bounds", Bounds), ("context_bytes", P8), ("context_size", ctypes.c_size_t),
                ("table_bytes", P8), ("table_size", ctypes.c_size_t), ("table_address", ctypes.c_uint32)]


class Output(ctypes.Structure):
    _fields_ = [("material", Material), ("path", ctypes.c_int), ("texture", Texture)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("bounds", "result", "command", "library"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--require-matches", type=int, default=1)
    args = parser.parse_args()
    bounds, writes = capture(args.bounds, args.frame, "0x608f37e")
    results, rw = capture(args.result, args.frame, "0x608f4d0")
    _, cw = capture(args.command, args.frame, "0x608f560")
    if writes != rw or writes != cw:
        raise ValueError("Captures have different staging writes")
    inputs = collections.defaultdict(list)

    def capture_input(fields, r, read):
        node, face, context = (int(r[k], 0) for k in ("r4", "r9", "r5"))
        override, flags, material = read(node+44, 4), read(face+8, 2), read(face+10, 2)
        remap = None
        if not override and flags >> 14 == 1 and material & 0x800:
            offset = (material & 0x7ff) * 16
            remap = (U8 * (offset+10))()
            for i in range(10):
                remap[offset+i] = read(0x060747a8+offset+i, 1)
        ctx = (U8 * 64)(*(read(context+i, 1) for i in range(64)))
        table_address = read(context+32, 4)
        offset = (fields.rotation_control & 0x7ff) * 10
        descriptor = int(r["r3"], 0)
        if descriptor != table_address + offset:
            raise ValueError("Descriptor pointer mismatch")
        table = (U8 * (offset+8))()
        for i in range(8):
            table[offset+i] = read(descriptor+i, 1)
        inputs[r["sh2"]].append((MaterialInput(override, flags, material, remap,
                                   len(remap) if remap is not None else 0), ctx, table, table_address))

    commands = load_commands(args.command, args.frame, capture_input)
    groups, current = collections.defaultdict(list), {}
    for cpu, pc, addr, value in writes:
        if pc == INITIAL[0]:
            group = {"base": addr, "initial": [], "final": [None] * 4}
            groups[cpu].append(group)
            current[cpu] = group
        if cpu not in current:
            raise ValueError("Store without a staging record")
        group = current[cpu]
        slot = (addr-group["base"]) // 4
        if addr != group["base"] + slot*4 or not 0 <= slot < 4:
            raise ValueError("Store outside staging record")
        if pc in INITIAL:
            if slot != len(group["initial"]):
                raise ValueError("Unexpected initial store order")
            group["initial"].append(value)
        group["final"][slot] = value

    fn = ctypes.CDLL(str(args.library.resolve())).nexus_v1_scene_face_candidate
    fn.argtypes = [ctypes.POINTER(Input), ctypes.POINTER(Output)]
    stats = collections.Counter()
    if not set(groups) == set(commands) == set(inputs) == set(bounds) == set(results):
        raise ValueError("Unpaired CPUs")
    for cpu, records in groups.items():
        if not len(records) == len(bounds[cpu]) == len(results[cpu]) == len(commands[cpu]) == len(inputs[cpu]):
            raise ValueError("Unpaired records")
        for group, bound, result, command, source in zip(records, bounds[cpu], results[cpu], commands[cpu], inputs[cpu]):
            fields, _, actual, _ = command
            material, ctx, table, address = source
            if int(bound["r2"], 0) != group["base"] or int(result["r2"], 0) != group["base"]:
                raise ValueError("Staging pointer mismatch")
            screen = (U16x2 * 4)(*(U16x2(w >> 16, w & 0xffff) for w in group["initial"]))
            face = Face((ctypes.c_uint16 * 4)(0, 1, 2, 3), 0, 0, 0, 0)
            b = Bounds(*(signed32(int(bound[k], 0)) for k in ("r1", "r3", "r7", "r13")))
            inp = Input(material, ctypes.pointer(face), screen, 4, b, ctx, 64, table, len(table), address)
            out = Output()
            if not fn(ctypes.byref(inp), ctypes.byref(out)):
                raise ValueError("Native candidate failed")
            words = [getattr(out.texture.words, k) for k, _ in Words._fields_]
            exact = (out.path == 2 and list(out.texture.corners) == group["final"] and
                     out.texture.descriptor_index == (fields.rotation_control & 0x7ff) and
                     words == [actual.get(i) for i in range(5)])
            stats["exact" if exact else "mismatch"] += 1
    print("Scene face candidates", dict(stats))
    return int(stats["exact"] < args.require_matches or stats["mismatch"] != 0)


if __name__ == "__main__":
    raise SystemExit(main())
