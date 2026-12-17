#!/usr/bin/env python3
"""Verify the renderer context and descriptor binding against SH-2 reads."""
import argparse
import collections
import ctypes
from pathlib import Path

from verify_nexus_ymir_scene_texture_command import Fields, load_commands


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dumps", type=Path, required=True)
    parser.add_argument("--library", type=Path, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--require-matches", type=int, default=1)
    args = parser.parse_args()
    fn = ctypes.CDLL(str(args.library.resolve())).nexus_v1_scene_texture_context
    fn.argtypes = [ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t,
                   ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t,
                   ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32,
                   ctypes.c_uint32, ctypes.POINTER(Fields)]
    stats = collections.Counter()

    def compare(expected, registers, read):
        context = int(registers["r5"], 0)
        descriptor = int(registers["r3"], 0)
        table = read(context + 32, 4)
        offset = (expected.rotation_control & 0x7ff) * 10
        if descriptor != table + offset:
            raise ValueError("Descriptor pointer does not match context table")
        # Only the selected descriptor is needed for this comparison.
        context_bytes = (ctypes.c_uint8 * 64)(*(read(context+i, 1) for i in range(64)))
        table_bytes = (ctypes.c_uint8 * (offset + 8))()
        for i in range(8):
            table_bytes[offset+i] = read(descriptor+i, 1)
        out = Fields()
        if not fn(context_bytes, 64, table_bytes, len(table_bytes), table,
                  expected.rotation_control, expected.state_pmod, expected.palette_mode,
                  ctypes.byref(out)):
            raise ValueError("Native context resolution failed")
        stats["exact" if bytes(out) == bytes(expected) else "mismatch"] += 1

    load_commands(args.dumps, args.frame, compare)
    print("Scene texture context", dict(stats))
    return int(stats["exact"] < args.require_matches or stats["mismatch"] != 0)


if __name__ == "__main__":
    raise SystemExit(main())
