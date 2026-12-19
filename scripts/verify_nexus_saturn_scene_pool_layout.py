#!/usr/bin/env python3
"""Compare the native Nexus pool layout with a pinned Saturn title snapshot."""
import argparse
import ctypes
import hashlib
from pathlib import Path


class Layout(ctypes.Structure):
    _fields_ = [("words", ctypes.c_uint16 * 7),
                ("pointers", ctypes.c_uint32 * 4),
                ("free_head", ctypes.c_uint32)]


def verified(path, size, digest):
    data = path.read_bytes()
    if len(data) != size or hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Unexpected size or SHA-256 for {path.name}")
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm_bin", type=Path)
    parser.add_argument("work_ram_high", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    dm = verified(args.dm_bin, 555144,
                  "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124")
    if hashlib.sha256(dm[0x730a8:0x7319c]).hexdigest() != (
            "89bd592143b7f67f599e1660c78cc5fb54798e75b7b2d31bf00536f3a2eb4f08"):
        raise ValueError("Pool initializer instruction bytes differ")
    ram = verified(args.work_ram_high, 0x100000,
                   "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39")
    word = lambda offset: int.from_bytes(ram[offset:offset + 2], "big")
    longword = lambda offset: int.from_bytes(ram[offset:offset + 4], "big")
    # The second source word is rounded up to four by SH-2. Its original
    # low two bits cannot be recovered from the retained pool state.
    header = ((word(0x9520c) - 4).to_bytes(2, "big") +
              word(0x95210).to_bytes(2, "big") +
              word(0x95214).to_bytes(2, "big") + bytes(6))
    function = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_scene_pool_layout
    function.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32,
                         ctypes.POINTER(Layout)]
    function.restype = ctypes.c_int
    result = Layout()
    if not function(header, len(header), longword(0x95200), ctypes.byref(result)):
        raise ValueError("Native layout rejected the captured dimensions")
    words = [word(0x9520c + i) for i in (0, 2, 4, 6, 8, 10, 24)]
    pointers = [longword(0x95228 + i * 8) for i in range(4)]
    if list(result.words) != words or list(result.pointers) != pointers or (
            result.free_head != longword(0x95248)):
        raise ValueError("Native layout differs from the captured pool")
    print("PASS: seven pool words, four pointers and free head match the title snapshot")


if __name__ == "__main__":
    main()
