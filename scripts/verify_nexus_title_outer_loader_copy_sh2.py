#!/usr/bin/env python3
"""Compare the outer loader's mode-two copy with retail SH-2 execution."""
import argparse
import ctypes
import hashlib
from pathlib import Path
import subprocess
import tempfile

from verify_nexus_title_loader_copy_sh2 import CopyMachine, DM_SHA, LOW

LOW_SHA = "af206e44b6270d1aebb104e5e67e78930012a8f2a7e0d26514b0ac1ffe84c8cb"
HIGH_SHA = "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39"


class LoaderMachine(CopyMachine):
    def __init__(self, dm, low, high):
        super().__init__(dm, low)
        self.high = high

    def read(self, address, size):
        if address == 0x060792ac and size == 4:
            return int.from_bytes(self.high[0x792ac:0x792b0], "big")
        return super().read(address, size)

    def plain(self, pc):
        op = self.read(pc, 2)
        if op >> 8 == 0x88:
            self.t = self.r[0] == (op & 255)
        elif op == 0x8441:
            self.r[0] = self.read(self.r[4] + 1, 1)
        elif op >> 8 == 0x80:
            self.write(self.r[(op >> 4) & 15] + (op & 15), 1, self.r[0])
        else:
            super().plain(pc)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("low", type=Path)
    parser.add_argument("high", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    args = parser.parse_args()
    dm, low, high = args.dm.read_bytes(), args.low.read_bytes(), args.high.read_bytes()
    if (hashlib.sha256(dm).hexdigest() != DM_SHA or len(low) != 0x100000 or
            hashlib.sha256(low).hexdigest() != LOW_SHA or len(high) != 0x100000 or
            hashlib.sha256(high).hexdigest() != HIGH_SHA):
        raise ValueError("Source identity differs")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-loader-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_initial_angle.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d,size_t n,'
            'uint8_t *r,size_t z,uint32_t m) {'
            'return nexus_v1_title_outer_loader_copy(d,n,r,z,m); }\n'
            '__attribute__((visibility("default"))) int prepare(const uint8_t *d,size_t n,'
            'uint8_t *h,size_t hs,uint8_t *l,size_t ls,uint32_t m,'
            'Nexus_V1_TitleLoaderCall cb,void *ctx,uint32_t *target) {'
            'return nexus_v1_title_outer_loader_prepare(d,n,h,hs,l,ls,m,cb,ctx,target); }\n')
        subprocess.run(["cc", "-shared", "-fPIC", "-fvisibility=hidden",
                        "-ffunction-sections", "-Wl,--gc-sections", "-I", str(root / "include"),
                        str(work / "native.c"),
                        str(root / "src/nexus/nexus_v1_title_initial_angle.c"),
                        "-o", str(work / "native.so")], check=True)
        native = ctypes.CDLL(str(work / "native.so")).run
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                           ctypes.c_size_t, ctypes.c_uint32]
        source = ctypes.create_string_buffer(dm)
        for length in (0, 1, 0x8005, 0x9000, 0xfffffffc, 0xffffffff):
            seed = bytearray(low)
            seed[0x4000:0x4004] = length.to_bytes(4, "big")
            m = CopyMachine(dm, seed)
            m.r[15] = LOW + 0xff000
            pc = m.run(0x0601f406, {0x0601f414})
            m.plain(pc+2)
            if (m.r[4], m.r[5], m.r[6]) != (LOW+0xc000, LOW+0x4000,
                                            (length+4) & 0xffffffff):
                raise ValueError("Copy arguments differ")
            destination, origin, count = m.r[4:7]
            m = CopyMachine(dm, seed)  # Exclude the caller's stack write.
            m.copy(destination, origin, count)
            result = (ctypes.c_ubyte * len(seed)).from_buffer_copy(seed)
            if not native(source, len(dm), result, len(seed), 2) or bytes(result) != m.low:
                raise ValueError(f"Copy mismatch at length {length:#x}")
        seed = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
        if not native(source, len(dm), seed, len(low), 1) or bytes(seed) != low:
            raise ValueError("Non-copy mode changed RAM")
        seed[0x4000:0x4004] = b"\xff\xff\xff\xf0"
        before = bytes(seed)
        if native(source, len(dm), seed, len(low), 2) or bytes(seed) != before:
            raise ValueError("Out-of-range copy changed RAM")
        print("PASS: outer loader copy, non-copy mode and bounds")
        callback_type = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.c_uint32,
                                         ctypes.c_void_p, ctypes.c_void_p)
        prepare = ctypes.CDLL(str(work / "native.so")).prepare
        prepare.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                            ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32,
                            callback_type, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
        for mode in (1, 3):
            m = LoaderMachine(dm, low, high)
            m.r[14] = mode
            m.r[15] = LOW + 0xff000
            pc = m.run(0x0601f418, {0x0601f42a, 0x0601f42e})
            invalid = pc == 0x0601f42a
            if invalid:
                # The error handler's final stores initialize the header.
                m.run(0x0601f53a, {0x0601f552})
            # The hardware initializer is an external call. Its no-change
            # outcome leaves the pointer and header available to the caller.
            m.run(0x0601f432, {0x0601f440})
            calls = []

            @callback_type
            def initialize(_ctx, address, _high, _low):
                calls.append(address)
                if address == 0x0601f50e:
                    ptr = int.from_bytes(ctypes.string_at(_high + 0x792ac, 4), "big")
                    offset = ptr - LOW
                    ctypes.memmove(_low + offset + 4, b"Ld", 2)
                    ctypes.memset(_low + offset, 0, 4)
                    ctypes.memset(_low + offset + 8, 0, 4)
                return 1

            h = (ctypes.c_ubyte * len(high)).from_buffer_copy(high)
            l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
            target = ctypes.c_uint32()
            if (not prepare(source, len(dm), h, len(h), l, len(l), mode, initialize,
                            None, ctypes.byref(target)) or
                    calls != ([0x0601f50e] if invalid else []) + [0x0601f2d8] or
                    target.value != 0x00200010 or bytes(l) != m.low or bytes(h) != high):
                raise ValueError("Outer loader preparation differs")
        print("PASS: outer loader header and tail transfer")
        for fail in (True, False):
            h = (ctypes.c_ubyte * len(high)).from_buffer_copy(high)
            l = (ctypes.c_ubyte * len(low)).from_buffer_copy(low)
            target = ctypes.c_uint32(0xffffffff)

            @callback_type
            def rebind(_ctx, address, hp, _lp):
                if address == 0x0601f50e:
                    return 1
                if address != 0x0601f2d8:
                    return 0
                ctypes.memmove(hp + 0x792ac, (LOW + 0x100).to_bytes(4, "big"), 4)
                return int(not fail)

            ok = prepare(source, len(dm), h, len(h), l, len(l), 3, rebind, None,
                         ctypes.byref(target))
            if fail:
                if ok or bytes(h) != high or bytes(l) != low or target.value != 0xffffffff:
                    raise ValueError("Failed initialization published state")
            elif (not ok or target.value != 0x00200010 or
                  bytes(l)[0x108:0x10c] != (3).to_bytes(4, "big")):
                raise ValueError("Reloaded header pointer was not used")
        print("PASS: loader rollback and reloaded header pointer")


if __name__ == "__main__":
    main()
