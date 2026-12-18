#!/usr/bin/env python3
"""Exercise the actual Theron loaded-entry dispatcher with original Track 02 code.

The flat bus and stack are constructed instruction-level inputs. Unused external
owners abort if called. No game bytes are written to disk.
"""
import argparse
import ctypes as C
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys
import tempfile

TRACK = {"jp": (8102640, "b7afb338ad31be1025b53f9aff12d73a"),
         "us": (8104992, "f23601102138f87c33025877767ebf76")}


class Cpu(C.Structure):
    _fields_ = [("pc", C.c_uint16), ("a", C.c_uint8), ("x", C.c_uint8),
                ("y", C.c_uint8), ("p", C.c_uint8), ("sp", C.c_uint8)]


def build(args, work):
    shim = r"""
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include LOADED_SOURCE
bool theron_v1_scene_cold_bus_read(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ *v=b->storage.main_ram[a]; return true; }
bool theron_v1_scene_cold_bus_write(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ b->storage.main_ram[a]=v; return true; }
bool theron_v1_scene_cold_bus_set_mpr(TheronV1SceneColdMappedBus *b,unsigned p,uint8_t v)
{ if(p>=8) return false; b->mpr[p]=v; return true; }
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
int dispatch(uint8_t *mem,TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t *mpr)
{
    TheronV1SceneColdMappedBus b={0}; b.bound=true; b.storage.main_ram=mem;
    memcpy(b.mpr,mpr,8);
    int r=theron_v1_native_loaded_entry_step(&b,cpu,cycles);
    memcpy(mpr,b.mpr,8);
    return r;
}
""".replace("LOADED_SOURCE", json.dumps(str(args.loaded_source.resolve())))
    src, obj = work / "shim.c", work / "shim.o"
    src.write_text(shim)
    cc = shlex.split(args.cc)
    flags = shlex.split(args.cflags)
    subprocess.run(cc + ["-std=c11", "-O1", "-fPIC", "-I", str(args.include.resolve())] +
                   flags + ["-c", str(src), "-o", str(obj)], check=True)
    boot_obj = work / "boot.o"
    subprocess.run(cc + ["-std=c11", "-O1", "-fPIC", "-I", str(args.include.resolve())] +
                   flags + ["-c", str(args.boot_source.resolve()), "-o", str(boot_obj)], check=True)
    objects = [str(obj), str(boot_obj)]
    symbols = subprocess.check_output(["nm", "-u", *objects], text=True)
    defined = subprocess.check_output(["nm", "-g", *objects], text=True)
    missing = set(re.findall(r"(?m)\b_?(theron_[A-Za-z0-9_]+)$", symbols))
    provided = set(re.findall(r"(?m)\b[TRDBS] _?(theron_[A-Za-z0-9_]+)$", defined))
    names = sorted(missing - provided)
    stub = work / "unused.c"
    stub.write_text("#include <stdlib.h>\n#include <stdio.h>\n" + "".join(
        f'void {name}(void) {{ fputs("{name}\\n",stderr); abort(); }}\n' for name in names))
    lib = work / ("dispatch.dylib" if sys.platform == "darwin" else "dispatch.so")
    mode = "-dynamiclib" if sys.platform == "darwin" else "-shared"
    subprocess.run(cc + [mode, "-fPIC", *objects, str(stub), "-o", str(lib)], check=True)
    dll = C.CDLL(str(lib))
    dll.dispatch.argtypes = [C.POINTER(C.c_uint8), C.POINTER(Cpu),
                             C.POINTER(C.c_uint), C.POINTER(C.c_uint8)]
    dll.dispatch.restype = C.c_int
    return dll


