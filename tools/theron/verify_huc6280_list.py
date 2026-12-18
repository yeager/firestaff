#!/usr/bin/env python3
"""Compare bounded Theron list owners against a HuC6280 subset model.

Requires a user-supplied original Track 02 and Firestaff source. The flat bus
is a test shim, not a model of the machine. CPU/stack inputs are constructed
instruction-level test vectors, not captured gameplay state. No media is
extracted to disk. The temporary shared library is removed on exit.
"""
import argparse
import ctypes as C
import hashlib
import os
from pathlib import Path
import random
import re
import shlex
import subprocess
import sys
import tempfile

TRACK_SIZE = {"jp": 8102640, "us": 8104992}
TRACK_MD5 = {"jp": "b7afb338ad31be1025b53f9aff12d73a",
             "us": "f23601102138f87c33025877767ebf76"}
OPS = {0xc2: ("CLY", 1, 2), 0xd1: ("CMP (zp),Y", 2, 7),
       0xf0: ("BEQ", 2, 2), 0xc8: ("INY", 1, 2),
       0xc6: ("DEC zp", 2, 6), 0xd0: ("BNE", 2, 2),
       0x98: ("TYA", 1, 2), 0x18: ("CLC", 1, 2),
       0x65: ("ADC zp", 2, 4), 0x85: ("STA zp", 2, 4),
       0x62: ("CLA", 1, 2), 0x60: ("RTS", 1, 7),
       0x00: ("BRK", 1, 8), 0xa0: ("LDY #", 2, 2),
       0x82: ("CLX", 1, 2), 0xbd: ("LDA abs,X", 3, 5),
       0x9d: ("STA abs,X", 3, 5), 0xe8: ("INX", 1, 2),
       0x88: ("DEY", 1, 2), 0x9c: ("STZ abs", 3, 5)}

class CPU(C.Structure):
    _fields_ = [("pc", C.c_uint16), ("a", C.c_uint8), ("x", C.c_uint8),
                ("y", C.c_uint8), ("p", C.c_uint8), ("sp", C.c_uint8)]

def state(c):
    return c.pc, c.a, c.x, c.y, c.p, c.sp

def nz(c, v):
    c.p = (c.p & ~0x82) | (v & 0x80) | (2 if v == 0 else 0)

def decode(mem, pc):
    op = mem[pc]
    if op not in OPS:
        raise ValueError(f"unsupported opcode {op:02x} at {pc:04x}")
    name, size, cycles = OPS[op]
    arg = mem[(pc + 1) & 65535] if size > 1 else 0
    if size == 3:
        arg |= mem[(pc + 2) & 65535] << 8
    target = None
    if op in (0xf0, 0xd0):
        target = (pc + 2 + (arg if arg < 128 else arg - 256)) & 65535
    return op, name, size, cycles, arg, target

def reference(mem, c):
    op, _, size, cycles, arg, target = decode(mem, c.pc)
    c.pc = (c.pc + size) & 65535
    zp = lambda z: 0x2000 | (z & 255)
    if op == 0xc2:
        c.y = 0
    elif op == 0xd1:
        ptr = mem[zp(arg)] | (mem[zp(arg + 1)] << 8)
        v = mem[(ptr + c.y) & 65535]
        c.p = (c.p & ~1) | int(c.a >= v)
        nz(c, (c.a - v) & 255)
    elif op in (0xf0, 0xd0):
        if bool(c.p & 2) == (op == 0xf0):
            c.pc = target
            cycles += 2
    elif op == 0xc8:
        c.y = (c.y + 1) & 255
        nz(c, c.y)
    elif op == 0xc6:
        v = (mem[zp(arg)] - 1) & 255
        mem[zp(arg)] = v
        nz(c, v)
    elif op == 0x98:
        c.a = c.y
        nz(c, c.a)
    elif op == 0x18:
        c.p &= ~1
    elif op == 0x65:
        v, a = mem[zp(arg)], c.a
        total = a + v + (c.p & 1)
        result = total & 255
        c.p = ((c.p & ~0x41) | int(total > 255) |
               (0x40 if (~(a ^ v) & (a ^ result) & 128) else 0))
        c.a = result
        nz(c, c.a)
    elif op == 0x85:
        mem[zp(arg)] = c.a
    elif op == 0x62:
        c.a = 0
    elif op == 0x60:
        c.sp = (c.sp + 1) & 255
        lo = mem[0x2100 | c.sp]
        c.sp = (c.sp + 1) & 255
        hi = mem[0x2100 | c.sp]
        c.pc = ((lo | (hi << 8)) + 1) & 65535
    elif op == 0xa0:
        c.y = arg
        nz(c, c.y)
    elif op == 0x82:
        c.x = 0
    elif op == 0xbd:
        c.a = mem[(arg + c.x) & 65535]
        nz(c, c.a)
    elif op == 0x9d:
        mem[(arg + c.x) & 65535] = c.a
    elif op == 0xe8:
        c.x = (c.x + 1) & 255
        nz(c, c.x)
    elif op == 0x88:
        c.y = (c.y - 1) & 255
        nz(c, c.y)
    elif op == 0x9c:
        mem[arg] = 0
    else:
        raise ValueError("BRK is not a supported step")
    return cycles

