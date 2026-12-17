#!/usr/bin/env python3
"""Compare the composed textured-face candidate with Ymir SH-2 stores."""
import argparse
import collections
import ctypes
from pathlib import Path

from verify_nexus_ymir_scene_clip_face import INITIAL, capture, signed32
from verify_nexus_ymir_scene_texture_command import Words, load_commands


class Face(ctypes.Structure):
    _fields_ = [("vertex_indexes", ctypes.c_uint16 * 4), ("flags", ctypes.c_uint8),
                ("raw_byte_9", ctypes.c_uint8), ("fill_selector", ctypes.c_uint16),
                ("triangle", ctypes.c_int)]


class Bounds(ctypes.Structure):
    _fields_ = [(k, ctypes.c_int16) for k in ("left", "right", "top", "bottom")]


U16x2 = ctypes.c_uint16 * 2
U16x4 = ctypes.c_uint16 * 4


class Input(ctypes.Structure):
    _fields_ = [("face", ctypes.POINTER(Face)), ("screen", ctypes.POINTER(U16x2)),
                ("vertex_count", ctypes.c_size_t), ("bounds", Bounds)] + [
                    (k, ctypes.c_uint32) for k in ("material_control", "state_pmod",
                        "context_pmod", "palette_mode", "colour_base")] + [
                ("descriptors", ctypes.POINTER(U16x4)), ("descriptor_count", ctypes.c_size_t)]


class Output(ctypes.Structure):
    _fields_ = [("corners", ctypes.c_uint32 * 4), ("descriptor_index", ctypes.c_uint16),
                ("words", Words)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("bounds", "result", "command", "library"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--require-matches", type=int, default=1)
    args = parser.parse_args()
    bounds, writes = capture(args.bounds, args.frame, "0x608f37e")
    results, result_writes = capture(args.result, args.frame, "0x608f4d0")
    command_reads, command_writes = capture(args.command, args.frame, "0x608f560")
    if writes != result_writes or writes != command_writes:
        raise ValueError("Captures have different staging writes")
    commands = load_commands(args.command, args.frame)
    groups, current = collections.defaultdict(list), {}
    for cpu, pc, addr, value in writes:
        if pc == INITIAL[0]:
            group = {"base": addr, "initial": [], "final": [None] * 4}
            groups[cpu].append(group)
            current[cpu] = group
        if cpu not in current:
            raise ValueError("Store without a staging record")
        group = current[cpu]
        slot = (addr - group["base"]) // 4
        if addr != group["base"] + slot * 4 or not 0 <= slot < 4:
            raise ValueError("Store outside staging record")
        if pc in INITIAL:
            if slot != len(group["initial"]):
                raise ValueError("Unexpected initial store order")
            group["initial"].append(value)
        group["final"][slot] = value

    fn = ctypes.CDLL(str(args.library.resolve())).nexus_v1_scene_texture_face
    fn.argtypes = [ctypes.POINTER(Input), ctypes.POINTER(Output)]
    stats = collections.Counter()
    if set(groups) != set(commands) or set(groups) != set(bounds) or set(groups) != set(results):
        raise ValueError("Unpaired CPUs")
    for cpu, records in groups.items():
        if not len(records) == len(bounds[cpu]) == len(results[cpu]) == len(commands[cpu]) == len(command_reads[cpu]):
            raise ValueError("Unpaired records")
        for group, bound, result, command in zip(records, bounds[cpu], results[cpu], commands[cpu]):
            fields, command_read, actual, _ = command
            if int(bound["r2"], 0) != group["base"] or int(result["r2"], 0) != group["base"]:
                raise ValueError("Staging pointer mismatch")
            material = int(result["r10"], 0)
            control = int(result["r13"], 0)
            if (control ^ material) != fields.rotation_control:
                raise ValueError("Material control mismatch")
            b = Bounds(*(signed32(int(bound[k], 0)) for k in ("r1", "r3", "r7", "r13")))
            # Compact view of the four captured screen words and the resolved
            # descriptor. Their original ownership is verified separately.
            screen = (U16x2 * 4)(*(U16x2(w >> 16, w & 0xffff) for w in group["initial"]))
            face = Face((ctypes.c_uint16 * 4)(0, 1, 2, 3), 0, 0, 0, 0)
            index = fields.rotation_control & 0x7ff
            descriptors = (U16x4 * (index + 1))()
            descriptors[index] = U16x4(*fields.descriptor)
            inp = Input(ctypes.pointer(face), screen, 4, b, material, fields.state_pmod,
                        fields.context_pmod, fields.palette_mode, fields.colour_base,
                        descriptors, index + 1)
            out = Output()
            if not fn(ctypes.byref(inp), ctypes.byref(out)):
                raise ValueError("Native candidate failed")
            expected_words = [actual.get(i) for i in range(5)]
            words = [getattr(out.words, k) for k, _ in Words._fields_]
            exact = list(out.corners) == group["final"] and out.descriptor_index == index and words == expected_words
            stats["exact" if exact else "mismatch"] += 1
    print("Scene textured face candidates", dict(stats))
    return int(stats["exact"] < args.require_matches or stats["mismatch"] != 0)


if __name__ == "__main__":
    raise SystemExit(main())
