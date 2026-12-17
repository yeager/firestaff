#!/usr/bin/env python3
"""Compare face material resolution with captured SH-2 state."""
import argparse
import collections
import ctypes
from pathlib import Path

from verify_nexus_ymir_scene_texture_command import load_commands


class Input(ctypes.Structure):
    _fields_ = [("node_override", ctypes.c_uint32), ("face_flags", ctypes.c_uint16),
                ("face_material", ctypes.c_uint16), ("remap_bytes", ctypes.POINTER(ctypes.c_uint8)),
                ("remap_size", ctypes.c_size_t)]


class Output(ctypes.Structure):
    _fields_ = [("material_control", ctypes.c_uint32)] + [
        (k, ctypes.c_uint16) for k in ("projection_mode", "state_pmod", "palette_mode",
                                      "replacement_flags", "replacement_material")] + [
        ("write_back", ctypes.c_int), ("continue_candidate", ctypes.c_int)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dumps", type=Path, required=True)
    parser.add_argument("--library", type=Path, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--require-matches", type=int, default=1)
    args = parser.parse_args()
    fn = ctypes.CDLL(str(args.library.resolve())).nexus_v1_scene_face_material
    fn.argtypes = [ctypes.POINTER(Input), ctypes.POINTER(Output)]
    stats = collections.Counter()

    def compare(fields, registers, read):
        node, face, stack = (int(registers[k], 0) for k in ("r4", "r9", "r14"))
        override = read(node+44, 4)
        flags, material = read(face+8, 2), read(face+10, 2)
        remap = None
        size = 0
        if not override and flags >> 14 == 1 and material & 0x800:
            offset = (material & 0x7ff) * 16
            size = offset + 10
            remap = (ctypes.c_uint8 * size)()
            for i in range(10):
                remap[offset+i] = read(0x060747a8+offset+i, 1)
        inp = Input(override, flags, material, remap, size)
        out = Output()
        if not fn(ctypes.byref(inp), ctypes.byref(out)):
            raise ValueError("Native material resolution failed")
        actual = (int(registers["r10"], 0), read(stack+44, 4),
                  fields.state_pmod, fields.palette_mode)
        expected = (out.material_control, out.projection_mode, out.state_pmod, out.palette_mode)
        stats["exact" if actual == expected else "mismatch"] += 1
        stats["override" if override else "remapped" if remap is not None else "direct"] += 1

    load_commands(args.dumps, args.frame, compare)
    print("Scene face materials", dict(stats))
    return int(stats["exact"] < args.require_matches or stats["mismatch"] != 0)


if __name__ == "__main__":
    raise SystemExit(main())
