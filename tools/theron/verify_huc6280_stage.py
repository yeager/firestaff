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
    if (owner==9 || owner==10) memcpy(b.mpr+3,mem+0x3b7e,4);
    if (owner==9) return loaded_stage_record_3bde(&b,cpu,cycles)==THERON_LOADED_ENTRY_STEP;
    if (owner==10) return loaded_stage_record_3c2a(&b,cpu,cycles)==THERON_LOADED_ENTRY_STEP;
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

__attribute__((visibility("default"))) int stage_run_tail(uint8_t *mem,
    TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t *mpr,int owner)
{
    TheronV1SceneColdMappedBus b={0}; b.bound=true; b.storage.main_ram=mem;
    memcpy(b.mpr,mpr,8);
    TheronV1LoadedEntryResult r=THERON_LOADED_ENTRY_INVALID;
    if (owner==11) r=loaded_stage_record_3bf5(&b,cpu,cycles);
    if (owner==12) r=loaded_stage_record_3c83(&b,cpu,cycles);
    if (owner==13) r=loaded_stage_record_3c0b(&b,cpu,cycles);
    if (owner==14) r=loaded_stage_record_3c0f(&b,cpu,cycles);
    if (owner==15) r=loaded_stage_record_355e(&b,cpu,cycles);
    if (owner==16) r=loaded_stage_record_3bad(&b,cpu,cycles);
    if (owner==17) r=loaded_stage_record_3c96(&b,cpu,cycles);
    if (owner==18) r=loaded_stage_record_3cbc(&b,cpu,cycles);
    if (owner==19) r=loaded_stage_record_3d02(&b,cpu,cycles);
    if (owner==20) r=loaded_stage_record_3561(&b,cpu,cycles);
    if (owner==21) r=loaded_stage_record_3549(&b,cpu,cycles);


    if (owner==10) r=loaded_stage_record_3c2a(&b,cpu,cycles);
    memcpy(mpr,b.mpr,8);
    return r==THERON_LOADED_ENTRY_STEP;
}

__attribute__((visibility("default"))) int stage_run_boot(uint8_t *mem,
    TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t *mpr,int owner)
{
    TheronV1SceneColdMappedBus b={0}; b.bound=true; b.storage.main_ram=mem;
    memcpy(b.mpr,mpr,8);
    bool ok=owner==0 ? theron_v1_native_boot_return_step(&b,cpu,cycles) :
            owner==1 ? theron_v1_native_stage_49d3_step(&b,cpu,cycles) :
                       theron_v1_native_stage_3879_step(&b,cpu,cycles);
    memcpy(mpr,b.mpr,8);
    return ok;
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
        ("compare","stage_record_saved_bank","loaded_stage_record_35f6","loaded_stage_record_34ea","loaded_stage_record_3518","loaded_stage_record_3530","loaded_stage_record_3545","loaded_stage_record_3547","loaded_stage_record_3558","loaded_stage_record_355b","loaded_stage_record_3bde","loaded_stage_record_3c2a","loaded_stage_record_3bf5","loaded_stage_record_3c83","loaded_stage_record_3c0b","loaded_stage_record_3c0f","loaded_stage_record_355e","loaded_stage_record_3bad","loaded_stage_record_3c96","loaded_stage_record_3cbc","loaded_stage_record_3d02","loaded_stage_record_3561","loaded_stage_record_3549"))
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
    dll.stage_run_tail.argtypes = [C.POINTER(C.c_uint8), C.POINTER(cpu_model.CPU),
                                  C.POINTER(C.c_uint), C.POINTER(C.c_uint8), C.c_int]
    dll.stage_run_tail.restype = C.c_int
    dll.stage_run_boot.argtypes = [C.POINTER(C.c_uint8), C.POINTER(cpu_model.CPU),
                                  C.POINTER(C.c_uint), C.POINTER(C.c_uint8), C.c_int]
    dll.stage_run_boot.restype = C.c_int
    return dll

