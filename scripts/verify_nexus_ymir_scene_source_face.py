#!/usr/bin/env python3
"""Compare source-face candidates with captured Ymir textured commands."""
import argparse
import collections
import ctypes
from pathlib import Path

from verify_nexus_ymir_scene_clip_face import INITIAL, capture, signed32
from verify_nexus_ymir_scene_face_candidate import Output, U8, P8
from verify_nexus_ymir_scene_material_binding import load_headers
from verify_nexus_ymir_scene_texture_command import Words, load_commands
from verify_nexus_ymir_scene_texture_face import Bounds, Face, U16x2


class Input(ctypes.Structure):
    _fields_ = [("face", ctypes.POINTER(Face)), ("screen", ctypes.POINTER(U16x2)),
                ("vertex_count", ctypes.c_size_t), ("bounds", Bounds),
                ("node_override", ctypes.c_uint32), ("material_base", ctypes.c_uint16),
                ("remap_bytes", P8), ("remap_size", ctypes.c_size_t),
                ("context_bytes", P8), ("context_size", ctypes.c_size_t),
                ("table_bytes", P8), ("table_size", ctypes.c_size_t), ("table_address", ctypes.c_uint32)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("bounds", "result", "command", "retail", "repo", "library"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--require-matches", type=int, default=1)
    args = parser.parse_args()
    headers = load_headers(args.retail, args.repo, args.command)
    lib = ctypes.CDLL(str(args.library.resolve()))
    bind = lib.nexus_v1_scene_material_binding
    bind.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                     ctypes.c_size_t, ctypes.POINTER(ctypes.c_uint16)]
    fn = lib.nexus_v1_scene_source_face
    fn.argtypes = [ctypes.POINTER(Input), ctypes.POINTER(Output)]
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
        head, address, nf, _, _, source, runtime = matches[0]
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
                                  ctx, table, table_address))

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
            row, base, override, ctx, table, address = source
            if int(bound["r2"], 0) != group["base"] or int(result["r2"], 0) != group["base"]:
                raise ValueError("Staging pointer mismatch")
            screen = (U16x2 * 4)(*(U16x2(w >> 16, w & 0xffff) for w in group["initial"]))
            face = Face((ctypes.c_uint16 * 4)(0,1,2,3), row[8], row[9], int.from_bytes(row[10:], "big"), 0)
            b = Bounds(*(signed32(int(bound[k], 0)) for k in ("r1", "r3", "r7", "r13")))
            inp = Input(ctypes.pointer(face), screen, 4, b, override, base, None, 0,
                        ctx, 64, table, len(table), address)
            out = Output()
            if not fn(ctypes.byref(inp), ctypes.byref(out)):
                raise ValueError("Native source candidate failed")
            words = [getattr(out.texture.words, k) for k, _ in Words._fields_]
            exact = (out.path == 2 and list(out.texture.corners) == group["final"] and
                     out.texture.descriptor_index == (fields.rotation_control & 0x7ff) and
                     words == [actual.get(i) for i in range(5)])
            stats["exact" if exact else "mismatch"] += 1
    print("Scene source face candidates", dict(stats))
    return int(stats["exact"] < args.require_matches or stats["mismatch"] != 0)


if __name__ == "__main__":
    raise SystemExit(main())