SHIM = r"""
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
typedef struct { uint16_t pc; uint8_t a,x,y,p,sp; } TheronV1ColdCpu;
typedef struct { uint8_t mem[65536]; } TheronV1SceneColdMappedBus;
typedef int TheronV1LoadedEntryResult;
enum { THERON_LOADED_ENTRY_INVALID=-1, THERON_LOADED_ENTRY_STEP=1 };
static bool theron_v1_scene_cold_bus_read(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v) { *v=b->mem[a]; return true; }
static bool theron_v1_scene_cold_bus_write(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v) { b->mem[a]=v; return true; }
static bool loaded_loop_mapping(TheronV1SceneColdMappedBus *b) { return b!=0; }
static bool loaded_cd_code_matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,unsigned n) { return !memcmp(b->mem+a,p,n); }
static bool dir_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t ret) {
return b->mem[0x2100u|(uint8_t)(sp+off+1)]==(uint8_t)ret && b->mem[0x2100u|(uint8_t)(sp+off+2)]==(uint8_t)(ret>>8);
}
static bool loaded_loop_outer(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t base) {
(void)base; return dir_frame(b,sp,off,0x7777);
}
"""

def extract(src, name):
    m = re.search(r"static (?:void|bool|TheronV1LoadedEntryResult) " + name + r"\(", src)
    if not m:
        raise ValueError(f"missing C function {name}")
    start = src.index("{", m.end())
    depth, end = 1, start + 1
    while depth and end < len(src):
        depth += (src[end] == "{") - (src[end] == "}")
        end += 1
    if depth:
        raise ValueError(f"unterminated function {name}")
    return src[m.start():end]

def compile_owner(source, work, cc):
    names = ("nz", "compare", "adc", "dir_pop", "loaded_loop_list_scan",
             "loaded_loop_list_copy_fields")
    code = SHIM + "\n".join(extract(source, n) for n in names)
    code += """
int step(uint8_t *mem,TheronV1ColdCpu *cpu,unsigned *cycles,int jp,int owner) {
TheronV1SceneColdMappedBus *b=(TheronV1SceneColdMappedBus *)mem;
return owner ? loaded_loop_list_copy_fields(b,cpu,cycles,jp!=0)
             : loaded_loop_list_scan(b,cpu,cycles,jp!=0);
}
"""
    if sys.platform == "darwin":
        flags, ext = ["-dynamiclib"], ".dylib"
    elif sys.platform.startswith("linux"):
        flags, ext = ["-shared", "-fPIC"], ".so"
    else:
        raise ValueError("supported compiler platforms are Linux and macOS")
    lib = Path(work) / ("owner" + ext)
    command = shlex.split(cc) + ["-O2", "-x", "c", "-"] + flags + ["-o", str(lib)]
    env = os.environ.copy()
    env["TMPDIR"] = str(work)
    subprocess.run(command, input=code, text=True, env=env, check=True)
    dll = C.CDLL(str(lib))
    dll.step.argtypes = [C.POINTER(C.c_uint8), C.POINTER(CPU),
                         C.POINTER(C.c_uint), C.c_int, C.c_int]
    dll.step.restype = C.c_int
    return dll

def frame(mem, sp, off, value):
    mem[0x2100 | ((sp + off + 1) & 255)] = value & 255
    mem[0x2100 | ((sp + off + 2) & 255)] = value >> 8