def step_ref(mem, cpu):
    op=mem[cpu.pc]
    if op==0x02:  # SXY swaps registers without changing flags.
        cpu.x,cpu.y=cpu.y,cpu.x; cpu.pc=(cpu.pc+1)&65535
        return 3
    if op==0x71:  # ADC (zp),Y
        z=mem[(cpu.pc+1)&65535]
        addr=(mem[0x2000|z]|(mem[0x2000|((z+1)&255)]<<8))+cpu.y
        v=mem[addr&65535]; a=cpu.a; total=a+v+(cpu.p&1); result=total&255
        cpu.p=(cpu.p&~0x41)|int(total>255)|(0x40 if (~(a^v)&(a^result)&128) else 0)
        cpu.a=result; cpu_model.nz(cpu,result); cpu.pc=(cpu.pc+2)&65535
        return 7
    if op==0x8c:  # STY absolute
        addr=mem[(cpu.pc+1)&65535]|(mem[(cpu.pc+2)&65535]<<8)
        mem[addr]=cpu.y; cpu.pc=(cpu.pc+3)&65535
        return 5
    if op==0x8e:  # STX absolute
        addr=mem[(cpu.pc+1)&65535]|(mem[(cpu.pc+2)&65535]<<8)
        mem[addr]=cpu.x; cpu.pc=(cpu.pc+3)&65535
        return 5
    if op==0x05:  # ORA zp
        cpu.a |= mem[0x2000|mem[(cpu.pc+1)&65535]]
        cpu_model.nz(cpu,cpu.a); cpu.pc=(cpu.pc+2)&65535
        return 4
    if op==0x10:  # BPL
        rel=mem[(cpu.pc+1)&65535]; take=not (cpu.p&0x80)
        cpu.pc=(cpu.pc+2+((rel if rel<128 else rel-256) if take else 0))&65535
        return 4 if take else 2
    if op in (0xed,0xe5):  # SBC abs / zp
        addr=mem[(cpu.pc+1)&65535]|(mem[(cpu.pc+2)&65535]<<8)
        if op==0xe5: addr=0x2000|mem[(cpu.pc+1)&65535]
        v=mem[addr]; a=cpu.a; total=a-v-(1-(cpu.p&1))
        cpu.p=(cpu.p&~0x41)|int(total>=0)|(0x40 if ((a^v)&(a^total)&0x80) else 0)
        cpu.a=total&255; cpu_model.nz(cpu,cpu.a); cpu.pc=(cpu.pc+(2 if op==0xe5 else 3))&65535
        return 4 if op==0xe5 else 5
    # The list checker currently needs no BCS. Add it here for $4C2A.
    if mem[cpu.pc] == 0xa4:  # LDY zero page
        cpu.y=mem[0x2000|mem[(cpu.pc+1)&65535]]
        cpu_model.nz(cpu,cpu.y); cpu.pc=(cpu.pc+2)&65535
        return 4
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
    # The record path now validates the saved stream mappings on return.
    # This legacy instruction vector starts with the same mapped banks.
    image[0x3b7e:0x3b82]=bytes.fromhex("81 69 6a 6b")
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
    # $3BDE stores two bytes, advances the pointer and calls the bit reader.
    # Source code comes from Track 02. The small RAM/flag vectors are
    # constructed instruction tests, not captured gameplay state.
    assert image[0x3bde:0x3bf5]==bytes.fromhex(
        "c2 a5 30 91 34 c8 a5 31 91 34 18 a5 34 69 02 85 34 90 02 e6 35 44 35")
    assert image[0x3c2a:0x3c59]==bytes.fromhex(
        "64 10 a4 14 a2 08 c6 0f f0 0a 26 0e 26 10 26 11 88 d0 f3 60 "
        "b2 2e 85 0e e6 2e d0 02 e6 2f 86 0f a5 12 d0 02 c6 13 c6 12 "
        "d0 e0 a5 13 d0 dc 60")
    bit_frames=[(0,0x3b91),(2,0x3560),(4,0x3548),(6,0x3141),
        (8,0x0080),(10,0x3117),(12,0x4f64),(14,0x4c29),(16,0x4a18),
        (18,0x42bc),(20,0x429c),(22,0x2468),(24,0x401d)]
    total=0
    for dest in (0x50fc,0x50ff):
        for remaining,shifts,words in ((1,1,1),(2,3,1)):
            mem=image.copy(); stack(mem,0xe0,bit_frames)
            mem[0x3b7e:0x3b82]=bytes.fromhex("7c 7d 7e 7f")
            mem[0x2030:0x2032]=bytes.fromhex("12 34")
            mem[0x2034:0x2036]=dest.to_bytes(2,"little")
            mem[0x202e:0x2030]=bytes.fromhex("ff 50")
            mem[0x200e]=0xa5; mem[0x200f]=remaining
            mem[0x2012]=words; mem[0x2013]=0; mem[0x2014]=shifts
            cpu=cpu_model.CPU(0x3bde,0x55,0x12,0x34,0,0xe0)
            for _ in range(500):
                if cpu.pc==0x3bf5: break
                owner=10 if 0x3c2a<=cpu.pc<=0x3c58 else 9
                compare(dll,mem,cpu,owner); total+=1
            else: raise AssertionError(f"bit reader did not return: {cpu.pc:04x}")
            assert cpu.sp==0xe0
            assert mem[dest:dest+2]==bytes.fromhex("12 34")
            assert int.from_bytes(mem[0x2034:0x2036],"little")==((dest+2)&65535)
    # Exercise both outcomes and cycle counts of each branch independently.
    for pc,owner,layout,flag,targets in (
        (0x3bef,9,bit_frames,1,(0x3bf3,0x3bf1)),
        (0x3c4c,10,[(0,0x3bf4)]+[(off+2,v) for off,v in bit_frames],2,
            (0x3c50,0x3c4e)),
        (0x3c52,10,[(0,0x3bf4)]+[(off+2,v) for off,v in bit_frames],2,
            (0x3c34,0x3c54)),
        (0x3c56,10,[(0,0x3bf4)]+[(off+2,v) for off,v in bit_frames],2,
            (0x3c34,0x3c58))):
        for flag_set in (0,1):
            mem=image.copy(); stack(mem,0xe0,layout)
            mem[0x3b7e:0x3b82]=bytes.fromhex("7c 7d 7e 7f")
            cpu=cpu_model.CPU(pc,0,0,0,flag if flag_set else 0,0xe0)
            compare(dll,mem,cpu,owner); total+=1
            assert cpu.pc==targets[flag_set]
    for pc,owner,layout in (
        (0x3bde,9,bit_frames),
        (0x3c2a,10,[(0,0x3bf4)]+[(off+2,v) for off,v in bit_frames])):
        mem=image.copy(); stack(mem,0xe0,layout)
        mem[0x3b7e:0x3b82]=bytes.fromhex("7c 7d 7e 7f")
        for off,_ in layout:
            if off==(22 if owner==9 else 24): continue
            bad=mem.copy(); bad[0x2100|((0xe0+off+1)&255)] ^= 1
            reject(dll,bad,cpu_model.CPU(pc,0,0,0,0,0xe0),owner)
        bad=mem.copy(); bad[pc]^=1
        reject(dll,bad,cpu_model.CPU(pc,0,0,0,0,0xe0),owner)
    print(f"{edition}: {total} $3BDE/$3C2A bit-stream comparisons and guard rejection passed")
    print(f"{edition}: {count} stage record/reset/scan comparisons and frame rejection passed")


def compare_tail(dll, mem, cpu, mpr, owner):
    expected=mem.copy(); ref=cpu_model.CPU.from_buffer_copy(cpu)
    ref_mpr=list(mpr); oldpc=cpu.pc
    op=expected[ref.pc]
    if op==0x53:  # TAM changes the selected mapping, not flags.
        mask=expected[(ref.pc+1)&65535]
        assert mask in (8,16,32,64)
        ref_mpr[mask.bit_length()-1]=ref.a
        ref.pc=(ref.pc+2)&65535; wanted=5
    else:
        wanted=step_ref(expected,ref)
    cycles=C.c_uint(999)
    runner=dll.stage_run_boot if owner in (22,23,24) else dll.stage_run_tail
    result=runner((C.c_uint8*65536).from_buffer(mem),
        C.byref(cpu),C.byref(cycles),mpr,owner-22 if owner in (22,23,24) else owner)
    assert result and cpu_model.state(cpu)==cpu_model.state(ref) and cycles.value==wanted and mem==expected and list(mpr)==ref_mpr, (
        f"owner={owner} pc={oldpc:04x} result={result} state={cpu_model.state(cpu)} "
        f"expected={cpu_model.state(ref)} cycles={cycles.value}/{wanted} mpr={list(mpr)}/{ref_mpr}")


