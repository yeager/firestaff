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
LOADED_OWNER
__attribute__((visibility("default"))) int stage_run(uint8_t *mem,
    TheronV1ColdCpu *cpu,unsigned *cycles,int owner)
{
    TheronV1SceneColdMappedBus b={0}; b.bound=true; b.storage.main_ram=mem;
    const uint8_t m[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0}; memcpy(b.mpr,m,8);
    if (owner==7) b.mpr[3]=0x68;
    if (owner==8) memcpy(b.mpr+3,mem+0x3b7e,4);
    if (owner==0) return theron_v1_native_stage_49d3_step(&b,cpu,cycles);
    if (owner==2) return theron_v1_native_stage_descriptor_step(&b,cpu,cycles);
    if (owner==3) return loaded_stage_record_35f6(&b,cpu,cycles)==THERON_LOADED_ENTRY_STEP;
    if (owner==4) return theron_v1_native_stage_3a2e_step(&b,cpu,cycles);
    if (owner==5) return loaded_stage_record_34ea(&b,cpu,cycles)==THERON_LOADED_ENTRY_STEP;
    if (owner==6) return loaded_stage_record_3518(&b,cpu,cycles)==THERON_LOADED_ENTRY_STEP;
    if (owner==7) return loaded_stage_record_3530(&b,cpu,cycles)==THERON_LOADED_ENTRY_STEP;
    if (owner==8) return loaded_stage_record_355b(&b,cpu,cycles)==THERON_LOADED_ENTRY_STEP;
    return theron_v1_native_boot_return_step(&b,cpu,cycles);
}
/* Preserve live MPR changes across the remap owner's instruction steps. */
__attribute__((visibility("default"))) int stage_run_map(uint8_t *mem,
    TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t *mpr)
{
    TheronV1SceneColdMappedBus b={0}; b.bound=true; b.storage.main_ram=mem;
    memcpy(b.mpr,mpr,8);
    TheronV1LoadedEntryResult r;
    if (cpu->pc==0x3547 || (cpu->pc>=0x354e && cpu->pc<=0x3556))
        r=loaded_stage_record_3547(&b,cpu,cycles);
    else if (cpu->pc==0x3558 || (cpu->pc>=0x3c59 && cpu->pc<=0x3c6d))
        r=loaded_stage_record_3558(&b,cpu,cycles);
    else r=loaded_stage_record_3545(&b,cpu,cycles);
    int result=r==THERON_LOADED_ENTRY_STEP;
    memcpy(mpr,b.mpr,8);
    return result;
}
"""

def compile_stage(source, loaded_source, include, cc, work):
    if sys.platform == "darwin":
        flags, ext = ["-dynamiclib", "-Wl,-dead_strip"], ".dylib"
    elif sys.platform.startswith("linux"):
        flags, ext = ["-shared", "-fPIC", "-Wl,--gc-sections", "-Wl,-z,defs"], ".so"
    else:
        raise ValueError("supported compiler platforms are Linux and macOS")
    lib = Path(work) / ("stage" + ext)
    loaded = loaded_source.read_text()
    function = "\n".join(cpu_model.extract(loaded,name) for name in
        ("stage_record_saved_bank","loaded_stage_record_35f6","loaded_stage_record_34ea","loaded_stage_record_3518","loaded_stage_record_3530","loaded_stage_record_3545","loaded_stage_record_3547","loaded_stage_record_3558","loaded_stage_record_355b"))
    helpers = r"""
