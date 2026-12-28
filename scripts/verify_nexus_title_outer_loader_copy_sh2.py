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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("low", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    args = parser.parse_args()
    dm, low = args.dm.read_bytes(), args.low.read_bytes()
    if (hashlib.sha256(dm).hexdigest() != DM_SHA or len(low) != 0x100000 or
            hashlib.sha256(low).hexdigest() != LOW_SHA):
        raise ValueError("Source identity differs")
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="nexus-loader-", dir=args.scratch) as tmp:
        work = Path(tmp)
        (work / "native.c").write_text(
            '#include "nexus_v1_title_initial_angle.h"\n'
            '__attribute__((visibility("default"))) int run(const uint8_t *d,size_t n,'
            'uint8_t *r,size_t z,uint32_t m) {'
            'return nexus_v1_title_outer_loader_copy(d,n,r,z,m); }\n')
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


if __name__ == "__main__":
    main()