def verify_tail(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    assert image[0x3bf5:0x3c09]==bytes.fromhex(
        "a5 10 d0 0a a5 11 c9 01 d0 04 e6 14 80 f0 a5 12 05 13 f0 20")
    assert image[0x3c83:0x3c96]==bytes.fromhex(
        "a5 11 f0 02 10 0d 44 e3 a5 10 92 30 e6 30 d0 02 e6 31 60")
    assert image[0x3c0b:0x3c0f]==bytes.fromhex("44 4c 44 1b")
    assert image[0x3c59:0x3c6e]==bytes.fromhex(
        "ad 7e 3b 53 08 ad 7f 3b 53 10 ad 80 3b 53 20 ad 81 3b 53 40 60")
    assert image[0x3c6e:0x3c83]==bytes.fromhex(
        "ad 82 3b 53 08 ad 83 3b 53 10 ad 84 3b 53 20 ad 85 3b 53 40 60")
    assert image[0x3b92:0x3ba4]==bytes.fromhex(
        "38 a5 30 ed 7c 3b 8d 7c 3b a5 31 ed 7d 3b 8d 7d 3b 60")
    outer=[(0,0x3b91),(2,0x3560),(4,0x3548),(6,0x3141),(8,0x0080),
           (10,0x3117),(12,0x4f64),(14,0x4c29),(16,0x4a18),
           (18,0x42bc),(20,0x429c),(22,0x2468),(24,0x401d)]
    def setup():
        mem=image.copy(); stack(mem,0xe0,outer)
        mem[0x3b7e:0x3b82]=bytes.fromhex("7c 7d 7e 7f")
        mem[0x3b82:0x3b86]=bytes.fromhex("68 69 6a 6b")
        mem[0x3b7c:0x3b7e]=bytes.fromhex("56 34")
        mem[0x2030:0x2032]=bytes.fromhex("ff 60")
        return mem
    def mapping(dest=False):
        return (C.c_uint8*8)(0xff,0xf8,0x80,*(
            (0x68,0x69,0x6a,0x6b) if dest else (0x7c,0x7d,0x7e,0x7f)),0)
    count=0
    # Construct only CPU inputs and frame layouts. Instruction bytes are
    # authenticated from the original track, not a fabricated program.
    for a,b,c,d,endpoint in ((0,0,0,0,0x3561),(0,1,1,0,0x3bf3),
                              (0,2,1,0,0x3c09),(1,0,1,0,0x3c09),
                              (0,2,0,1,0x3c09)):
        mem=setup(); mem[0x2010:0x2014]=bytes((a,b,c,d))
        cpu=cpu_model.CPU(0x3bf5,0x55,0x12,0x34,0,0xe0); mpr=mapping()
        for _ in range(40):
            if cpu.pc==endpoint: break
            compare_tail(dll,mem,cpu,mpr,11); count+=1
        else: raise AssertionError(f"3bf5 did not reach {endpoint:04x}: {cpu.pc:04x}")
        if endpoint==0x3561:
            assert cpu.sp==0xe4 and mem[0x3b7c:0x3b7e]==bytes.fromhex("a9 2c")
        elif endpoint==0x3bf3:
            assert mem[0x2014]==1 and cpu.sp==0xe0
        else: assert cpu.sp==0xe0
    # Both direct emission and the bank-switched path, including pointer carry.
    for mode in (0,1,0x80):
        mem=setup(); stack(mem,0xde,[(0,0x3c0a)]+[(o+2,v) for o,v in outer])
        mem[0x2010]=0x5a; mem[0x2011]=mode
        cpu=cpu_model.CPU(0x3c83,0x55,0x12,0x34,0,0xde); mpr=mapping()
        for _ in range(60):
            if cpu.pc in (0x3c0b,0x3c96): break
            compare_tail(dll,mem,cpu,mpr,12); count+=1
        else: raise AssertionError(f"3c83 did not reach boundary: {cpu.pc:04x}")
        if mode==1:
            assert cpu.pc==0x3c96 and mem[0x60ff]==0
            assert mem[0x2030:0x2032]==bytes.fromhex("ff 60")
            assert list(mpr)[3:7]==[0x7c,0x7d,0x7e,0x7f]
            continue
        assert cpu.pc==0x3c0b
        assert mem[0x60ff]==0x5a and mem[0x2030:0x2032]==bytes.fromhex("00 61")
        switched=mode in (0,0x80)
        assert list(mpr)[3:7]==list((0x68,0x69,0x6a,0x6b) if switched else (0x7c,0x7d,0x7e,0x7f))
        for _ in range(30):
            if cpu.pc==0x3c0d: break
            compare_tail(dll,mem,cpu,mpr,13); count+=1
        else: raise AssertionError(f"3c0b did not restore: {cpu.pc:04x}")
        assert list(mpr)[3:7]==[0x7c,0x7d,0x7e,0x7f]
        compare_tail(dll,mem,cpu,mpr,13); count+=1  # BSR to the bit reader
        assert cpu.pc==0x3c2a
        mem[0x200f]=1; mem[0x2012]=1; mem[0x2013]=0; mem[0x2014]=1
        mem[0x202e:0x2030]=bytes.fromhex("ff 50"); mem[0x50ff]=0x12
        for _ in range(100):
            if cpu.pc==0x3c0f: break
            compare_tail(dll,mem,cpu,mpr,10); count+=1
        else: raise AssertionError(f"3c2a did not return: {cpu.pc:04x}")
    # Fixed caller frames, source and mapping are guarded before any step.
    for owner,pc,sp,layout,dest in (
        (11,0x3bf5,0xe0,outer,False),
        (12,0x3c83,0xde,[(0,0x3c0a)]+[(o+2,v) for o,v in outer],False),
        (13,0x3c0b,0xe0,outer,True)):
        for off,_ in layout:
            if off in ((8,22) if owner!=12 else (10,24)): continue  # saved data
            mem=setup(); stack(mem,sp,layout); mem[0x2100|((sp+off+1)&255)]^=1
            cpu=cpu_model.CPU(pc,0,0,0,0,sp); mpr=mapping(dest)
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            result=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),
                                      C.byref(cycles),mpr,owner)
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, (owner,hex(pc),off,result)
        for corrupt in ("code","mapping"):
            mem=setup(); stack(mem,sp,layout); cpu=cpu_model.CPU(pc,0,0,0,0,sp); mpr=mapping(dest)
            if corrupt=="code": mem[pc]^=1
            else: mpr[3]^=1
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            result=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),
                                      C.byref(cycles),mpr,owner)
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999
    print(f"{edition}: {count} $3BF5/$3C83/$3C0B comparisons and rejection passed")