typedef int TheronV1LoadedEntryResult;
enum { THERON_LOADED_ENTRY_INVALID=-1, THERON_LOADED_ENTRY_STEP=1 };
static bool dir_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t ret)
{ return frame(b,sp,off,(uint8_t)ret,(uint8_t)(ret>>8)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ return boot_push(b,c,v); }
static bool dir_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ return boot_pop(b,c,v); }
"""
    code = SHIM.replace("SOURCE_PATH", json.dumps(str(source.resolve()))).replace(
        "LOADED_OWNER", helpers + function)
    cmd = shlex.split(cc) + ["-O2", "-fvisibility=hidden", "-ffunction-sections",
        "-I", str(include.resolve()), "-x", "c", "-"] + flags + ["-o", str(lib)]
    env = os.environ.copy()
    env["TMPDIR"] = str(work)
    subprocess.run(cmd, input=code, text=True, env=env, check=True)
    dll = C.CDLL(str(lib))
    dll.stage_run.argtypes = [C.POINTER(C.c_uint8), C.POINTER(cpu_model.CPU),
                              C.POINTER(C.c_uint), C.c_int]
    dll.stage_run.restype = C.c_int
    dll.stage_run_map.argtypes = [C.POINTER(C.c_uint8), C.POINTER(cpu_model.CPU),
                                  C.POINTER(C.c_uint), C.POINTER(C.c_uint8)]
    dll.stage_run_map.restype = C.c_int
    return dll

def step_ref(mem, cpu):
    # The list checker currently needs no BCS. Add it here for $4C2A.
    if mem[cpu.pc] == 0x53:  # TAM #$04 restores the already mapped stage bank
        assert mem[(cpu.pc+1)&65535]==4 and cpu.a==0x80
        cpu.pc=(cpu.pc+2)&65535
        return 5
    if mem[cpu.pc] == 0x43:  # TMA, single-bit masks in this owner
        mask=mem[(cpu.pc+1)&65535]
        assert mask in (8,16,32,64)
        cpu.a=(0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0)[mask.bit_length()-1]
        cpu.pc=(cpu.pc+2)&65535
        return 4
    if mem[cpu.pc] == 0x30:  # BMI
        rel=mem[(cpu.pc+1)&65535]; take=bool(cpu.p&0x80)
        cpu.pc=(cpu.pc+2+((rel if rel<128 else rel-256) if take else 0))&65535
        return 4 if take else 2
    if mem[cpu.pc] == 0xcd:  # CMP absolute
        addr=mem[(cpu.pc+1)&65535] | (mem[(cpu.pc+2)&65535]<<8)
        v=mem[addr]
        cpu.p=(cpu.p&~1)|int(cpu.a>=v)
        cpu_model.nz(cpu,(cpu.a-v)&255)
        cpu.pc=(cpu.pc+3)&65535
        return 5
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

def verify_record(dll, track, edition):
    # The original CD contains the RAM-resident stage code as a contiguous
    # payload. The two regional records have distinct user-data offsets.
    base = 0x25e800 if edition=="jp" else 0x25f000
    def user_byte(offset):
        return track[(offset//2048)*2352+16+offset%2048]
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(user_byte(base+a) for a in range(0x3000,0x4000))
    assert image[0x34e1:0x34f2]==bytes.fromhex(
        "ad 01 30 8d cc 37 20 2c 3a b0 2a 20 85 37 ad 04 30")
    assert image[0x3a1a:0x3a23]==bytes.fromhex("a9 0b 85 00 a9 30 85 01 60")
    assert image[0x3a2c:0x3a35]==bytes.fromhex("44 ec 44 05 b0 02 44 2b 60")
    # The copied descriptor is constructed from original stage-bank bytes.
    # Choose the first matching record or an immediate terminator, without
    # claiming either artificial RAM arrangement is a captured game state.
    bank_start=((1223 if edition=="jp" else 1224)*2048)
    bank=bytes(user_byte(bank_start+i) for i in range(8192))
    image[0x4000:0x6000]=bank
    count=0
    for mode in ("terminator","first","second"):
        mem=image.copy(); sp=0xe0
        stack(mem,sp,[(0,0x3141),(2,0x0080),(4,0x3117),(6,0x4f64),
            (8,0x4c29),(10,0x4a18),(12,0x42bc),(14,0x429c),
            (16,0x2468),(18,0x401d)])
        mem[0x3001]=mem[0x4d7c]
        mem[0x300b]=0 if mode=="terminator" else 1 if mode=="first" else 2
        mem[0x300e]=mem[0x3001] if mode=="first" else mem[0x4d7d]
        mem[0x300f:0x3014]=mem[0x4d7d:0x4d82]
        if mode=="second":
            mem[0x3014]=mem[0x3001]
            mem[0x3015:0x301a]=mem[0x4d7d:0x4d82]
        cpu=cpu_model.CPU(0x34e1,0,0,0,0,sp)
        for _ in range(120):
            if cpu.pc==0x34ea: break
            if cpu.pc in (0x34e1,0x34e4,0x34e7):
                owner=0
            elif cpu.pc==0x3a2c or 0x3a1a<=cpu.pc<=0x3a22:
                owner=3
            else:
                owner=4
            compare(dll,mem,cpu,owner); count+=1
        else: raise AssertionError(f"stage record did not return to $34EA mode={mode} pc={cpu.pc:04x} ptr={mem[0x2001]:02x}{mem[0x2000]:02x} key={mem[0x37cc]:02x} data={mem[0x300b]:02x}")
        assert bool(cpu.p&1) == (mode=="terminator"), (mode, hex(cpu.p), hex(mem[0x2001]<<8|mem[0x2000]))
        assert cpu.sp==sp and mem[0x37cc]==mem[0x3001]
        if mode!="terminator":
            mem[0x3004]=1
        for _ in range(160):
            if cpu.pc in (0x3516,0x3315): break
            if cpu.pc==0x3518 or 0x351b<=cpu.pc<=0x352b:
                owner=6
            elif 0x3315<=cpu.pc<=0x3342:
                owner=1
            else:
                owner=5
            compare(dll,mem,cpu,owner); count+=1
        else: raise AssertionError(f"stage initializer did not finish: {cpu.pc:04x}")
        assert cpu.sp == ((sp-2)&255 if cpu.pc==0x3315 else sp), (hex(cpu.pc),hex(cpu.sp))
        # Corrupt each fixed word in the call chain. Saved data words
        # at offsets 2 and 16 are intentionally not fixed by the guard.
        for off in (0,4,6,8,10,12,14,18):
            bad=image.copy()
            stack(bad,sp,[(0,0x3141),(2,0x0080),(4,0x3117),(6,0x4f64),
                (8,0x4c29),(10,0x4a18),(12,0x42bc),(14,0x429c),
                (16,0x2468),(18,0x401d)])
            bad[0x2100|((sp+off+1)&255)] ^= 1
            reject(dll,bad,cpu_model.CPU(0x34e1,0,0,0,0,sp),0)
    # Exercise the newly accepted reset and scan frames independently.
    for pc,owner,frames in (
        (0x3a2c,3,[(0,0x34e9),(2,0x3141),(4,0x0080),(6,0x3117),
            (8,0x4f64),(10,0x4c29),(12,0x4a18),(14,0x42bc),
            (16,0x429c),(18,0x2468),(20,0x401d)]),
        (0x3a2e,4,[(0,0x34e9),(2,0x3141),(4,0x0080),(6,0x3117),
            (8,0x4f64),(10,0x4c29),(12,0x4a18),(14,0x42bc),
            (16,0x429c),(18,0x2468),(20,0x401d)])):
        mem=image.copy(); stack(mem,0xe0,frames)
        for off,_ in frames:
            if off==18:
                continue  # Saved stream pointer is data
            bad=mem.copy(); bad[0x2100|((0xe0+off+1)&255)] ^= 1
            try:
                reject(dll,bad,cpu_model.CPU(pc,0,0,0,0,0xe0),owner)
            except AssertionError as exc:
                raise AssertionError(f"pc={pc:04x} frame offset={off}: {exc}") from exc
    # $3530 saves the current mappings through $34CC. This isolated
    # instruction vector uses the mapped-stage MPR state and original code.
    assert image[0x3530:0x3545]==bytes.fromhex(
        "20 cc 34 a9 00 85 2e a9 60 85 2f ad 02 30 85 30 ad 03 30 85 31")
    assert image[0x34cc:0x34e1]==bytes.fromhex(
        "43 08 8d 82 3b 43 10 8d 83 3b 43 20 8d 84 3b 43 40 8d 85 3b 60")
    frames=[(0,0x3141),(2,0x0080),(4,0x3117),(6,0x4f64),
            (8,0x4c29),(10,0x4a18),(12,0x42bc),(14,0x429c),
            (16,0x2468),(18,0x401d)]
    mem=image.copy(); stack(mem,0xe0,frames)
    cpu=cpu_model.CPU(0x3530,0xa5,0x12,0x34,0x83,0xe0)
    steps=0
    while cpu.pc!=0x3545 and steps<32:
        compare(dll,mem,cpu,7); steps+=1
    assert cpu.pc==0x3545 and cpu.sp==0xe0
    assert mem[0x3b82:0x3b86]==bytes.fromhex("68 69 6a 6b")
    for off in (0,2,4,6,8,10,12,14,18):
        bad=image.copy(); stack(bad,0xe0,frames)
        bad[0x2100|((0xe0+off+1)&255)] ^= 1
        reject(dll,bad,cpu_model.CPU(0x3530,0,0,0,0,0xe0),7)
    print(f"{edition}: {steps} mapping-save comparisons and frame rejection passed")
    # $3545 calls the remapper. MPRs are live state, preserved between steps.
    assert image[0x3545:0x3547]==bytes.fromhex("44 1e")
    assert image[0x3565:0x3583]==bytes.fromhex(
        "18 a9 14 6d 08 30 8d 7e 3b 53 08 1a 8d 7f 3b "
        "53 10 1a 8d 80 3b 53 20 1a 8d 81 3b 53 40 60")
    mem=image.copy(); stack(mem,0xe0,frames)
    cpu=cpu_model.CPU(0x3545,0xa5,0x12,0x34,0x83,0xe0)
    mpr=(C.c_uint8*8)(0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0)
    ref_mpr=list(mpr); steps=0
    while cpu.pc!=0x3547 and steps<32:
        expected=mem.copy(); ref=cpu_model.CPU.from_buffer_copy(cpu)
        op=expected[ref.pc]
        if op in (0x43,0x53):
            mask=expected[(ref.pc+1)&65535]
            assert mask in (8,16,32,64)
            page=mask.bit_length()-1
            if op==0x43: ref.a=ref_mpr[page]
            else: ref_mpr[page]=ref.a
            ref.pc=(ref.pc+2)&65535
            wanted=4 if op==0x43 else 5
        else:
            wanted=step_ref(expected,ref)
        cycles=C.c_uint(999)
        result=dll.stage_run_map((C.c_uint8*65536).from_buffer(mem),
            C.byref(cpu),C.byref(cycles),mpr)
        assert result and cpu_model.state(cpu)==cpu_model.state(ref) and cycles.value==wanted and mem==expected and list(mpr)==ref_mpr, (hex(cpu.pc),cycles.value,wanted,list(mpr),ref_mpr)
        steps+=1
    assert cpu.pc==0x3547 and cpu.sp==0xe0
    assert mem[0x3b7e:0x3b82]==bytes(mpr)[3:7]
    # Continue with the same live mappings into the cursor setup and restore.
    assert image[0x3547:0x3549]==bytes.fromhex("44 05")
    assert image[0x354e:0x355b]==bytes.fromhex("64 2d a9 00 85 28 a9 60 85 29 20 59 3c")
    assert image[0x3c59:0x3c6e]==bytes.fromhex(
        "ad 7e 3b 53 08 ad 7f 3b 53 10 ad 80 3b 53 20 ad 81 3b 53 40 60")
    following=0
    while cpu.pc!=0x355b and following<32:
        expected=mem.copy(); ref=cpu_model.CPU.from_buffer_copy(cpu)
        op=expected[ref.pc]
        if op==0x53:
            mask=expected[(ref.pc+1)&65535]; assert mask in (8,16,32,64)
            ref_mpr[mask.bit_length()-1]=ref.a
            ref.pc=(ref.pc+2)&65535; wanted=5
        else: wanted=step_ref(expected,ref)
        cycles=C.c_uint(999)
        result=dll.stage_run_map((C.c_uint8*65536).from_buffer(mem),
            C.byref(cpu),C.byref(cycles),mpr)
        assert result and cpu_model.state(cpu)==cpu_model.state(ref) and cycles.value==wanted and mem==expected and list(mpr)==ref_mpr, (hex(cpu.pc),cycles.value,wanted)
        following+=1
    assert cpu.pc==0x355b and cpu.sp==0xde, (hex(cpu.pc),hex(cpu.sp),steps,following)
    assert mem[0x2028:0x202a]==bytes.fromhex("00 60") and mem[0x202d]==0
    print(f"{edition}: {following} cursor/restore comparisons passed")
    print(f"{edition}: {steps} remap comparisons passed")
    # $3516 is the empty-list return. Its SEC makes carry set regardless
    # of the incoming flag. The saved MPR byte is consumed by $3142.
    assert image[0x3516:0x3518]==bytes.fromhex("38 60")
    assert image[0x3142:0x3146]==bytes.fromhex("68 53 04 73")
    branches=0
    for incoming in (0,1):
        mem=image.copy(); stack(mem,0xe0,frames)
        cpu=cpu_model.CPU(0x3516,0x55,0x12,0x34,incoming,0xe0)
        while cpu.pc!=0x3145:
            assert cpu.pc in (0x3516,0x3517,0x3142,0x3143)
            compare(dll,mem,cpu,1); branches+=1
        assert cpu.sp==0xe3 and cpu.a==0x80 and cpu.p&1
    # $314D has both carry outcomes. These are explicit instruction vectors
    # after the source's transfer, with the live caller frame reconstructed.
    assert image[0x314c:0x3156]==bytes.fromhex("68 b0 02 98 60 8d 7a 30 98 60")
    tail=[(0,0x3117),(2,0x4f64),(4,0x4c29),(6,0x4a18),
          (8,0x42bc),(10,0x429c),(12,0x2468),(14,0x401d)]
    for carry in (0,1):
        mem=image.copy(); stack(mem,0xe4,tail)
        cpu=cpu_model.CPU(0x314d,0x55,0x12,0x34,carry,0xe4)
        for _ in range(5):
            if cpu.pc==0x3118: break
            compare(dll,mem,cpu,1); branches+=1
        assert cpu.pc==0x3118 and cpu.sp==0xe6 and cpu.a==0x34
        if carry: assert mem[0x307a]==0x55
    print(f"{edition}: {branches} empty-return/carry-branch comparisons passed")
    # $355B shares the AD_READ transfer helper with a distinct caller.
    # Check the real source up to each external service handoff; service
    # responses below are explicit instruction vectors, not device emulation.
    assert image[0x355b:0x3564]==bytes.fromhex("20 5f 38 20 86 3b 20 7f 36 60")[:9]
    assert image[0x385f:0x3876]==bytes.fromhex(
        "44 08 20 36 e0 c9 00 d0 f7 60 a9 26 8d 37 38 a9 20 8d 38 38 44 c1 60")
    image[0x3b7e:0x3b82]=bytes((image[0x3008]+0x14+j)&255 for j in range(4))
    stage_frames=[(0,0x3548)]+[(off+2,value) for off,value in frames]
    mem=image.copy(); stack(mem,0xe0,stage_frames)
    cpu=cpu_model.CPU(0x355b,0x55,0x12,0x34,0,0xe0)
    transfer_steps=0
    while cpu.pc!=0x3836 and transfer_steps<12:
        compare(dll,mem,cpu,8); transfer_steps+=1
    assert cpu.pc==0x3836 and cpu.sp==0xda
    assert mem[0x3837:0x3839]==bytes.fromhex("26 20")
    # Resume at the BSR return, preserving the caller's stack. The actual
    # $3836 and $E036 owners are outside this verifier's device scope.
    mem=image.copy(); stack(mem,0xdc,[(0,0x3860),(2,0x355d)]+
        [(off+4,value) for off,value in stage_frames])
    cpu=cpu_model.CPU(0x3875,0,0x12,0x34,0,0xdc)
    compare(dll,mem,cpu,8); transfer_steps+=1
    assert cpu.pc==0x3861 and cpu.sp==0xde
    compare(dll,mem,cpu,8); transfer_steps+=1
    assert cpu.pc==0xe036 and cpu.sp==0xdc
    for response in (0,1,255):
        mem=image.copy(); stack(mem,0xde,[(0,0x355d)]+
            [(off+2,value) for off,value in stage_frames])
        cpu=cpu_model.CPU(0x3864,response,0x12,0x34,0,0xde)
        for _ in range(3):
            if cpu.pc in (0x385f,0x355e): break
            compare(dll,mem,cpu,8); transfer_steps+=1
        assert cpu.pc==(0x355e if response==0 else 0x385f)
    for off,_ in stage_frames:
        if off==18: continue  # saved stream pointer is data
        bad=image.copy(); stack(bad,0xe0,stage_frames)
        bad[0x2100|((0xe0+off+1)&255)] ^= 1
        reject(dll,bad,cpu_model.CPU(0x355b,0,0,0,0,0xe0),8)
    print(f"{edition}: {transfer_steps} $355B transfer/poll comparisons and frame rejection passed")
    print(f"{edition}: {count} stage record/reset/scan comparisons and frame rejection passed")


def main():
    root=Path(__file__).resolve().parents[2]
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--track",type=Path,required=True)
    p.add_argument("--edition",choices=cpu_model.TRACK_MD5,required=True)
    p.add_argument("--source",type=Path,default=root/"src/theron/theron_v1_native_boot_pointer.c")
    p.add_argument("--include",type=Path,default=root/"include")
    p.add_argument("--cc",default=os.environ.get("CC","cc"))
    p.add_argument("--build-root",type=Path)
    p.add_argument("--loaded-source",type=Path,
        default=root/"src/theron/theron_v1_native_loaded_entry.c")
    a=p.parse_args()
    if a.track.stat().st_size != cpu_model.TRACK_SIZE[a.edition]:
        p.error("Track 02 size does not match the pinned original edition")
    track=a.track.read_bytes()
    if hashlib.md5(track).hexdigest()!=cpu_model.TRACK_MD5[a.edition]:
        p.error("Track 02 does not match the pinned original edition")
    with tempfile.TemporaryDirectory(prefix="theron-stage-",dir=a.build_root or Path.cwd()) as work:
        dll=compile_stage(a.source,a.loaded_source,a.include,a.cc,work)
        verify(dll,track,a.edition)
        verify_record(dll,track,a.edition)
if __name__=="__main__":
    main()
