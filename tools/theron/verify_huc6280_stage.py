#!/usr/bin/env python3
"""Compare bounded stage owners with original Track 02 instruction semantics.

The flat bus and stack frames are instruction-level test inputs, not a game
snapshot. No media is written. System Card and device timing are out of scope.
"""
import argparse
import ctypes as C
import hashlib
import json
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

# Share the independent HuC6280 instruction semantics and media identities.
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import verify_huc6280_list as cpu_model

SHIM = r"""
#include "theron_v1_native_boot_pointer.h"
#include <string.h>
bool theron_v1_scene_cold_bus_read(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ *v=b->storage.main_ram[a]; return true; }
bool theron_v1_scene_cold_bus_write(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ b->storage.main_ram[a]=v; return true; }
bool theron_v1_scene_cold_bus_set_mpr(TheronV1SceneColdMappedBus *b,unsigned p,uint8_t v)
{ if(p>=8) return false; b->mpr[p]=v; return true; }
#include SOURCE_PATH
__attribute__((visibility("default"))) int stage_run(uint8_t *mem,
    TheronV1ColdCpu *cpu,unsigned *cycles,int owner)
{
    TheronV1SceneColdMappedBus b={0}; b.bound=true; b.storage.main_ram=mem;
    const uint8_t m[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0}; memcpy(b.mpr,m,8);
    if (owner==0) return theron_v1_native_stage_49d3_step(&b,cpu,cycles);
    if (owner==2) return theron_v1_native_stage_descriptor_step(&b,cpu,cycles);
    return theron_v1_native_boot_return_step(&b,cpu,cycles);
}
"""

def compile_stage(source, include, cc, work):
    if sys.platform == "darwin":
        flags, ext = ["-dynamiclib", "-Wl,-dead_strip"], ".dylib"
    elif sys.platform.startswith("linux"):
        flags, ext = ["-shared", "-fPIC", "-Wl,--gc-sections", "-Wl,-z,defs"], ".so"
    else:
        raise ValueError("supported compiler platforms are Linux and macOS")
    lib = Path(work) / ("stage" + ext)
    code = SHIM.replace("SOURCE_PATH", json.dumps(str(source.resolve())))
    cmd = shlex.split(cc) + ["-O2", "-fvisibility=hidden", "-ffunction-sections",
        "-I", str(include.resolve()), "-x", "c", "-"] + flags + ["-o", str(lib)]
    env = os.environ.copy()
    env["TMPDIR"] = str(work)
    subprocess.run(cmd, input=code, text=True, env=env, check=True)
    dll = C.CDLL(str(lib))
    dll.stage_run.argtypes = [C.POINTER(C.c_uint8), C.POINTER(cpu_model.CPU),
                              C.POINTER(C.c_uint), C.c_int]
    dll.stage_run.restype = C.c_int
    return dll

def step_ref(mem, cpu):
    # The list checker currently needs no BCS. Add it here for $4C2A.
    if mem[cpu.pc] == 0xb0:
        rel = mem[(cpu.pc+1) & 65535]
        take = bool(cpu.p & 1)
        cpu.pc = (cpu.pc+2 + ((rel if rel < 128 else rel-256) if take else 0)) & 65535
        return 4 if take else 2
    return cpu_model.reference(mem, cpu)

def put_frame(mem, sp, off, value):
    cpu_model.frame(mem, sp, off, value)

def stack(mem, sp, frames):
    for off, value in frames:
        put_frame(mem, sp, off, value)

def compare(dll, mem, cpu, owner):
    expected = mem.copy()
    ref = cpu_model.CPU.from_buffer_copy(cpu)
    oldpc = cpu.pc
    wanted = step_ref(expected, ref)
    cycles = C.c_uint(999)
    result = dll.stage_run((C.c_uint8 * 65536).from_buffer(mem), C.byref(cpu),
                           C.byref(cycles), owner)
    if not result or cpu_model.state(cpu) != cpu_model.state(ref) or cycles.value != wanted or mem != expected:
        raise AssertionError(f"owner={owner} pc={oldpc:04x} result={result} "
            f"state={cpu_model.state(cpu)} expected={cpu_model.state(ref)} "
            f"cycles={cycles.value}/{wanted}")