def verify_next(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    assert image[0x3c0f:0x3c29]==bytes.fromhex(
        "a5 10 d0 0a a5 11 c9 01 d0 04 e6 14 80 f0 a5 12 05 13 f0 06 44 5e 44 32 80 b5")
    outer=[(0,0x3b91),(2,0x3560),(4,0x3548),(6,0x3141),(8,0x0080),
           (10,0x3117),(12,0x4f64),(14,0x4c29),(16,0x4a18),
           (18,0x42bc),(20,0x429c),(22,0x2468),(24,0x401d)]
    def setup():
        mem=image.copy(); stack(mem,0xe0,outer)
        mem[0x3b7e:0x3b82]=bytes.fromhex("7c 7d 7e 7f")
        mem[0x3b82:0x3b86]=bytes.fromhex("68 69 6a 6b")
        mem[0x2030:0x2032]=bytes.fromhex("ff 60")
        return mem
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x7c,0x7d,0x7e,0x7f,0)
    count=0
    # Construct branch inputs only. The instructions are read from the pinned disc.
    for a,b,c,d,endpoint in ((0,0,0,0,0x3c29),(0,1,1,0,0x3c0d),
                             (0,2,1,0,0x3c23),(1,0,1,0,0x3c23),
                             (0,2,0,1,0x3c23)):
        mem=setup(); mem[0x2010:0x2014]=bytes((a,b,c,d))
        cpu=cpu_model.CPU(0x3c0f,0x55,0x12,0x34,0,0xe0); mpr=mapping()
        for _ in range(30):
            if cpu.pc==endpoint: break
            compare_tail(dll,mem,cpu,mpr,14); count+=1
        else: raise AssertionError(f"3c0f failed to reach {endpoint:04x}: {cpu.pc:04x}")
        assert mem[0x2014]==int(endpoint==0x3c0d) and cpu.sp==0xe0
    # The alternate BSR $3C83 must return to $3C25, then restore stream banks
    # via the distinct $3C26 frame and continue at $3C27.
    for mode in (0,0x80):
        mem=setup(); mem[0x2010]=0x5a; mem[0x2011]=mode; mem[0x2012]=1
        cpu=cpu_model.CPU(0x3c23,0x55,0x12,0x34,0,0xe0); mpr=mapping()
        for _ in range(90):
            if cpu.pc==0x3bde: break
            if cpu.pc==0x3c23 or cpu.pc==0x3c25 or cpu.pc==0x3c27:
                owner=14
            elif 0x3c83<=cpu.pc<=0x3c95 or 0x3c6e<=cpu.pc<=0x3c82:
                owner=12
            elif 0x3c59<=cpu.pc<=0x3c6d:
                owner=13
            else: raise AssertionError(f"unexpected alternate path {cpu.pc:04x}")
            compare_tail(dll,mem,cpu,mpr,owner); count+=1
        else: raise AssertionError(f"alternate path did not finish: {cpu.pc:04x}")
        assert cpu.sp==0xe0 and list(mpr)[3:7]==[0x7c,0x7d,0x7e,0x7f]
        assert mem[0x60ff]==0x5a and mem[0x2030:0x2032]==bytes.fromhex("00 61")
    for off,_ in outer:
        if off in (8,22): continue  # saved data, with bank byte checked separately
        mem=setup(); mem[0x2100|((0xe0+off+1)&255)]^=1
        cpu=cpu_model.CPU(0x3c0f,0,0,0,0,0xe0); mpr=mapping()
        before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
        result=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,14)
        assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, off
    for corrupt in ("code","bank","mapping"):
        mem=setup(); cpu=cpu_model.CPU(0x3c0f,0,0,0,0,0xe0); mpr=mapping()
        if corrupt=="code": mem[0x3c0f]^=1
        elif corrupt=="bank": mem[0x2100|((0xe0+9)&255)]^=1
        else: mpr[3]^=1
        before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
        result=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,14)
        assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, corrupt
    print(f"{edition}: {count} $3C0F alternate call/return comparisons and guard rejection passed")


def verify_header(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    assert image[0x355e:0x3565]==bytes.fromhex("20 86 3b 20 7f 36 60")
    assert image[0x3b86:0x3ba4]==bytes.fromhex(
        "a5 30 8d 7c 3b a5 31 8d 7d 3b 44 1b 38 a5 30 ed 7c 3b 8d 7c 3b "
        "a5 31 ed 7d 3b 8d 7d 3b 60")
    assert image[0x3ba4:0x3bad]==bytes.fromhex("a9 01 85 0f a9 09 85 14 60")
    assert image[0x3bad:0x3bde]==bytes.fromhex(
        "a5 2e 85 32 85 34 a5 2f 85 33 85 35 a0 02 b1 2e 85 00 c8 b1 2e 85 01 "
        "38 a5 00 e9 05 85 12 a5 01 e9 00 85 13 18 a5 2e 69 06 85 2e 90 02 e6 2f "
        "44 c6")
    outer=[(0,0x3548),(2,0x3141),(4,0x0080),(6,0x3117),(8,0x4f64),
           (10,0x4c29),(12,0x4a18),(14,0x42bc),(16,0x429c),(18,0x2468),(20,0x401d)]
    def setup():
        mem=image.copy(); stack(mem,0xe0,outer)
        mem[0x3b7e:0x3b82]=bytes.fromhex("7c 7d 7e 7f")
        mem[0x3b82:0x3b86]=bytes.fromhex("68 69 6a 6b")
        mem[0x2030:0x2032]=bytes.fromhex("ff 60")
        return mem
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x7c,0x7d,0x7e,0x7f,0)
    count=0
    # Header arithmetic with low-byte borrow and stream-pointer carry.
    # Header bytes are taken from the authenticated code image.
    for ptr in (0x3c20,0x3cfa,0x3cfd):
        mem=setup(); mem[0x202e:0x2030]=ptr.to_bytes(2,"little")
        cpu=cpu_model.CPU(0x355e,0x55,0x12,0x34,0,0xe0); mpr=mapping()
        for _ in range(80):
            if cpu.pc==0x3bde: break
            if 0x3ba4<=cpu.pc<=0x3bdc:
                owner=16
            else:
                owner=15
            compare_tail(dll,mem,cpu,mpr,owner); count+=1
        else: raise AssertionError(f"header did not reach bit writer: {cpu.pc:04x}")
        assert cpu.sp==0xdc and mem[0x202e:0x2030]==(ptr+6).to_bytes(2,"little")
        assert mem[0x3b7c:0x3b7e]==bytes.fromhex("ff 60")
        assert mem[0x200f]==1 and mem[0x2014]==9
    for owner,pc,sp,layout in (
        (15,0x355e,0xe0,outer),
        (16,0x3bad,0xdc,[(0,0x3b91),(2,0x3560)]+[(o+4,v) for o,v in outer])):
        for off,_ in layout:
            if off==(18 if owner==15 else 22): continue  # saved stream pointer
            mem=setup(); stack(mem,sp,layout); mem[0x2100|((sp+off+1)&255)]^=1
            cpu=cpu_model.CPU(pc,0,0,0,0,sp); mpr=mapping()
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            result=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,owner)
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, (owner,off)
        for corrupt in ("code","mapping"):
            mem=setup(); cpu=cpu_model.CPU(pc,0,0,0,0,sp); mpr=mapping()
            if corrupt=="code": mem[pc]^=1
            else: mpr[3]^=1
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            result=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,owner)
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999
    print(f"{edition}: {count} $355E/$3BAD header comparisons and guard rejection passed")