def verify(dll, track, edition, owners, steps):
    jp = edition == "jp"
    # This bank is read directly from the authenticated raw sectors into RAM.
    start = 0x1f3800 + (224 if jp else 225) * 2048
    bank = bytes(track[(u // 2048) * 2352 + 16 + u % 2048]
                 for u in range(start, start + 8192))
    image = bytearray(65536)
    image[0x4000:0x6000] = bank
    rng = random.Random(0x6280)
    for owner in owners:
        if owner == "scan":
            base = 0x5df3 if jp else 0x5d71
            spans = [(base - 12, base + 14)]
        else:
            base = 0x5c77 if jp else 0x5bf5
            spans = [(base, base + 17)]
        pcs = []
        for begin, end in spans:
            pc = begin
            while pc < end:
                op, _, size, _, _, target = decode(image, pc)
                if target is not None and not any(a <= target < b for a,b in spans):
                    raise ValueError(f"branch outside checked region: {target:04x}")
                if op != 0:
                    pcs.append(pc)
                pc += size
            if pc != end:
                raise ValueError("instruction crosses checked region")
        for i in range(steps):
            # Vary architectural inputs, not game data. For scan, the pointer
            # selects bytes within the authenticated bank.
            mem = image.copy()
            sp = rng.randrange(256)
            if owner == "scan":
                frame(mem, sp, 0, 0x5c67 if jp else 0x5be5)
                frame(mem, sp, 5, 0x59e2 if jp else 0x5960)
                frame(mem, sp, 7, 0x578a if jp else 0x5710)
                frame(mem, sp, 13, 0x7777)
                ptr = base - 12
                mem[0x201a], mem[0x201b] = ptr & 255, ptr >> 8
                mem[0x2009] = (1, 2, 255, 0)[i % 4]
            else:
                frame(mem, sp, 0, 0x5c53 if jp else 0x5bd1)
                frame(mem, sp, 3, 0x59e2 if jp else 0x5960)
                frame(mem, sp, 5, 0x578a if jp else 0x5710)
                frame(mem, sp, 11, 0x7777)
            expected = mem.copy()
            pc = pcs[i % len(pcs)]
            a = (image[(base - 12 + i % 26) & 65535]
                 if owner == "scan" and i % 2 == 0 else rng.randrange(256))
            cpu = CPU(pc, a, rng.randrange(256), rng.randrange(256),
                      rng.randrange(256) & ~0x28, sp)
            ref = CPU.from_buffer_copy(cpu)
            cycles = C.c_uint(999)
            wanted = reference(expected, ref)
            buf = (C.c_uint8 * 65536).from_buffer(mem)
            result = dll.step(buf, C.byref(cpu), C.byref(cycles), jp, owner != "scan")
            if result != 1 or state(cpu) != state(ref) or cycles.value != wanted or mem != expected:
                raise AssertionError(f"{edition}/{owner} step {i} at {pc:04x}: "
                                     f"{state(cpu)} vs {state(ref)}, cycles {cycles.value}/{wanted}, result {result}")
        # A corrupt source byte or return frame must fail without changing
        # architectural state, memory, or the cycle output.
        sp = 0xe0
        guarded = image.copy()
        if owner == "scan":
            frames = [(0, 0x5c67 if jp else 0x5be5),
                      (5, 0x59e2 if jp else 0x5960),
                      (7, 0x578a if jp else 0x5710), (13, 0x7777)]
        else:
            frames = [(0, 0x5c53 if jp else 0x5bd1),
                      (3, 0x59e2 if jp else 0x5960),
                      (5, 0x578a if jp else 0x5710), (11, 0x7777)]
        for off, value in frames:
            frame(guarded, sp, off, value)
        addresses = [a for begin, end in spans for a in range(begin, end)]
        addresses += [0x2100 | ((sp + off + delta) & 255)
                      for off, _ in frames for delta in (1, 2)]
        for address in addresses:
            mem = guarded.copy()
            mem[address] ^= 1
            before = mem.copy()
            cpu = CPU(base, 1, 2, 3, 0, sp)
            original = state(cpu)
            cycles = C.c_uint(999)
            result = dll.step((C.c_uint8 * 65536).from_buffer(mem), C.byref(cpu),
                              C.byref(cycles), jp, owner != "scan")
            if result != -1 or state(cpu) != original or cycles.value != 999 or mem != before:
                raise AssertionError(f"{edition}/{owner}: failed to reject corruption at {address:04x}")
        for flag in (0x08, 0x20):
            mem = guarded.copy()
            cpu = CPU(base, 1, 2, 3, flag, sp)
            original = state(cpu)
            cycles = C.c_uint(999)
            result = dll.step((C.c_uint8 * 65536).from_buffer(mem), C.byref(cpu),
                              C.byref(cycles), jp, owner != "scan")
            if result != -1 or state(cpu) != original or cycles.value != 999 or mem != guarded:
                raise AssertionError(f"{edition}/{owner}: failed to reject P={flag:02x}")
        print(f"{edition}/{owner}: {steps} instruction comparisons and {len(addresses) + 2} rejection checks passed")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--track", type=Path, required=True, help="original raw Track 02 BIN")
    parser.add_argument("--edition", choices=TRACK_MD5, required=True)
    parser.add_argument("--source", type=Path,
                        default=Path(__file__).resolve().parents[2] / "src/theron/theron_v1_native_loaded_entry.c")
    parser.add_argument("--owner", choices=("all", "scan", "copy-fields"), default="all")
    parser.add_argument("--cc", default=os.environ.get("CC", "cc"))
    parser.add_argument("--build-root", type=Path, help="existing parent for a private temporary directory")
    parser.add_argument("--steps", type=int, default=20000)
    args = parser.parse_args()
    if args.steps < 1:
        parser.error("--steps must be positive")
    try:
        if args.track.stat().st_size != TRACK_SIZE[args.edition]:
            parser.error("Track 02 size does not match the pinned original edition")
        track = args.track.read_bytes()
    except OSError as exc:
        parser.error(f"Cannot read Track 02: {exc}")
    if hashlib.md5(track).hexdigest() != TRACK_MD5[args.edition]:
        parser.error("Track 02 does not match the pinned original edition")
    source = args.source.read_text()
    owners = ("scan", "copy-fields") if args.owner == "all" else (args.owner,)
    with tempfile.TemporaryDirectory(prefix="theron-huc6280-", dir=args.build_root or Path.cwd()) as work:
        dll = compile_owner(source, work, args.cc)
        verify(dll, track, args.edition, owners, args.steps)

if __name__ == "__main__":
    main()