def verify(dll, track, jp):
    start = ((224 if jp else 225) + 0x3e7) * 2048
    image = bytearray(65536)
    image[0x4000:0x8000] = bytes(track[(a // 2048) * 2352 + 16 + a % 2048]
                                 for a in range(start, start + 16384))
    entry, init, scale, flags, poll = ((0x7c80, 0x7ce3, 0x7dbf, 0x75b2, 0x755f)
        if jp else (0x7c7e, 0x7ce1, 0x7dbd, 0x75b0, 0x755d))
    assert image[entry + 3:entry + 5] == bytes.fromhex("f0 53")
    assert image[init + 24:init + 27] == bytes((0x20, scale & 255, scale >> 8))
    assert image[scale:scale + 4] == bytes.fromhex("64 fe 64 ff")
    assert image[poll + 58:poll + 60] == bytes.fromhex("44 1e")
    assert poll + 60 + 0x1e == flags + 7
    root = [0x432a, 0x856d, 0x42bc, 0x429c, 0x4d60, 0x401d]
    boot = [0x432a, 0xba6c, 0x42bc, 0x429c, 0x4d60]
    count = 0

    def setup(pc, frames, p=0):
        mem = image.copy()
        for i, word in enumerate(frames):
            mem[0x2100 | ((0xe0 + 1 + i * 2) & 255)] = word & 255
            mem[0x2100 | ((0xe0 + 2 + i * 2) & 255)] = word >> 8
        mem[0x20fe] = 0x55
        return mem, Cpu(pc, 0x55, 0x12, 3, p, 0xe0), (C.c_uint8 * 8)(0xff, 0xf8, 0x80, 0x81, 0x69, 0x6a, 0x6b, 0)

    def call(mem, cpu, mpr):
        n = C.c_uint(999)
        result = dll.dispatch((C.c_uint8 * 65536).from_buffer(mem), C.byref(cpu), C.byref(n), mpr)
        return result, n.value

    def rejected(pc, frames):
        nonlocal count
        mem, cpu, mpr = setup(pc, frames)
        before, state, mapping = mem.copy(), bytes(cpu), list(mpr)
        result, cycles = call(mem, cpu, mpr)
        assert result != 0 and mem == before and bytes(cpu) == state and list(mpr) == mapping and cycles == 999, (hex(pc), frames, result)
        count += 1

    # Both callers share the same scale instructions and immediate return frame.
    for outer in ([init + 26, (0x7e3e if jp else 0x7e3c)] + boot,
                  [init + 26, entry + 7] + root,
                  [init + 26, entry + 7, poll + 57] + root):
        mem, cpu, mpr = setup(scale, outer)
        result, cycles = call(mem, cpu, mpr)
        assert result == 0 and cycles == 4 and cpu.pc == scale + 2 and mem[0x20fe] == 0, (outer, result)
        count += 1
    other = 0x7c85 if jp else 0x7c87
    rejected(scale, [init + 26, other] + root)
    rejected(scale, [init + 26, entry + 7] + boot)
    rejected(scale, [init + 26, (0x7e3c if jp else 0x7e3e)] + boot)
    rejected(scale, [init + 26, entry + 7, 0x432a, 0x856d, 0x42bd, 0x429c, 0x4d60])

    # The JP BNE shares its address with the US JSR.
    for p in (0, 2):
        pc = entry + 3
        mem, cpu, mpr = setup(pc, root, p)
        result, cycles = call(mem, cpu, mpr)
        assert result == 0 and cpu.pc == entry + (88 if p & 2 else 5) and cycles == (4 if p & 2 else 2), (hex(pc), p, result)
        count += 1
    mem, cpu, mpr = setup(entry + 5, root)
    result, cycles = call(mem, cpu, mpr)
    assert result == 0 and cpu.pc == init and cycles == 7
    assert mem[0x21df] == ((entry + 7) & 255) and mem[0x21e0] == ((entry + 7) >> 8)
    count += 1
    rejected(entry + 5, [0x432a, 0x856d, 0x42bd, 0x429c, 0x4d60])

    # Poll's JSR to the set entry, before and after the PHA.
    for frames in ([poll + 59] + root, [entry + 19] + root,
                   [entry + 19, poll + 57] + root):
        mem, cpu, mpr = setup(flags + 7, frames)
        result, cycles = call(mem, cpu, mpr)
        assert result == 0 and cpu.pc == flags + 8 and cpu.sp == 0xdf and cycles == 3 and mem[0x21e0] == 0x55, (frames, result, hex(cpu.pc), cpu.sp, cycles)
        result, cycles = call(mem, cpu, mpr)
        assert result == 0 and cpu.pc == flags + 10 and cpu.x == 1 and cycles == 2
        count += 2
    rejected(flags + 7, [(0x7598 if jp else 0x759a)] + root)
    rejected(flags + 7, [poll + 59, 0x432a, 0x856d, 0x42bd, 0x429c, 0x4d60])
    print(f"{'jp' if jp else 'us'}: {count} actual dispatcher checks passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("track", "loaded-source", "boot-source", "include"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--edition", choices=TRACK, required=True)
    parser.add_argument("--cc", default=os.environ.get("CC", "cc"))
    parser.add_argument("--cflags", default=os.environ.get("CFLAGS", ""))
    parser.add_argument("--build-root", type=Path)
    args = parser.parse_args()
    size, md5 = TRACK[args.edition]
    if args.track.stat().st_size != size:
        parser.error("unexpected Track 02 size")
    track = args.track.read_bytes()
    if hashlib.md5(track).hexdigest() != md5:
        parser.error("Track 02 does not match the pinned original")
    with tempfile.TemporaryDirectory(prefix="theron-dispatch-", dir=args.build_root) as tmp:
        verify(build(args, Path(tmp)), track, args.edition == "jp")


if __name__ == "__main__":
    main()