def verify_backref(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    assert image[0x3c96:0x3cbc]==bytes.fromhex(
        "38 a5 10 e9 01 85 10 a5 11 e9 01 85 11 06 10 26 11 18 a5 10 65 32 "
        "85 10 a5 11 65 33 85 11 85 37 a5 10 85 36 44 9d")
    code=bytes.fromhex(
        "c2 b1 36 85 02 c8 b1 36 85 03 38 c8 b1 36 e5 02 85 04 c8 b1 36 e5 03 "
        "85 05 a5 02 85 36 a5 03 85 37 44 8f a6 04 f0 1f c2 b1 36 91 30 c8 "
        "ca d0 f8 18 a5 36 65 04 85 36 90 02 e6 37 18 a5 30 65 04 85 30 "
        "90 02 e6 31")
    assert image[0x3cbc:0x3d02]==code
    outer=[(0,0x3c0a),(2,0x3b91),(4,0x3560),(6,0x3548),(8,0x3141),
           (10,0x0080),(12,0x3117),(14,0x4f64),(16,0x4c29),(18,0x4a18),
           (20,0x42bc),(22,0x429c),(24,0x2468),(26,0x401d)]
    def setup():
        mem=image.copy(); stack(mem,0xe0,outer)
        mem[0x3b7e:0x3b82]=bytes.fromhex("7c 7d 7e 7f")
        mem[0x3b82:0x3b86]=bytes.fromhex("68 69 6a 6b")
        return mem
    def mapping(dest=False):
        return (C.c_uint8*8)(0xff,0xf8,0x80,*(
            (0x68,0x69,0x6a,0x6b) if dest else (0x7c,0x7d,0x7e,0x7f)),0)
    count=0
    # Original CD bytes supply the four-byte copy header. The test maps that
    # header into a controlled instruction vector, not a captured game state.
    sector=237 if edition=="jp" else 238
    header=track[sector*2352+16+1334:sector*2352+16+1338]
    assert header==bytes.fromhex("bc 30 c0 30")
    # Exercise $3CBC independently before the $3C96 caller path.
    for carry_frame in (0x3c0a,0x3c24):
        mem=setup(); stack(mem,0xe0,[(0,carry_frame)])
        mem[0x3200:0x3204]=header
        mem[0x2036:0x2038]=bytes.fromhex("00 32")
        mem[0x2030:0x2032]=bytes.fromhex("bd 30")
        mem[0x30bc]=image[0x3c0f]
        cpu=cpu_model.CPU(0x3cbc,0x55,0x12,0x34,0,0xe0); mpr=mapping()
        for _ in range(150):
            if cpu.pc==0x3d02: break
            owner=12 if 0x3c6e<=cpu.pc<=0x3c82 else 18
            compare_tail(dll,mem,cpu,mpr,owner); count+=1
        else: raise AssertionError(f"3cbc did not finish: {cpu.pc:04x}")
        assert mem[0x30bd:0x30c1]==bytes([image[0x3c0f]])*4
    for carry_frame in (0x3c0a,0x3c24):
        for size in (0,4):
            mem=setup(); stack(mem,0xe0,[(0,carry_frame)])
            # $2010/$2011 and $2032/$2033 produce header address $3200.
            mem[0x2010:0x2012]=bytes.fromhex("02 01")
            mem[0x2032:0x2034]=bytes.fromhex("fe 31")
            mem[0x2012:0x2015]=bytes.fromhex("01 00 01")
            mem[0x200f]=1; mem[0x202e:0x2030]=bytes.fromhex("20 3c")
            mem[0x3200:0x3204]=header if size else header[:2]*2
            # Forward overlap: byte at $30BC is copied to $30BD onward.
            mem[0x2030:0x2032]=bytes.fromhex("bd 30")
            mem[0x30bc]=image[0x3c0f]
            cpu=cpu_model.CPU(0x3c96,0x55,0x12,0x34,0,0xe0); mpr=mapping()
            for _ in range(250):
                if cpu.pc==0x3d02: break
                if 0x3c96<=cpu.pc<=0x3cba: owner=17
                elif 0x3c59<=cpu.pc<=0x3c6d: owner=13
                elif 0x3c6e<=cpu.pc<=0x3c82: owner=12
                elif 0x3cbc<=cpu.pc<=0x3d02: owner=18
                else: raise AssertionError(f"unexpected backref {cpu.pc:04x}")
                compare_tail(dll,mem,cpu,mpr,owner); count+=1
            else: raise AssertionError(f"backref did not finish: {cpu.pc:04x}")
            assert cpu.sp==0xe0 and list(mpr)[3:7]==[0x68,0x69,0x6a,0x6b]
            assert mem[0x2030:0x2032]==(0x30bd+size).to_bytes(2,"little")
            if size: assert mem[0x30bd:0x30c1]==bytes([image[0x3c0f]])*4
    for owner,pc,layout,dest in (
        (17,0x3c96,outer,False),(18,0x3cbc,outer,False),
        (12,0x3c6e,[(0,0x3cde)]+[(o+2,v) for o,v in outer],False)):
        for corrupt in ("frame","code","mapping"):
            mem=setup(); sp=0xde if owner==12 else 0xe0
            stack(mem,sp,layout); cpu=cpu_model.CPU(pc,0,0,0,0,sp); mpr=mapping(dest)
            if corrupt=="frame": mem[0x2100|((sp+1)&255)]^=1
            elif corrupt=="code": mem[pc]^=1
            else: mpr[3]^=1
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            result=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,owner)
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, (owner,corrupt)
    print(f"{edition}: {count} $3C96/$3CBC back-reference comparisons and guard rejection passed")