def reject(dll, mem, cpu, owner):
    before, state = mem.copy(), cpu_model.state(cpu)
    cycles = C.c_uint(999)
    result = dll.stage_run((C.c_uint8 * 65536).from_buffer(mem), C.byref(cpu),
                           C.byref(cycles), owner)
    if result or mem != before or cpu_model.state(cpu) != state or cycles.value != 999:
        raise AssertionError(f"accepted corrupted context at {cpu.pc:04x}")

def verify(dll, track, edition):
    sector = (224 if edition == "jp" else 225) + 0x3e7
    start = sector*2048
    image = bytearray(65536)
    image[0x4000:0x6000] = bytes(track[(u//2048)*2352+16+u%2048]
                                 for u in range(start, start+8192))
    assert image[0x4c17:0x4c30] == bytes.fromhex(
        "ad 7b 4d 8d c1 4e a9 01 8d c5 4e 20 48 4f a9 05 20 5e 4f b0 03 20 f4 4e 60")
    assert image[0x4f48:0x4f5e] == bytes.fromhex(
        "44 e7 a0 01 b1 00 8d c3 4e 8d 79 4d c8 b1 00 8d c4 4e 8d 7a 4d 60")
    for address, code in (
        (0x49d1, "80 08 44 0c 20 d2 4b 4c f5 40 4c fd 40"),
        (0x4a14, "44 cb 20 17 4c 80 bd"),
        (0x49e1, "c8 b1 1c 8d c2 4e 60"),
        (0x4f31, "a9 7c 85 02 a9 4d 85 03 ad 7b 4d 0a a8 b1 02 85 00 c8 b1 02 85 01 60"),
        (0x4f5e, "a2 c1 a0 4e 20 14 31 60"),
        (0x4ef4, "c6 5b ad c2 4e 8d cc 37 ad c7 4e 8d d0 37 ad c8 4e 8d d1 37 20 31 4f 20 79 38 64 5b 60"),
    ):
        expected=bytes.fromhex(code)
        assert image[address:address+len(expected)]==expected, hex(address)
    # The two descriptor tail branches use the same authentic source.
    for pc, dest in ((0x49d1,0x49db),(0x49db,0x40fd)):
        mem=image.copy(); sp=0xe0
        stack(mem,sp,[(0,0x42bc),(2,0x429c),(4,0x1234),(6,0x401d)])
        cpu=cpu_model.CPU(pc,0,0,0,0,sp)
        compare(dll,mem,cpu,2)
        assert cpu.pc==dest
    # Start with a constructed stage root, then execute actual media code
    # through the nested stream reader and initializer. Check both carry
    # outcomes independently at $4C2A.
    count = 0
    for carry in (0, 1):
        mem = image.copy()
        sp = 0xe0
        stack(mem, sp, [(0,0x42bc),(2,0x429c),(4,0x1234),(6,0x401d)])
        mem[0x201c:0x201e] = bytes((0xf0,0x50))
        mem[0x2000:0x2002] = bytes((0,0x50))
        cpu = cpu_model.CPU(0x4a14, 0x35, 0x42, 0, 0, sp)
        for _ in range(50):
            pc = cpu.pc
            if pc == 0x4c2a:
                cpu.p = (cpu.p & ~1) | carry
            # 4F5E is a separate boot-return owner. Stop at its actual
            # external dispatcher, then check the branch in a separate vector.
            if pc == 0x4f5e:
                for _ in range(3):
                    compare(dll,mem,cpu,1); count += 1
                assert cpu.pc == 0x3114
                cpu.pc = 0x4c2a
                cpu.sp = (cpu.sp+4) & 255  # remove the two calls in this test
                cpu.p = (cpu.p & ~1) | carry
                continue
            if pc == 0x4ef4:
                # The separate transfer helper is tested below.
                break
            if pc == 0x49d8:
                break
            compare(dll,mem,cpu,0); count += 1
        else:
            raise AssertionError("stage did not reach expected boundary")
    # Exercise the new $4F48 nested frame through $4F5D and the $4F31
    # pointer reader. The saved stream pointer is intentionally variable.
    for ptr in (0x1234, 0x5678):
        mem=image.copy(); sp=0xe0
        stack(mem,sp,[(0,0x4c24),(2,0x4a18),(4,0x42bc),(6,0x429c),
                      (8,ptr),(10,0x401d)])
        mem[0x2000:0x2002]=bytes((0xf0,0x50))
        cpu=cpu_model.CPU(0x4f48,0,0,0,0,sp)
        for _ in range(40):
            if cpu.pc==0x4c25: break
            compare(dll,mem,cpu,0); count+=1
        else: raise AssertionError("nested pointer reader did not return")
        bad=image.copy(); stack(bad,sp,[(0,0x4c24),(2,0x4a18),(4,0x42bc),
            (6,0x429c),(8,ptr),(10,0x401d)])
        bad[0x2100|((sp+3)&255)] ^= 1
        reject(dll,bad,cpu_model.CPU(0x4f48,0,0,0,0,sp),0)
    # The carry-clear call into $4EF4 invokes the same pointer reader
    # through a different return frame. Follow it through the $3879 call.
    mem=image.copy(); sp=0xe0
    stack(mem,sp,[(0,0x4c2e),(2,0x4a18),(4,0x42bc),(6,0x429c),
                  (8,0x2468),(10,0x401d)])
    mem[0x4ec2]=0x27
    mem[0x2000:0x2002]=bytes((0xf0,0x50))
    cpu=cpu_model.CPU(0x4ef4,0,0,0,0,sp)
    for _ in range(80):
        if cpu.pc==0x3879: break
        owner=0 if 0x4f31 <= cpu.pc <= 0x4f47 else 1
        compare(dll,mem,cpu,owner); count+=1
    else: raise AssertionError("restore helper did not reach $3879")
    # Test the source RTS with the new caller frame independently of
    # the external $3879 helper, whose body is outside this checker.
    mem=image.copy()
    stack(mem,sp,[(0,0x4c2e),(2,0x4a18),(4,0x42bc),(6,0x429c),
                  (8,0x2468),(10,0x401d)])
    cpu=cpu_model.CPU(0x4f10,0,0,0,0,sp)
    compare(dll,mem,cpu,1); count+=1
    assert cpu.pc==0x4c2f
    # Construct only the RAM trampoline instruction and its table word
    # for the bounded dispatch guard. These are not a gameplay snapshot.
    mem=image.copy()
    mem[0x313f:0x3142]=bytes.fromhex("7c 56 31")
    mem[0x3160:0x3162]=bytes.fromhex("e1 34")
    stack(mem,sp,[(0,0x3141),(2,0x0080),(4,0x3117),(6,0x4f64),
                  (8,0x4c29),(10,0x4a18),(12,0x42bc),(14,0x429c),
                  (16,0x2468),(18,0x401d)])
    cpu=cpu_model.CPU(0x313f,5,0x0a,0x4e,0,sp)
    compare(dll,mem,cpu,1); count+=1
    assert cpu.pc==0x34e1
    for offset in (0,4,6,8,10,12,14,18):
        bad=mem.copy()
        bad[0x2100|((sp+offset+1)&255)] ^= 1
        reject(dll,bad,cpu_model.CPU(0x313f,5,0x0a,0x4e,0,sp),1)
    print(f"{edition}: {count} stage instruction comparisons and nested-frame rejection passed")

def main():
    root=Path(__file__).resolve().parents[2]
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--track",type=Path,required=True)
    p.add_argument("--edition",choices=cpu_model.TRACK_MD5,required=True)
    p.add_argument("--source",type=Path,default=root/"src/theron/theron_v1_native_boot_pointer.c")
    p.add_argument("--include",type=Path,default=root/"include")
    p.add_argument("--cc",default=os.environ.get("CC","cc"))
    p.add_argument("--build-root",type=Path)
    a=p.parse_args()
    if a.track.stat().st_size != cpu_model.TRACK_SIZE[a.edition]:
        p.error("Track 02 size does not match the pinned original edition")
    track=a.track.read_bytes()
    if hashlib.md5(track).hexdigest()!=cpu_model.TRACK_MD5[a.edition]:
        p.error("Track 02 does not match the pinned original edition")
    with tempfile.TemporaryDirectory(prefix="theron-stage-",dir=a.build_root or Path.cwd()) as work:
        verify(compile_stage(a.source,a.include,a.cc,work),track,a.edition)
if __name__=="__main__":
    main()
