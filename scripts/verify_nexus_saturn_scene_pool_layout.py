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
    parser.add_argument("--relocated-work-ram", type=Path)
    args = parser.parse_args()
    dm = verified(args.dm_bin, 555144,
                  "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124")
    if hashlib.sha256(dm[0x730a8:0x7319c]).hexdigest() != (
            "89bd592143b7f67f599e1660c78cc5fb54798e75b7b2d31bf00536f3a2eb4f08"):
        raise ValueError("Pool initializer instruction bytes differ")
    if args.relocated_work_ram:
        relocated = verified(args.relocated_work_ram, 0x100000,
            "58fe3672bf632710c980f17615672ef265ebd67f388c89769e377e2100d87fda")
        # DM.BIN loads at 06010000. High WRAM starts at 06000000.
        if dm[0x730a8:0x73268] != relocated[0x830a8:0x83268]:
            raise ValueError("Relocated pool initializer differs from DM.BIN")
        print("PASS: initializer at 060830a8 matches relocated retail bytes")
    ram = verified(args.work_ram_high, 0x100000,
                   "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39")
    word = lambda offset: int.from_bytes(ram[offset:offset + 2], "big")
    longword = lambda offset: int.from_bytes(ram[offset:offset + 4], "big")
    # The title caller loads the header and initializer addresses from
    # PC-relative literals at 0601166e/70 and calls through R3 at 06011672.
    for offset, expected in ((0x166e, 0xd434), (0x1670, 0xd334),
                             (0x1672, 0x430b), (0x1674, 0x0009)):
        if int.from_bytes(dm[offset:offset + 2], "big") != expected:
            raise ValueError("Title pool caller instruction differs")
    if (int.from_bytes(dm[0x1740:0x1744], "big"),
        int.from_bytes(dm[0x1744:0x1748], "big")) != (0x060494e8, 0x060830a8):
        raise ValueError("Title pool caller literals differ")
    header = dm[0x394e8:0x394e8 + 36]
    library = ctypes.CDLL(str(args.native_library.resolve()))
    resolve = library.nexus_v1_scene_title_pool_header
    resolve.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                        ctypes.POINTER(ctypes.c_void_p), ctypes.POINTER(ctypes.c_size_t)]
    resolve.restype = ctypes.c_int
    image = ctypes.create_string_buffer(dm)
    pointer, length = ctypes.c_void_p(), ctypes.c_size_t()
    if not resolve(image, len(dm), 1, ctypes.byref(pointer), ctypes.byref(length)) or (
            length.value != 36 or pointer.value != ctypes.addressof(image) + 0x394e8 or
            ctypes.string_at(pointer, length.value) != header):
        raise ValueError("Native title header resolution differs")
    if resolve(image, len(dm), 0, ctypes.byref(pointer), ctypes.byref(length)) or (
            pointer.value != ctypes.addressof(image) + 0x394e8 or length.value != 36):
        raise ValueError("Unverified source was accepted or outputs changed")
    image[0x166e] = b"\x00"
    if resolve(image, len(dm), 1, ctypes.byref(pointer), ctypes.byref(length)) or (
            pointer.value != ctypes.addressof(image) + 0x394e8 or length.value != 36):
        raise ValueError("Modified caller was accepted or outputs changed")
    function = library.nexus_v1_scene_pool_layout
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