def verify_transfer(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    assert image[0x3d02:0x3d1e]==bytes.fromhex(
        "a6 05 f0 24 a5 36 8d 1e 3d a5 37 8d 1f 3d a5 30 8d 20 3d "
        "a5 31 8d 21 3d 8e 23 3d 73")
    assert image[0x3d24:0x3d2b]==bytes.fromhex("18 8a 65 31 85 31 60")
    outer=[(0,0x3c0a),(2,0x3b91),(4,0x3560),(6,0x3548),(8,0x3141),
           (10,0x0080),(12,0x3117),(14,0x4f64),(16,0x4c29),(18,0x4a18),
           (20,0x42bc),(22,0x429c),(24,0x2468),(26,0x401d)]
    def setup(frame):
        mem=image.copy(); stack(mem,0xe0,outer); stack(mem,0xe0,[(0,frame)])
        mem[0x3b82:0x3b86]=bytes.fromhex("68 69 6a 6b")
        mem[0x6000:0x6300]=image[0x3000:0x3300]
        return mem
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0)
    count=0
    # TII is atomic for IRQ sampling. Its bytes are original track payload
    # placed in a controlled CD-RAM instruction vector.
    for frame in (0x3c0a,0x3c24):
        for size,src,dst in ((0,0x6000,0x6001),(1,0x6000,0x6001),
                             (2,0x6000,0x7f80),(1,0x6001,0x6000)):
            mem=setup(frame)
            mem[0x2036:0x2038]=src.to_bytes(2,"little")
            mem[0x2030:0x2032]=dst.to_bytes(2,"little")
            mem[0x2005]=size
            cpu=cpu_model.CPU(0x3d02,0x55,0x12,0x34,0,0xe0); mpr=mapping()
            for _ in range(30):
                if cpu.pc in (0x3c0b,0x3c25): break
                compare_tail(dll,mem,cpu,mpr,19); count+=1
            else: raise AssertionError(f"3d02 did not return: {cpu.pc:04x}")
            assert cpu.pc==(0x3c0b if frame==0x3c0a else 0x3c25)
            assert cpu.sp==0xe2
            assert mem[0x2030:0x2032]==(dst+(size<<8)).to_bytes(2,"little")
            if size==1 and dst==0x6001:
                assert mem[0x6001:0x6101]==bytes([image[0x3000]])*256
    # Reject corrupt operands and transfers crossing out of CD RAM before
    # modifying memory. The preflight also rejects an invalid saved frame.
    for problem in ("length","source","destination","frame","code","mapping"):
        mem=setup(0x3c0a); cpu=cpu_model.CPU(0x3d1d,0,1,0,0,0xe0); mpr=mapping()
        mem[0x3d1e:0x3d24]=bytes.fromhex("00 60 00 61 00 01")
        if problem=="length": mem[0x3d22]=1
        elif problem=="source": mem[0x3d1e:0x3d20]=bytes.fromhex("80 df")
        elif problem=="destination": mem[0x3d20:0x3d22]=bytes.fromhex("80 df")
        elif problem=="frame": mem[0x2100|0xe1]^=1
        elif problem=="code": mem[0x3d02]^=1
        else: mpr[3]^=1
        before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
        result=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,19)
        assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, problem
    print(f"{edition}: {count} $3D02 TII/return comparisons and guard rejection passed")


def verify_resume(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    assert image[0x3561:0x3565]==bytes.fromhex("20 7f 36 60")
    assert image[0x367f:0x3692]==bytes.fromhex(
        "ad 7c 3b 8d 06 30 8d d0 37 ad 7d 3b 8d 07 30 8d d1 37 60")
    outer=[(0,0x3548),(2,0x3141),(4,0x0080),(6,0x3117),(8,0x4f64),
           (10,0x4c29),(12,0x4a18),(14,0x42bc),(16,0x429c),(18,0x2468),(20,0x401d)]
    def setup():
        mem=image.copy(); stack(mem,0xe0,outer)
        mem[0x3b7e:0x3b82]=bytes.fromhex("7c 7d 7e 7f")
        mem[0x3b7c:0x3b7e]=bytes.fromhex("56 34")
        return mem
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x7c,0x7d,0x7e,0x7f,0)
    mem=setup(); cpu=cpu_model.CPU(0x3561,0x55,0x12,0x34,0,0xe0); mpr=mapping()
    count=0
    while cpu.pc!=0x3564 and count<12:
        compare_tail(dll,mem,cpu,mpr,20); count+=1
    assert cpu.pc==0x3564 and cpu.sp==0xe0 and cpu.a==0x34
    assert mem[0x3006:0x3008]==mem[0x37d0:0x37d2]==bytes.fromhex("56 34")
    for pc,sp,layout in ((0x3561,0xe0,outer),(0x367f,0xde,[(0,0x3563)]+[(o+2,v) for o,v in outer])):
        for corrupt in ("frame","code","mapping"):
            mem=setup(); stack(mem,sp,layout); cpu=cpu_model.CPU(pc,0,0,0,0,sp); mpr=mapping()
            if corrupt=="frame": mem[0x2100|((sp+1)&255)]^=1
            elif corrupt=="code": mem[pc]^=1
            else: mpr[3]^=1
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            result=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,20)
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999
    print(f"{edition}: {count} $3561/$367F resume comparisons and guard rejection passed")


def verify_record_finish(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    assert image[0x3549:0x354e]==bytes.fromhex("20 9b 32 18 60")
    outer=[(0,0x3141),(2,0x0080),(4,0x3117),(6,0x4f64),
           (8,0x4c29),(10,0x4a18),(12,0x42bc),(14,0x429c),(16,0x2468),(18,0x401d)]
    def setup():
        mem=image.copy(); stack(mem,0xe0,outer)
        mem[0x3b7e:0x3b82]=bytes.fromhex("7c 7d 7e 7f")
        return mem
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x7c,0x7d,0x7e,0x7f,0)
    count=0
    for carry in (0,1):
        mem=setup(); cpu=cpu_model.CPU(0x3549,0x55,0x12,0x34,carry,0xe0); mpr=mapping()
        compare_tail(dll,mem,cpu,mpr,21); count+=1
        assert cpu.pc==0x329b and cpu.sp==0xde
        assert mem[0x21df:0x21e1]==bytes.fromhex("4b 35")
        # The nested $329B routine is independently owned. Its return is
        # represented by the real RTS instruction and its actual frame.
        cpu.pc=0x354c
        cpu.sp=0xe0
        for _ in range(2):
            compare_tail(dll,mem,cpu,mpr,21); count+=1
        assert cpu.pc==0x3142 and cpu.sp==0xe2 and not (cpu.p&1)
    for problem in ("frame","code","mapping"):
        mem=setup(); cpu=cpu_model.CPU(0x3549,0,0,0,0,0xe0); mpr=mapping()
        if problem=="frame": mem[0x21e1]^=1
        elif problem=="code": mem[0x3549]^=1
        else: mpr[3]^=1
        before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
        result=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,21)
        assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999
    print(f"{edition}: {count} $3549 handoff/CLC/RTS comparisons and guard rejection passed")


def verify_boot_extension(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    bank_start=(224 if edition=="jp" else 225)+0x3e7
    start=bank_start*2048
    image[0x4000:0x6000]=bytes(track[(a//2048)*2352+16+a%2048]
                                 for a in range(start,start+8192))
    assert image[0x329b:0x32a8]==bytes.fromhex("ac 00 30 20 fd 31 b1 00 f0 36 8c 7a 30")
    assert image[0x32ac:0x32b2]==bytes.fromhex("18 6d 08 30 53 08")
    assert image[0x4c2a:0x4c30]==bytes.fromhex("b0 03 20 f4 4e 60")
    outer=[(0,0x354b),(2,0x3141),(4,0x0080),(6,0x3117),(8,0x4f64),
           (10,0x4c29),(12,0x4a18),(14,0x42bc),(16,0x429c),(18,0x2468),(20,0x401d)]
    def setup():
        mem=image.copy(); stack(mem,0xe0,outer)
        mem[0x3b7e:0x3b82]=bytes.fromhex("7c 7d 7e 7f")
        mem[0x3000]=0
        return mem
    def mapping(banks=(0x7c,0x7d,0x7e,0x7f)):
        return (C.c_uint8*8)(0xff,0xf8,0x80,*banks,0)
    count=0
    # The descriptor terminator returns directly. The nonzero descriptor
    # reaches the first nested BSR, whose body is a separate owner.
    for marker in (0,1):
        mem=setup(); mem[0x307b]=marker
        cpu=cpu_model.CPU(0x329b,0x55,0x12,0x34,0,0xe0); mpr=mapping()
        for _ in range(24):
            if cpu.pc in (0x354c,0x32a8): break
            compare_tail(dll,mem,cpu,mpr,22); count+=1
        else: raise AssertionError(f"329b prefix did not finish: {cpu.pc:04x}")
        assert cpu.pc==(0x354c if marker==0 else 0x32a8)
        assert cpu.sp==(0xe2 if marker==0 else 0xe0)
    # Enter the authentic bank-changing suffix with a controlled accumulator
    # and original code. Each TAM is compared with the live mapping.
    for bank in (0x68,0x6c,0x80,0x84):
        mem=setup(); mem[0x3008]=bank-4
        mem[0x2000:0x2002]=bytes.fromhex("00 60")
        mem[0x6001:0x6004]=bytes((5,6,7))
        cpu=cpu_model.CPU(0x32ac,4,0x12,0,0,0xe0); mpr=mapping()
        for _ in range(40):
            if cpu.pc==0x354c: break
            compare_tail(dll,mem,cpu,mpr,22); count+=1
        else: raise AssertionError(f"329b remap did not return: {cpu.pc:04x}")
        assert list(mpr)[3:7]==list(range(bank,bank+4)) and cpu.sp==0xe2
    # $4C2A has two carry outcomes. The nested call is a handoff, and
    # the carry-set path returns through the caller's actual frame.
    for carry in (0,1):
        mem=setup(); stack(mem,0xe0,[(0,0x4a18),(2,0x42bc),(4,0x429c),
                                     (6,0x2468),(8,0x401d)])
        cpu=cpu_model.CPU(0x4c2a,0x55,0x12,0x34,carry,0xe0)
        mpr=mapping((0x68,0x69,0x6a,0x6b))
        for _ in range(3):
            if cpu.pc in (0x4ef4,0x4a19): break
            compare_tail(dll,mem,cpu,mpr,23); count+=1
        assert cpu.pc==(0x4a19 if carry else 0x4ef4)
        assert cpu.sp==(0xe2 if carry else 0xde)
    for bank in range(0x68,0x85,4):
        mem=setup(); stack(mem,0xe0,[(0,0x4a18),(2,0x42bc),(4,0x429c),
                                     (6,0x2468),(8,0x401d)])
        cpu=cpu_model.CPU(0x4c2a,0,0,0,0,0xe0); mpr=mapping(tuple(range(bank,bank+4)))
        compare_tail(dll,mem,cpu,mpr,23); count+=1
    # A taken $4C2C call reaches the live $4EF4 prefix under the same
    # selected mapping. Stop at its first nested service call.
    for bank in (0x68,0x84):
        mem=setup(); stack(mem,0xe0,[(0,0x4c2e),(2,0x4a18),(4,0x42bc),
                                     (6,0x429c),(8,0x2468),(10,0x401d)])
        cpu=cpu_model.CPU(0x4ef4,0,0,0,0,0xe0)
        mpr=mapping(tuple(range(bank,bank+4)))
        for _ in range(12):
            if cpu.pc==0x4f31: break
            compare_tail(dll,mem,cpu,mpr,22); count+=1
        else: raise AssertionError(f"4EF4 prefix failed: {cpu.pc:04x}")
        assert cpu.sp==0xde
    for pc in (0x329b,0x32ac):
        for problem in ("frame","code","mapping"):
            mem=setup(); cpu=cpu_model.CPU(pc,0,0,0,0,0xe0); mpr=mapping()
            if problem=="frame": mem[0x21e1]^=1
            elif problem=="code": mem[pc]^=1
            else: mpr[3]^=1
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            result=dll.stage_run_boot((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,0)
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, (hex(pc),problem)
    # Noncontiguous/unaligned banks, bad frames and code must reject.
    for problem in ("bank","alignment","frame","code"):
        mem=setup(); stack(mem,0xe0,[(0,0x4a18),(2,0x42bc),(4,0x429c),
                                     (6,0x2468),(8,0x401d)])
        cpu=cpu_model.CPU(0x4c2a,0,0,0,0,0xe0); mpr=mapping((0x68,0x69,0x6a,0x6b))
        if problem=="bank": mpr[4]^=1
        elif problem=="alignment":
            for j in range(4): mpr[3+j]=0x69+j
        elif problem=="frame": mem[0x21e1]^=1
        else: mem[0x4c2a]^=1
        before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
        result=dll.stage_run_boot((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,1)
        assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, problem
    print(f"{edition}: {count} $329B/$4C2A boot comparisons and guard rejection passed")


def verify_boot_services(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    start=((224 if edition=="jp" else 225)+0x3e7)*2048
    image[0x4000:0x6000]=bytes(track[(a//2048)*2352+16+a%2048]
                                 for a in range(start,start+8192))
    assert image[0x4f31:0x4f48]==bytes.fromhex(
        "a9 7c 85 02 a9 4d 85 03 ad 7b 4d 0a a8 b1 02 85 00 c8 b1 02 85 01 60")
    assert image[0x3879:0x38c3]==bytes.fromhex(
        "b2 00 20 c4 38 18 69 03 a8 ad cc 37 91 00 ad cd 37 c8 91 00 c8 "
        "a2 01 02 b1 00 02 91 00 c8 e8 02 b1 00 02 91 00 c8 ad d0 37 "
        "91 00 c8 ad d1 37 91 00 a0 01 18 ad d0 37 71 00 91 00 "
        "ad d1 37 c8 71 00 91 00 b2 00 1a 92 00 18 60")
    def mapping(bank):
        return (C.c_uint8*8)(0xff,0xf8,0x80,*range(bank,bank+4),0)
    outer=[(0,0x4c24),(2,0x4a18),(4,0x42bc),(6,0x429c),(8,0x2468),(10,0x401d)]
    count=0
    # $49B4 selects the stream reader, calls the $4C00 service, then
    # branches to $49D8. The service itself is outside this verifier.
    assert image[0x49b4:0x49bb]==bytes.fromhex("44 2b 20 00 4c 80 1d")
    for edition_bank in (0x81,):
        mem=image.copy()
        stack(mem,0xe0,[(0,0x42bc),(2,0x429c),(4,0x4d60),(6,0x401d)])
        mem[0x201c:0x201e]=bytes.fromhex("7b 4d")
        cpu=cpu_model.CPU(0x49b4,0x55,0x12,0x34,0,0xe0)
        mpr=(C.c_uint8*8)(0xff,0xf8,0x80,edition_bank,0x69,0x6a,0x6b,0)
        for _ in range(8):
            if cpu.pc==0x49b6: break
            compare_tail(dll,mem,cpu,mpr,23); count+=1
        else: raise AssertionError(f"49B4 reader did not return: {cpu.pc:04x}")
        assert cpu.sp==0xe0
        compare_tail(dll,mem,cpu,mpr,23); count+=1
        assert cpu.pc==0x4c00 and cpu.sp==0xde
        # Model only the service's RTS boundary here.
        cpu.sp=0xe0; cpu.pc=0x49b9
        compare_tail(dll,mem,cpu,mpr,23); count+=1
        assert cpu.pc==0x49d8
    for pc in (0x49b4,0x49b6,0x49b9):
        for problem in ("bank","frame","code"):
            mem=image.copy()
            stack(mem,0xe0,[(0,0x42bc),(2,0x429c),(4,0x4d60),(6,0x401d)])
            cpu=cpu_model.CPU(pc,0,0,0,0,0xe0)
            mpr=(C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
            if problem=="bank": mpr[3]=0x80
            elif problem=="frame": mem[0x21e1]^=1
            else: mem[0x49b4]^=1
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            result=dll.stage_run_boot((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,1)
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, (hex(pc),problem)
    # The table reader and its nested byte reader run under each aligned
    # stream mapping, using the original pointer table.
    for bank in (0x68,0x6c,0x80,0x84):
        for index in (0,1,3):
            mem=image.copy(); stack(mem,0xe0,outer)
            mem[0x4d7b]=index
            cpu=cpu_model.CPU(0x4f48,0x55,0x12,0x34,0,0xe0); mpr=mapping(bank)
            for _ in range(45):
                if cpu.pc==0x4c25: break
                compare_tail(dll,mem,cpu,mpr,23); count+=1
            else: raise AssertionError(f"4F31 failed to return: {cpu.pc:04x}")
            assert cpu.sp==0xe2
    # $3879 calls the self-modifying index multiplier at $38C4. The
    # source record and destination overlap in the same live flat bus.
    for bank in (0x68,0x84):
        for index in (0,1,7,0x7f):
            mem=image.copy()
            stack(mem,0xe0,[(0,0x4f0d),(2,0x4c2e),(4,0x4a18),(6,0x42bc),
                             (8,0x429c),(10,0x2468),(12,0x401d)])
            mem[0x2000:0x2002]=bytes.fromhex("00 60")
            mem[0x6000]=index
            cpu=cpu_model.CPU(0x3879,0x55,0x12,0x34,0,0xe0); mpr=mapping(bank)
            for _ in range(80):
                if cpu.pc==0x4f0e: break
                compare_tail(dll,mem,cpu,mpr,24); count+=1
            else: raise AssertionError(f"3879 failed to return: {cpu.pc:04x}")
            assert cpu.sp==0xe2
            assert mem[0x38c3]==((index*2)&255)
    for bank in (0x68,0x84):
        mem=image.copy(); stack(mem,0xe0,[(0,0x42bc),(2,0x429c),(4,0x2468),(6,0x401d)])
        cpu=cpu_model.CPU(0x4a19,0,0,0,0,0xe0); mpr=mapping(bank)
        compare_tail(dll,mem,cpu,mpr,23); count+=1
        assert cpu.pc==0x49d8
    for owner,pc,layout in (
        (23,0x4f31,[(0,0x4f49),(2,0x4c24),(4,0x4a18),(6,0x42bc),(8,0x429c),(10,0x2468),(12,0x401d)]),
        (24,0x3879,[(0,0x4f0d),(2,0x4c2e),(4,0x4a18),(6,0x42bc),(8,0x429c),(10,0x2468),(12,0x401d)]),
        (23,0x4a19,[(0,0x42bc),(2,0x429c),(4,0x2468),(6,0x401d)])):
        for problem in ("bank","alignment","frame","code"):
            mem=image.copy(); stack(mem,0xe0,layout)
            cpu=cpu_model.CPU(pc,0,0,0,0,0xe0); mpr=mapping(0x68)
            if problem=="bank": mpr[4]^=1
            elif problem=="alignment":
                for j in range(4): mpr[3+j]=0x69+j
            elif problem=="frame": mem[0x21e1]^=1
            else: mem[pc]^=1
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            result=dll.stage_run_boot((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,owner-22)
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, (hex(pc),problem)
    print(f"{edition}: {count} $4F31/$3879/$4A19 service comparisons and guard rejection passed")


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
        verify_tail(dll,track,a.edition)
        verify_next(dll,track,a.edition)
        verify_header(dll,track,a.edition)
        verify_backref(dll,track,a.edition)
        verify_transfer(dll,track,a.edition)
        verify_resume(dll,track,a.edition)
        verify_record_finish(dll,track,a.edition)
        verify_boot_extension(dll,track,a.edition)
        verify_boot_services(dll,track,a.edition)
if __name__=="__main__":
    main()
