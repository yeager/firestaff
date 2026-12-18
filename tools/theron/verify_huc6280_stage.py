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
#include "theron_v1_syscard_ad_read.h"
#include "theron_v1_syscard_cdda_pause_prefix.h"
#include "theron_v1_native_joy_call.h"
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

static bool panel_test_io_write(void *ctx,uint32_t addr,uint8_t value)
{
    if (addr!=0x1fe000u) return false;
    ((uint8_t *)ctx)[0]=value; return true;
}
__attribute__((visibility("default"))) int stage_run_tail(uint8_t *mem,
    TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t *mpr,int owner)
{
    TheronV1SceneColdMappedBus b={0}; b.bound=true; b.storage.main_ram=mem;
    memcpy(b.mpr,mpr,8);
    b.storage.write_other=panel_test_io_write; b.storage.other_context=mem;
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
    if (owner==25) r=loaded_stage_record_34f4(&b,cpu,cycles);
    if (owner==26) r=loaded_stage_record_34ff(&b,cpu,cycles);
    if (owner==27) r=loaded_stage_record_355b(&b,cpu,cycles);
    if (owner==28) r=loaded_stage_record_3511(&b,cpu,cycles);
    if (owner==35) r=loaded_stage_record_447f(&b,cpu,cycles);
    if (owner==36) r=loaded_stage_record_448c(&b,cpu,cycles);
    if (owner==37) r=loaded_stage_record_45eb(&b,cpu,cycles);
    if (owner==38) r=loaded_stage_panel_scan(&b,cpu,cycles);
    if (owner==39) r=loaded_stage_slot_dispatch(&b,cpu,cycles);
    if (owner==40) r=loaded_stage_record_3518(&b,cpu,cycles);
    if (owner==80) r=loaded_stage_panel_render(&b,cpu,cycles);
    if (owner==81) r=loaded_stage_panel_scale(&b,cpu,cycles);
    if (owner==82) r=loaded_stage_panel_vdc(&b,cpu,cycles);
    if (owner==48) r=loaded_stage_slot_fade(&b,cpu,cycles);
    if (owner==49) r=loaded_stage_slot_lookup(&b,cpu,cycles);
    if (owner==50) r=loaded_stage_slot_wait(&b,cpu,cycles);
    if (owner==51) r=loaded_stage_slot_input(&b,cpu,cycles);
    if (owner==52) return theron_v1_native_joy_call_step(&b,cpu,cycles);
    if (owner==53) r=loaded_stage_panel_poll(&b,cpu,cycles);
    if (owner==54) r=loaded_stage_panel_directory(&b,cpu,cycles);
    if (owner==55) r=loaded_stage_panel_flags(&b,cpu,cycles);
    if (owner==56) r=loaded_stage_panel_slots(&b,cpu,cycles);
    if (owner==57) r=loaded_stage_panel_write(&b,cpu,cycles);
    if (owner==58) r=loaded_stage_panel_nonempty(&b,cpu,cycles);
    if (owner==60) r=loaded_stage_record_bank_swap(&b,cpu,cycles);
    if (owner==61) r=loaded_stage_record_map_next(&b,cpu,cycles);
    if (owner==62) r=loaded_stage_record_3656(&b,cpu,cycles);
    if (owner==63) r=loaded_stage_record_36fc(&b,cpu,cycles);
    if (owner==64) r=loaded_stage_record_3719(&b,cpu,cycles);
    if (owner==65) r=loaded_stage_record_3672(&b,cpu,cycles);
    if (owner==85) {
        static uint8_t cd[THERON_COLD_BUS_CD_BYTES];
        memcpy(cd+24u*8192u,mem+0x4000,8192);
        b.storage.cd_ram=cd;
        bool jp=cpu->pc>=0x5ca7u;
        r=loaded_loop_toggle_service(&b,cpu,cycles,jp);
    }
    if (owner==83 || owner==84) {
        static uint8_t cd[THERON_COLD_BUS_CD_BYTES];
        memcpy(cd+24u*8192u,mem+0x4000,8192);
        b.storage.cd_ram=cd;
        bool jp=cpu->pc>=0x5b44u;
        r=owner==83 ? loaded_loop_list_choice_output(&b,cpu,cycles,jp) :
                      loaded_loop_list_choice_output_prefix(&b,cpu,cycles,jp);
    }
    if (owner==66) r=loaded_stage_stream_test(&b,cpu,cycles);
    if (owner==67 || owner==68) {
        static uint8_t cd[THERON_COLD_BUS_CD_BYTES];
        memcpy(cd+25u*8192u,mem+0x6000,8192);
        b.storage.cd_ram=cd;
        if (owner==67) r=loaded_direct_pad(&b,cpu,cycles);
        else if (loaded_direct_pad_frame(&b,cpu->sp,0,(cpu->pc==0x7554 ? 0x7558 : 0x7556)))
            r=THERON_LOADED_ENTRY_STEP;
    }
    if (owner==44) {
        static uint8_t cd[THERON_COLD_BUS_CD_BYTES];
        memcpy(cd+25u*8192u,mem+0x6000,8192);
        b.storage.cd_ram=cd;
        r=loaded_pad_far(&b,cpu,cycles);
    }


    if (owner==10) r=loaded_stage_record_3c2a(&b,cpu,cycles);
    memcpy(mpr,b.mpr,8);
    return r==THERON_LOADED_ENTRY_STEP;
}

__attribute__((visibility("default"))) int stage_run_padframe(uint8_t *mem,
    uint8_t sp,unsigned off,uint8_t *mpr)
{
    TheronV1SceneColdMappedBus b={0}; b.bound=true; b.storage.main_ram=mem;
    memcpy(b.mpr,mpr,8);
    return stage_far_pad_frame(&b,sp,off);
}

__attribute__((visibility("default"))) int stage_run_decode_frame(uint8_t *mem,
    uint8_t sp,unsigned off)
{
    TheronV1SceneColdMappedBus b={0}; b.bound=true; b.storage.main_ram=mem;
    return stage_record_decode_frame(&b,sp,off);
}

__attribute__((visibility("default"))) int stage_run_pause_guard(uint8_t *mem,
    uint8_t sp,unsigned off,uint8_t *mpr,int context)
{
    TheronV1SceneColdMappedBus b={0}; b.bound=true; b.storage.main_ram=mem;
    memcpy(b.mpr,mpr,8);
    return context ? theron_v1_syscard_cdda_pause_context(&b,sp,off) :
                     theron_v1_syscard_cdda_pause_caller(&b,sp,off);
}

__attribute__((visibility("default"))) int stage_run_ad(uint8_t *mem,
    TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t *mpr)
{
    TheronV1SceneColdMappedBus b={0}; b.bound=true; b.storage.main_ram=mem;
    memcpy(b.mpr,mpr,8);
    int ok=theron_v1_syscard_ad_read_step(&b,cpu,cycles)==THERON_AD_READ_STEP;
    memcpy(mpr,b.mpr,8); return ok;
}
__attribute__((visibility("default"))) int stage_run_boot(uint8_t *mem,
    TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t *mpr,int owner)
{
    TheronV1SceneColdMappedBus b={0}; b.bound=true; b.storage.main_ram=mem;
    memcpy(b.mpr,mpr,8);
    bool ok=owner==0 ? theron_v1_native_boot_return_step(&b,cpu,cycles) :
            owner==1 ? theron_v1_native_stage_49d3_step(&b,cpu,cycles) :
            owner==2 ? theron_v1_native_stage_3879_step(&b,cpu,cycles) :
            owner==3 ? theron_v1_native_stage_dynamic_step(&b,cpu,cycles) :
            owner==4 ? theron_v1_native_stage_3a2e_step(&b,cpu,cycles) :
            owner==5 ? theron_v1_native_stage_4497_step(&b,cpu,cycles) :
            owner==6 ? theron_v1_native_stage_45ca_step(&b,cpu,cycles) :
            owner==8 ? theron_v1_native_stage_call_step(&b,cpu,cycles) :
            owner==9 ? theron_v1_native_stage_zero_step(&b,cpu,cycles) :
            owner==10 ? theron_v1_native_stage_install_step(&b,cpu,cycles) :
                       theron_v1_native_stage_45b1_step(&b,cpu,cycles);
    memcpy(mpr,b.mpr,8);
    return ok;
}

"""

def compile_stage(source, loaded_source, ad_source, pause_source, joy_source, include, cc, work):
    if sys.platform == "darwin":
        flags, ext = ["-dynamiclib", "-Wl,-dead_strip"], ".dylib"
    elif sys.platform.startswith("linux"):
        flags, ext = ["-shared", "-fPIC", "-Wl,--gc-sections", "-Wl,-z,defs"], ".so"
    else:
        raise ValueError("supported compiler platforms are Linux and macOS")
    lib = Path(work) / ("stage" + ext)
    loaded = loaded_source.read_text()
    function = "\n".join(cpu_model.extract(loaded,name) for name in
        ("compare","stage_record_saved_bank","stage_record_decode_frame","loaded_stage_record_3656","loaded_stage_record_36fc","stage_record_3719_valid","loaded_stage_record_3719","loaded_stage_record_3672","loaded_stage_record_35f6","loaded_stage_record_bank_swap","loaded_stage_record_map_next","loaded_stage_record_34ea","loaded_stage_record_3518","loaded_stage_record_3530","loaded_stage_record_3545","loaded_stage_record_3547","loaded_stage_record_3558","loaded_stage_record_355b","loaded_stage_record_3bde","loaded_stage_record_3c2a","loaded_stage_record_3bf5","loaded_stage_record_3c83","loaded_stage_record_3c0b","loaded_stage_record_3c0f","loaded_stage_record_355e","loaded_stage_record_3bad","loaded_stage_record_3c96","loaded_stage_record_3cbc","loaded_stage_record_3d02","loaded_stage_record_3561","loaded_stage_record_3549","loaded_stage_record_34f4","loaded_stage_record_34ff","loaded_stage_record_3511","loaded_stage_record_447f","loaded_stage_record_448c","loaded_stage_record_45eb","loaded_panel_root","loaded_panel_directory_caller","loaded_stage_panel_slots","loaded_stage_panel_flags","loaded_stage_panel_directory","loaded_stage_panel_nonempty","loaded_stage_panel_write","loaded_stage_panel_scan","loaded_stage_panel_poll","loaded_stage_panel_render","loaded_stage_panel_scale","loaded_stage_panel_vdc","loaded_stage_slot_fade","loaded_stage_slot_lookup","loaded_stage_slot_wait","loaded_stage_slot_input","loaded_stage_slot_dispatch","loaded_pad_far_caller","loaded_pad_far","loaded_stage_stream_test"))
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
    helpers += cpu_model.extract(loaded,"pull_frame") + "\n"
    # These owners read the live CD window and validate the full caller.
    helpers += "\n".join(cpu_model.extract(loaded,name) for name in
        ("loaded_pad_matches","loaded_direct_pad_caller","loaded_direct_pad_code","loaded_direct_pad_frame","loaded_direct_pad")) + "\n"
    helpers += "\n".join(cpu_model.extract(loaded,name) for name in
        ("loaded_cd_code_matches","loaded_loop_mapping",
         "loaded_loop_regional_root","loaded_loop_outer",
         "loaded_loop_list_choice_output","loaded_loop_list_choice_output_prefix",
         "loaded_loop_toggle_service")) + "\n"
    code = SHIM.replace("SOURCE_PATH", json.dumps(str(source.resolve()))).replace(
        "LOADED_OWNER", helpers + function)
    cmd = shlex.split(cc) + ["-O2", "-fvisibility=hidden", "-ffunction-sections",
        "-I", str(include.resolve()), "-x", "c", "-", str(ad_source.resolve()), str(pause_source.resolve()), str(joy_source.resolve())] + flags + ["-o", str(lib)]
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
    dll.stage_run_padframe.argtypes = [C.POINTER(C.c_uint8), C.c_uint8, C.c_uint, C.POINTER(C.c_uint8)]
    dll.stage_run_padframe.restype = C.c_int
    dll.stage_run_decode_frame.argtypes = [C.POINTER(C.c_uint8), C.c_uint8, C.c_uint]
    dll.stage_run_decode_frame.restype = C.c_int
    dll.stage_run_pause_guard.argtypes = [C.POINTER(C.c_uint8), C.c_uint8, C.c_uint,
                                           C.POINTER(C.c_uint8), C.c_int]
    dll.stage_run_pause_guard.restype = C.c_int
    dll.stage_run_ad.argtypes = [C.POINTER(C.c_uint8), C.POINTER(cpu_model.CPU),
                                 C.POINTER(C.c_uint), C.POINTER(C.c_uint8)]
    dll.stage_run_ad.restype = C.c_int
    return dll

def step_ref(mem, cpu):
    op=mem[cpu.pc]
    if op==0xe3:  # TIA saves Y/A/X and alternates the destination.
        pc=cpu.pc
        src=mem[pc+1]|(mem[pc+2]<<8)
        dst=mem[pc+3]|(mem[pc+4]<<8)
        length=(mem[pc+5]|(mem[pc+6]<<8)) or 65536
        for value in (cpu.y,cpu.a,cpu.x):
            mem[0x2100|cpu.sp]=value; cpu.sp=(cpu.sp-1)&255
        for i in range(length):
            mem[(dst+(i&1))&65535]=mem[(src+i)&65535]
        for reg in ("x","a","y"):
            cpu.sp=(cpu.sp+1)&255
            setattr(cpu,reg,mem[0x2100|cpu.sp])
        cpu.pc=(pc+7)&65535
        # The controlled source is in CD RAM. Each VDC destination write
        # incurs one extra HuC6280 cycle.
        return 17+(7 if dst==2 else 6)*length
    if op==0xc0:  # CPY immediate
        v=mem[(cpu.pc+1)&65535]
        cpu.p=(cpu.p&~1)|int(cpu.y>=v)
        cpu_model.nz(cpu,(cpu.y-v)&255); cpu.pc=(cpu.pc+2)&65535
        return 2
    if op==0x73 and cpu.pc in (0x7d13,0x7d11):
        for i,v in enumerate((cpu.y,cpu.a,cpu.x)):
            mem[0x2100|((cpu.sp-i)&255)]=v
        return cpu_model.reference(mem,cpu)
    if op==0x66:  # ROR direct page
        addr=0x2000|mem[(cpu.pc+1)&65535]
        v=mem[addr]; carry=cpu.p&1
        cpu.p=(cpu.p&~1)|(v&1); mem[addr]=(v>>1)|(carry<<7)
        cpu_model.nz(cpu,mem[addr]); cpu.pc=(cpu.pc+2)&65535
        return 6
    # Absolute VDC port accesses take one extra HuC6280 cycle.
    op=mem[cpu.pc]
    addr=mem[(cpu.pc+1)&65535]|(mem[(cpu.pc+2)&65535]<<8)
    if op in (0xad,0xae,0x8d,0x8e) and addr in (2,3):
        if op==0xad: cpu.a=mem[addr]; cpu_model.nz(cpu,cpu.a)
        elif op==0xae: cpu.x=mem[addr]; cpu_model.nz(cpu,cpu.x)
        elif op==0x8d: mem[addr]=cpu.a
        else: mem[addr]=cpu.x
        cpu.pc=(cpu.pc+3)&65535
        return 6
    op=mem[cpu.pc]
    if op==0x73 and cpu.pc==0x6da4:  # TII saves and restores Y/A/X
        pc=cpu.pc
        for i,v in enumerate((cpu.y,cpu.a,cpu.x)):
            mem[0x2100|((cpu.sp-i)&255)]=v
        # The independent decoder implements the incrementing transfer.
        return cpu_model.reference(mem,cpu)
    if op==0x6c:  # JMP (absolute), HuC6280
        addr=mem[(cpu.pc+1)&65535] | (mem[(cpu.pc+2)&65535]<<8)
        cpu.pc=mem[addr] | (mem[(addr+1)&65535]<<8)
        return 7
    if op==0x4a:  # LSR A
        cpu.p=(cpu.p&~1)|(cpu.a&1); cpu.a>>=1
        cpu_model.nz(cpu,cpu.a); cpu.pc=(cpu.pc+1)&65535
        return 2
    if op==0xa4:  # LDY direct page
        cpu.y=mem[0x2000|mem[(cpu.pc+1)&65535]]
        cpu_model.nz(cpu,cpu.y); cpu.pc=(cpu.pc+2)&65535
        return 4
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
            for _ in range(1000):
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



def verify_mapped_record_transfer(dll, track, edition):
    """Exercise the $3653 caller of $354E through the $355B service boundary.

    The code comes from original Track 02. The stack and saved bank shadows
    are controlled inputs. The $3836 and $E036 service returns are supplied
    explicitly, so this test does not claim to emulate either device.
    """
    base=0x25e800 if edition=="jp" else 0x25f000
    mem=bytearray(65536)
    mem[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                            for a in range(0x3000,0x4000))
    start=((224 if edition=="jp" else 225)+0x3e7)*2048
    mem[0x4000:0x6000]=bytes(track[(a//2048)*2352+16+a%2048]
                            for a in range(start,start+8192))
    assert mem[0x3653:0x3656]==bytes.fromhex("20 4e 35")
    assert mem[0x354e:0x355b]==bytes.fromhex("64 2d a9 00 85 28 a9 60 85 29 20 59 3c")
    # $3653 saved the incoming banks separately from the banks restored
    # by $3558. Keep them distinct to detect a swapped shadow.
    mem[0x3b7e:0x3b86]=bytes.fromhex("68 69 6a 6b 7c 7d 7e 7f")
    frames=[(0,0x3655),(2,0x3141),(4,0x0080),(6,0x3117),
            (8,0x4f64),(10,0x4a38),(12,0x42bc),(14,0x429c),
            (16,0x4d60),(18,0x401d)]
    stack(mem,0xe0,frames)
    cpu=cpu_model.CPU(0x354e,0x55,0x12,0x34,0,0xe0)
    mpr=(C.c_uint8*8)(0xff,0xf8,0x80,0x7c,0x7d,0x7e,0x7f,0)
    initial=mem.copy()
    initial_mpr=list(mpr)
    # Reject crossed caller frames, changed saved bank and mismatched
    # mapping before any instruction has committed.
    for fault in ("frame","outer","saved","mapping","code"):
        bad=initial.copy()
        bad_mpr=(C.c_uint8*8)(*initial_mpr)
        if fault=="frame": bad[0x2100|0xe1]^=1
        elif fault=="outer": bad[0x2100|0xeb]^=1
        elif fault=="saved": bad[0x2100|0xe5]^=1
        elif fault=="mapping": bad_mpr[3]^=1
        else: bad[0x354e]^=1
        bad_before=bad.copy()
        test=cpu_model.CPU(0x354e,0x55,0x12,0x34,0,0xe0)
        state=cpu_model.state(test); banks=list(bad_mpr); cycles=C.c_uint(999)
        ok=dll.stage_run_map((C.c_uint8*65536).from_buffer(bad),C.byref(test),
                             C.byref(cycles),bad_mpr)
        assert not ok and bad==bad_before and list(bad_mpr)==banks
        assert cpu_model.state(test)==state and cycles.value==999
    count=0
    def map_step():
        nonlocal count
        expected=mem.copy()
        ref=cpu_model.CPU.from_buffer_copy(cpu)
        banks=list(mpr)
        if expected[ref.pc]==0x53:
            mask=expected[(ref.pc+1)&65535]
            assert mask in (8,16,32,64)
            banks[mask.bit_length()-1]=ref.a
            ref.pc=(ref.pc+2)&65535
            wanted=5
        else:
            wanted=step_ref(expected,ref)
        cycles=C.c_uint(999)
        ok=dll.stage_run_map((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),
                             C.byref(cycles),mpr)
        assert ok and cpu_model.state(cpu)==cpu_model.state(ref)
        assert cycles.value==wanted and mem==expected and list(mpr)==banks
        count+=1
    while cpu.pc!=0x355b and count<30:
        map_step()
    assert cpu.pc==0x355b and list(mpr)[3:7]==[0x68,0x69,0x6a,0x6b]
    assert mem[0x2028:0x202a]==bytes.fromhex("00 60") and mem[0x202d]==0
    while cpu.pc!=0x3836 and count<45:
        compare_tail(dll,mem,cpu,mpr,27)
        count+=1
    assert cpu.pc==0x3836 and mem[0x3837:0x3839]==bytes.fromhex("26 20")
    # Resume at the BSR return and then at the AD_READ return.
    cpu.sp=(cpu.sp+2)&255
    cpu.pc=0x3875
    for _ in range(2):
        compare_tail(dll,mem,cpu,mpr,27)
        count+=1
    assert cpu.pc==0xe036
    cpu.sp=(cpu.sp+2)&255
    cpu.pc=0x3864
    cpu.a=0
    while cpu.pc!=0x355e and count<60:
        compare_tail(dll,mem,cpu,mpr,27)
        count+=1
    assert cpu.pc==0x355e
    print(f"{edition}: {count} mapped $354E/$3558/$355B comparisons and guard checks passed")


def verify_live_mapped_caller(dll, track, edition):
    """Compare the live caller layout against the original stage instructions.

    The frame and device register values are controlled inputs. The ordered
    frontend ZIP test separately verifies that this layout occurs at startup.
    """
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    count=0
    for counter in (0,1,0x80,0xff):
        mem=image.copy()
        sp=0xe0
        stack(mem,sp,[(0,0x3141),(4,0x3117),(6,0x4f64),(8,0x4a38),
                      (10,0x42bc),(12,0x429c),(14,0x2468),(16,0x401d)])
        mem[0x2100|((sp+3)&255)]=0x80
        mem[0x3b7e:0x3b86]=bytes.fromhex("68 69 6a 6b 70 71 72 73")
        mem[0x3002:0x3004]=bytes((0x12,0x34))
        mem[0x3006:0x3008]=bytes((0x56,0x78))
        mem[0x205a]=counter
        mem[0x3b33]=0xff
        mpr=(C.c_uint8*8)(0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0)
        cpu=cpu_model.CPU(0x3656,0x55,0x12,0x34,1,sp)
        for _ in range(100):
            if cpu.pc==0x3719: break
            owner=63 if cpu.pc==0x366f or 0x36fc<=cpu.pc<=0x3716 else 62
            compare_tail(dll,mem,cpu,mpr,owner)
            count+=1
        else: raise AssertionError(f"mapped caller did not reach $3719: {cpu.pc:04x}")
        assert cpu.sp==(sp-2)&255
        assert list(mpr)[3:7]==[0x70,0x71,0x72,0x73]
        assert mem[0x372f:0x3731]==bytes((0x00,0x60))
        assert mem[0x3733:0x3735]==bytes((0x56,0x78))
        assert mem[0x205a]==(counter-1)&255 and mem[0x3b33]==0
    # Reject altered code, saved frames and bank shadows before mutation.
    for fault in ("code","frame","outer","saved","mapping"):
        mem=image.copy(); sp=0xe0
        stack(mem,sp,[(0,0x3141),(4,0x3117),(6,0x4f64),(8,0x4a38),
                      (10,0x42bc),(12,0x429c),(14,0x2468),(16,0x401d)])
        mem[0x2100|((sp+3)&255)]=0x80
        mem[0x3b82:0x3b86]=bytes.fromhex("70 71 72 73")
        mpr=(C.c_uint8*8)(0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0)
        if fault=="code": mem[0x3654]^=1
        elif fault=="frame": mem[0x2100|((sp+1)&255)]^=1
        elif fault=="outer": mem[0x2100|((sp+17)&255)]^=1
        elif fault=="saved": mem[0x2100|((sp+3)&255)]^=1
        else: mpr[3]^=1
        cpu=cpu_model.CPU(0x3656,0x55,0x12,0x34,1,sp)
        before=mem.copy(); state=cpu_model.state(cpu); banks=list(mpr); n=C.c_uint(999)
        ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(n),mpr,62)
        assert not ok and mem==before and cpu_model.state(cpu)==state
        assert list(mpr)==banks and n.value==999
    print(f"{edition}: {count} live mapped caller and transfer setup comparisons passed")


def verify_decode_frame_layouts(dll, edition):
    """Keep the two authentic caller chains distinct at every saved word."""
    for sp in (0xd0,0xe0):
        for mapped in (False,True):
            mem=bytearray(65536)
            frames=[(0,0x3655 if mapped else 0x3548),(2,0x3141),
                    (6,0x3117),(8,0x4f64)]
            frames+=([(10,0x4a38),(12,0x42bc),(14,0x429c),(16,0x2468),(18,0x401d)]
                     if mapped else
                     [(10,0x4c29),(12,0x4a18),(14,0x42bc),(16,0x429c),
                      (18,0x2468),(20,0x401d)])
            stack(mem,sp,frames)
            mem[0x2100|((sp+5)&255)]=0x80
            def valid(buf):
                return bool(dll.stage_run_decode_frame((C.c_uint8*65536).from_buffer(buf),sp,0))
            assert valid(mem), (edition,hex(sp),mapped)
            for off,value in frames:
                if value==0x2468:  # Stream pointer below the root is data.
                    continue
                for byte in (1,2):
                    bad=mem.copy()
                    bad[0x2100|((sp+off+byte)&255)]^=1
                    assert not valid(bad), (edition,mapped,off,byte)
            bad=mem.copy()
            bad[0x2100|((sp+5)&255)]^=1
            assert not valid(bad)
            bad=mem.copy()
            bad[0x2100|((sp+11)&255)]=0x29 if mapped else 0x38
            bad[0x2100|((sp+12)&255)]=0x4c if mapped else 0x4a
            assert not valid(bad)
    print(f"{edition}: canonical and mapped decoder frame guards passed")


def verify_live_vdc_transfer(dll, track, edition):
    """Compare the VBlank poll and VDC transfer using original stage bytes.

    The interrupt flag and transfer operands are controlled inputs. Device
    effects are represented by the flat bus used by the instruction verifier.
    """
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    start=((224 if edition=="jp" else 225)+0x3e7)*2048
    image[0x4000:0x4400]=bytes(track[(a//2048)*2352+16+a%2048]
                                 for a in range(start,start+0x400))
    image[0x6000:0xc000]=bytes(track[(a//2048)*2352+16+a%2048]
                                 for a in range(start,start+0x6000))
    count=0
    for source,length in ((0x4000,1),(0x4000,2),(0x4000,7),(0x4000,32),
                          (0x4000,256),(0x6000,0x6000)):
        mem=image.copy(); sp=0xe0
        stack(mem,sp,[(0,0x3671),(2,0x3141),(6,0x3117),(8,0x4f64),
                      (10,0x4a38),(12,0x42bc),(14,0x429c),(16,0x2468),(18,0x401d)])
        mem[0x2100|((sp+5)&255)]=0x80
        mem[0x3b82:0x3b86]=bytes.fromhex("70 71 72 73")
        mem[0x372f:0x3731]=bytes((source&255,source>>8))
        mem[0x3733:0x3735]=bytes((length&255,length>>8))
        mem[0x3b33]=0
        cpu=cpu_model.CPU(0x3719,0x55,0x12,0x34,1,sp)
        mpr=(C.c_uint8*8)(0xff,0xf8,0x80,0x70,0x71,0x72,0x73,0)
        polls=0
        for _ in range(50):
            if cpu.pc==0x3672: break
            if cpu.pc==0x3719:
                polls+=1
                if polls==4: mem[0x3b33]=1
            compare_tail(dll,mem,cpu,mpr,64); count+=1
        else: raise AssertionError(f"VDC transfer did not return: {cpu.pc:04x}")
        assert polls==4 and cpu.sp==(sp+2)&255 and mem[0x205a]==0
    # Device-backed source reads require a separate timing/side-effect owner.
    # Reject them before saving registers or writing any VDC data.
    mem[0x372f:0x3731]=bytes.fromhex("02 00")
    mem[0x3733:0x3735]=bytes.fromhex("01 00")
    cpu=cpu_model.CPU(0x372e,0x55,0x12,0x34,1,sp)
    before=mem.copy(); state=cpu_model.state(cpu); banks=list(mpr); n=C.c_uint(999)
    ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(n),mpr,64)
    assert not ok and mem==before and cpu_model.state(cpu)==state
    assert list(mpr)==banks and n.value==999
    print(f"{edition}: {count} VBlank poll and VDC transfer instruction comparisons passed")


def verify_live_stage_remap(dll, track, edition):
    """Compare the live $3672 caller and its nested bank mapper."""
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    count=0
    for index in (0x68,):
        mem=image.copy(); sp=0xe0
        stack(mem,sp,[(0,0x3141),(4,0x3117),(6,0x4f64),(8,0x4a38),
                      (10,0x42bc),(12,0x429c),(14,0x2468),(16,0x401d)])
        mem[0x2100|((sp+3)&255)]=0x80
        mem[0x3b7e:0x3b82]=bytes.fromhex("68 69 6a 6b")
        mem[0x3b82:0x3b86]=bytes.fromhex("7c 7d 7e 7f")
        mem[0x307a]=index; mem[0x3008]=0x54; mem[0x307b]=1
        mem[0x30a3:0x30a8]=bytes((index-0x54,index-0x53,index-0x52,index-0x51,0xff))
        cpu=cpu_model.CPU(0x3672,0x55,0x12,0x34,1,sp)
        mpr=(C.c_uint8*8)(0xff,0xf8,0x80,0x7c,0x7d,0x7e,0x7f,0)
        for _ in range(250):
            if cpu.pc==0x3142: break
            owner=65 if cpu.pc in (0x3672,0x3675,0x3678,0x367b,0x367c) else 22
            compare_tail(dll,mem,cpu,mpr,owner); count+=1
        else: raise AssertionError(f"stage remap did not return: {cpu.pc:04x}")
        assert cpu.sp==(sp+2)&255
        assert list(mpr)[3:7]==[0x7c,0x7d,0x7e,0x7f]
        assert mem[0x3000]==index
    print(f"{edition}: {count} live stage remap instruction and bank comparisons passed")


def compare_tail(dll, mem, cpu, mpr, owner):
    expected=mem.copy(); ref=cpu_model.CPU.from_buffer_copy(cpu)
    ref_mpr=list(mpr); oldpc=cpu.pc
    op=expected[ref.pc]
    if op==0x43:  # TMA returns the live mapping without changing flags.
        mask=expected[(ref.pc+1)&65535]
        assert mask in (8,16,32,64)
        ref.a=ref_mpr[mask.bit_length()-1]
        ref.pc=(ref.pc+2)&65535; wanted=4
    elif op==0x53:  # TAM changes the selected mapping, not flags.
        mask=expected[(ref.pc+1)&65535]
        assert mask in (8,16,32,64)
        ref_mpr[mask.bit_length()-1]=ref.a
        ref.pc=(ref.pc+2)&65535; wanted=5
    else:
        wanted=step_ref(expected,ref)
    cycles=C.c_uint(999)
    boot_owners={22:0,23:1,24:2,29:3,30:4,31:5,32:6,33:7,
                 45:8,46:9,47:10}
    runner=dll.stage_run_boot if owner in boot_owners else dll.stage_run_tail
    result=runner((C.c_uint8*65536).from_buffer(mem),
        C.byref(cpu),C.byref(cycles),mpr,boot_owners.get(owner,owner))
    assert result and cpu_model.state(cpu)==cpu_model.state(ref) and cycles.value==wanted and mem==expected and list(mpr)==ref_mpr, (
        f"owner={owner} pc={oldpc:04x} result={result} state={cpu_model.state(cpu)} "
        f"expected={cpu_model.state(ref)} cycles={cycles.value}/{wanted} mpr={list(mpr)}/{ref_mpr} diff={[(hex(i),mem[i],expected[i]) for i in range(65536) if mem[i]!=expected[i]][:12]}")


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


def verify_record_dispatch(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    start=((224 if edition=="jp" else 225)+0x3e7)*2048
    image[0x4000:0x6000]=bytes(track[(a//2048)*2352+16+a%2048]
                                 for a in range(start,start+8192))
    assert image[0x4c00:0x4c17]==bytes.fromhex(
        "ad 7b 4d 8d c1 4e 9c c5 4e 20 48 4f a9 05 20 5e 4f b0 03 20 f4 4e 60")
    assert image[0x34e1:0x34ea]==bytes.fromhex("ad 01 30 8d cc 37 20 2c 3a")
    assert image[0x34f4:0x34fe]==bytes.fromhex("ad 00 30 8d 7a 30 20 00 33 90")
    assert image[0x34ff:0x3513]==bytes.fromhex(
        "20 9b 32 64 2d ad 02 30 85 28 ad 03 30 85 29 20 5f 38 20 92")
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
    root=[(0,0x42bc),(2,0x429c),(4,0x4d60),(6,0x401d)]
    record=[(0,0x3141),(2,0x0080),(4,0x3117),(6,0x4f64),
            (8,0x4c10),(10,0x49b8),(12,0x42bc),(14,0x429c),(16,0x4d60),(18,0x401d)]
    count=0
    # The $4C00 prologue calls the shared table reader. Exercise both
    # carry outcomes at $4C11, without pretending to execute the callee.
    for carry in (0,1):
        mem=image.copy(); stack(mem,0xe0,[(0,0x49b8)]+[(o+2,v) for o,v in root])
        cpu=cpu_model.CPU(0x4c00,0x55,0x12,0x34,0,0xe0); mpr=mapping()
        for _ in range(8):
            if cpu.pc==0x4f48: break
            compare_tail(dll,mem,cpu,mpr,23); count+=1
        else: raise AssertionError(f"4C00 prefix failed: {cpu.pc:04x}")
        assert cpu.sp==0xde
        cpu.pc=0x4c0c; cpu.sp=0xe0
        for _ in range(2):
            compare_tail(dll,mem,cpu,mpr,23); count+=1
        assert cpu.pc==0x4f5e and cpu.sp==0xde
        cpu.pc=0x4c11; cpu.sp=0xe0; cpu.p=(cpu.p&~1)|carry
        compare_tail(dll,mem,cpu,mpr,23); count+=1
        assert cpu.pc==(0x4c16 if carry else 0x4c13)
        if not carry:
            compare_tail(dll,mem,cpu,mpr,23); count+=1
            assert cpu.pc==0x4ef4
            cpu.pc=0x4c16; cpu.sp=0xe0
        compare_tail(dll,mem,cpu,mpr,23); count+=1
        assert cpu.pc==0x49b9
    # The new $4C0B frame reaches $4F48, its nested $4F31 lookup,
    # and the return to $4C0C with the original caller frame intact.
    mem=image.copy()
    stack(mem,0xe0,[(0,0x4c0b),(2,0x49b8)]+[(o+4,v) for o,v in root])
    mem[0x4d7b]=0
    cpu=cpu_model.CPU(0x4f48,0x55,0x12,0x34,0,0xe0); mpr=mapping()
    for _ in range(45):
        if cpu.pc==0x4c0c: break
        compare_tail(dll,mem,cpu,mpr,23); count+=1
    else: raise AssertionError(f"4F48 nested lookup failed: {cpu.pc:04x}")
    assert cpu.sp==0xe2
    # The RAM indirect dispatcher resolves the actual table entry.
    mem=image.copy(); stack(mem,0xe0,record)
    cpu=cpu_model.CPU(0x313f,0x55,0x0a,0x34,0,0xe0); mpr=mapping()
    compare_tail(dll,mem,cpu,mpr,22); count+=1
    assert cpu.pc==0x34e1
    for _ in range(3):
        compare_tail(dll,mem,cpu,mpr,23); count+=1
    assert cpu.pc==0x3a2c and cpu.sp==0xde
    # $34F4 and $34FF resume under the same record frame. Compare both
    # branch outcomes, with the original code and controlled carry.
    for carry in (0,1):
        mem=image.copy(); stack(mem,0xe0,record)
        cpu=cpu_model.CPU(0x34f4,0x55,0x12,0x34,0,0xe0); mpr=mapping()
        for _ in range(3):
            compare_tail(dll,mem,cpu,mpr,25); count+=1
        assert cpu.pc==0x3300 and cpu.sp==0xde
        cpu.pc=0x34fd; cpu.sp=0xe0; cpu.p=(cpu.p&~1)|carry
        compare_tail(dll,mem,cpu,mpr,25); count+=1
        assert cpu.pc==(0x34ff if carry else 0x3516)
        if carry:
            compare_tail(dll,mem,cpu,mpr,26); count+=1
            assert cpu.pc==0x329b and cpu.sp==0xde
            cpu.pc=0x3502; cpu.sp=0xe0
            for j in range(4): mpr[3+j]=0x68+j
            for _ in range(5):
                compare_tail(dll,mem,cpu,mpr,26); count+=1
            assert cpu.pc==0x350e
    # Reject corrupt source, mapping, and return frame before mutation.
    for owner,pc,layout in ((23,0x4c00,[(0,0x49b8)]+[(o+2,v) for o,v in root]),
                            (22,0x313f,record),(23,0x34e1,record),
                            (25,0x34f4,record),(26,0x34ff,record)):
        for problem in ("bank","frame","code"):
            mem=image.copy(); stack(mem,0xe0,layout)
            cpu=cpu_model.CPU(pc,0,0x0a,0,0,0xe0); mpr=mapping()
            if problem=="bank": mpr[3]^=1
            elif problem=="frame": mem[0x21e1]^=1
            else: mem[pc]^=1
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            runner=dll.stage_run_boot if owner in (22,23) else dll.stage_run_tail
            result=runner((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,
                          owner-22 if owner in (22,23) else owner)
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, (hex(pc),problem)
    print(f"{edition}: {count} $4C00/$313F/$34E1/$34FC/$3501 comparisons and guard rejection passed")


def verify_record_transfer(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    start=((224 if edition=="jp" else 225)+0x3e7)*2048
    image[0x4000:0x6000]=bytes(track[(a//2048)*2352+16+a%2048]
                                 for a in range(start,start+8192))
    assert image[0x350e:0x3513]==bytes.fromhex("20 5f 38 20 92")
    record=[(0,0x3141),(2,0x0080),(4,0x3117),(6,0x4f64),
            (8,0x4c10),(10,0x49b8),(12,0x42bc),(14,0x429c),(16,0x4d60),(18,0x401d)]
    def mapping(bank=0x68):
        return (C.c_uint8*8)(0xff,0xf8,0x80,*range(bank,bank+4),0)
    count=0
    for value in (0,1):
        mem=image.copy(); stack(mem,0xe0,record)
        cpu=cpu_model.CPU(0x350e,0x55,0x12,0x34,0,0xe0); mpr=mapping()
        compare_tail(dll,mem,cpu,mpr,26); count+=1
        assert cpu.pc==0x385f and cpu.sp==0xde
        for _ in range(8):
            if cpu.pc==0x3836: break
            compare_tail(dll,mem,cpu,mpr,27); count+=1
        else: raise AssertionError(f"3510 transfer prefix failed: {cpu.pc:04x}")
        assert mem[0x3837:0x3839]==bytes.fromhex("26 20")
        assert cpu.sp==0xda
        # The nested $3836 service is a separate owner. Resume at its RTS
        # target after removing its actual JSR/BSR frame.
        cpu.sp=(cpu.sp+2)&255; cpu.pc=0x3875
        for _ in range(3):
            if cpu.pc==0xe036: break
            compare_tail(dll,mem,cpu,mpr,27); count+=1
        else: raise AssertionError(f"3510 AD_READ handoff failed: {cpu.pc:04x}")
        assert cpu.sp==0xdc
        # Resume at the AD_READ return boundary with controlled A.
        cpu.sp=(cpu.sp+2)&255; cpu.pc=0x3864; cpu.a=value
        compare_tail(dll,mem,cpu,mpr,27); count+=1
        compare_tail(dll,mem,cpu,mpr,27); count+=1
        assert cpu.pc==(0x3868 if value==0 else 0x385f)
        if value==0:
            compare_tail(dll,mem,cpu,mpr,27); count+=1
            assert cpu.pc==0x3511 and cpu.sp==0xe0
    for pc,owner,layout in (
        (0x350e,26,record),
        (0x385f,27,[(0,0x3510)]+[(o+2,v) for o,v in record]),
        (0x3869,27,[(0,0x3860),(2,0x3510)]+[(o+4,v) for o,v in record]),
        (0x3868,27,[(0,0x3510)]+[(o+2,v) for o,v in record])):
        for problem in ("bank","frame","code"):
            mem=image.copy(); stack(mem,0xe0,layout)
            cpu=cpu_model.CPU(pc,0,0,0,0,0xe0); mpr=mapping()
            if problem=="bank": mpr[4]^=1
            elif problem=="frame": mem[0x21e1]^=1
            else: mem[pc]^=1
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            result=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,owner)
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, (hex(pc),problem)
    print(f"{edition}: {count} $3510/$385F AD_READ handoff, retry and return comparisons passed")


def verify_record_restore(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    record=[(0,0x3141),(2,0x0080),(4,0x3117),(6,0x4f64),
            (8,0x4c10),(10,0x49b8),(12,0x42bc),(14,0x429c),(16,0x4d60),(18,0x401d)]
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0)
    count=0
    mem=image.copy(); stack(mem,0xe0,record)
    mem[0x37d0:0x37d2]=bytes.fromhex("56 34")
    cpu=cpu_model.CPU(0x3511,0x55,0x12,0x34,1,0xe0); mpr=mapping()
    compare_tail(dll,mem,cpu,mpr,28); count+=1
    assert cpu.pc==0x3692 and cpu.sp==0xde
    for _ in range(5):
        compare_tail(dll,mem,cpu,mpr,22); count+=1
    assert cpu.pc==0x3514 and cpu.sp==0xe0 and mem[0x3006:0x3008]==bytes.fromhex("56 34")
    for _ in range(2):
        compare_tail(dll,mem,cpu,mpr,28); count+=1
    assert cpu.pc==0x3142 and cpu.sp==0xe2 and not (cpu.p&1)
    # $E036 is an actual separate System Card owner. Test its entry and
    # first nested call with the live caller layout and either supported mode.
    ad_record=[(0,0x3863),(2,0x3510)]+[(o+4,v) for o,v in record]
    for mode in (0,0xff):
        mem=image.copy(); stack(mem,0xe0,ad_record); mem[0x20ff]=mode
        cpu=cpu_model.CPU(0xe036,0x55,0x12,0x34,0,0xe0); mpr=mapping()
        cycles=C.c_uint(999)
        result=dll.stage_run_ad((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr)
        assert result and cpu.pc==0xf407 and cpu.sp==0xe0 and cycles.value==4
        result=dll.stage_run_ad((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr)
        assert result and cpu.pc==0xf6db and cpu.sp==0xde and cycles.value==7
        assert mem[0x21df:0x21e1]==bytes.fromhex("09 f4")
    # Reject corrupt caller frames, source and mapping at AD_READ entry.
    for problem in ("frame","saved_bank","outer","mapping","code","mode"):
        mem=image.copy(); stack(mem,0xe0,ad_record); mem[0x20ff]=0xff
        cpu=cpu_model.CPU(0xe036,0,0,0,0,0xe0); mpr=mapping()
        if problem=="frame": mem[0x21e1]^=1
        elif problem=="saved_bank": mem[0x21e8]^=1
        elif problem=="outer": mem[0x21ed]^=1
        elif problem=="mapping": mpr[4]^=1
        elif problem=="code": mem[0x3861]^=1
        else: mem[0x20ff]=1
        before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
        result=dll.stage_run_ad((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr)
        assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, problem
    for pc in (0x3511,0x3514,0x3515):
        for problem in ("frame","mapping","code"):
            mem=image.copy(); stack(mem,0xe0,record)
            cpu=cpu_model.CPU(pc,0,0,0,0,0xe0); mpr=mapping()
            if problem=="frame": mem[0x21e1]^=1
            elif problem=="mapping": mpr[3]^=1
            else: mem[pc]^=1
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            result=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,28)
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, (hex(pc),problem)
    print(f"{edition}: {count} $3511/$3692 restore comparisons, AD_READ handoff and guard rejection passed")


def verify_record_transfer_return(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    start=((224 if edition=="jp" else 225)+0x3e7)*2048
    image[0x4000:0x6000]=bytes(track[(a//2048)*2352+16+a%2048]
                                 for a in range(start,start+8192))
    root=[(0,0x42bc),(2,0x429c),(4,0x4d60),(6,0x401d)]
    def mapping(bank):
        return (C.c_uint8*8)(0xff,0xf8,0x80,*range(bank,bank+4),0)
    count=0
    assert image[0x4c11:0x4c17]==bytes.fromhex("b0 03 20 f4 4e 60")
    # Both carry outcomes under the actual record caller and remapped window.
    for bank in range(0x68,0x85,4):
        for carry in (0,1):
            mem=image.copy(); stack(mem,0xe0,[(0,0x49b8)]+[(o+2,v) for o,v in root])
            mem[0x4d7b]=0
            cpu=cpu_model.CPU(0x4c11,0x55,0x12,0x34,carry,0xe0); mpr=mapping(bank)
            compare_tail(dll,mem,cpu,mpr,23); count+=1
            assert cpu.pc==(0x4c16 if carry else 0x4c13)
            if not carry:
                compare_tail(dll,mem,cpu,mpr,23); count+=1
                assert cpu.pc==0x4ef4 and cpu.sp==0xde
                for _ in range(10):
                    if cpu.pc==0x4f31: break
                    compare_tail(dll,mem,cpu,mpr,22); count+=1
                else: raise AssertionError(f"4EF4 failed: {cpu.pc:04x}")
                for _ in range(30):
                    if cpu.pc==0x4f0b: break
                    compare_tail(dll,mem,cpu,mpr,23); count+=1
                else: raise AssertionError(f"4F31 failed: {cpu.pc:04x}")
                compare_tail(dll,mem,cpu,mpr,22); count+=1
                assert cpu.pc==0x3879
                # Resume after the separately owned $3879 append.
                cpu.sp=(cpu.sp+2)&255; cpu.pc=0x4f10
                compare_tail(dll,mem,cpu,mpr,22); count+=1
                assert cpu.pc==0x4c16
            compare_tail(dll,mem,cpu,mpr,23); count+=1
            assert cpu.pc==0x49b9 and cpu.sp==0xe2
            compare_tail(dll,mem,cpu,mpr,23); count+=1
            assert cpu.pc==0x49d8
    for pc in (0x4c11,0x4ef4,0x4f31,0x4f10,0x49b9):
        for problem in ("bank","frame","code"):
            mem=image.copy()
            layout=([(0,0x4c15),(2,0x49b8)]+[(o+4,v) for o,v in root] if pc in (0x4ef4,0x4f10)
                    else [(0,0x4f0a),(2,0x4c15),(4,0x49b8)]+[(o+6,v) for o,v in root] if pc==0x4f31
                    else root if pc==0x49b9
                    else [(0,0x49b8)]+[(o+2,v) for o,v in root])
            stack(mem,0xe0,layout)
            cpu=cpu_model.CPU(pc,0,0,0,0,0xe0); mpr=mapping(0x68)
            if problem=="bank": mpr[4]^=1
            elif problem=="frame": mem[0x21e1]^=1
            else: mem[pc]^=1
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            owner=0 if pc in (0x4ef4,0x4f10) else 1
            result=dll.stage_run_boot((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,owner)
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, (hex(pc),problem)
    print(f"{edition}: {count} $4C11/$4EF4/$4F31/$49B9 comparisons and guard rejection passed")


def verify_record_reader(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    start=((224 if edition=="jp" else 225)+0x3e7)*2048
    image[0x4000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
                                 for a in range(start,start+16384))
    assert image[0x447f:0x4497]==bytes.fromhex(
        "44 02 80 bc c8 b1 1c 8d c2 4e 20 c9 4e ad c3 4e 85 00 ad c4 4e 85 01 60")
    assert image[0x45eb:0x45f0]==bytes.fromhex("20 83 44 80 e7")
    root=[(0,0x42bc),(2,0x429c),(4,0x4d60),(6,0x401d)]
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
    count=0
    for direct in (False,True):
        mem=image.copy()
        stack(mem,0xe0,root)
        mem[0x201c:0x201e]=bytes.fromhex("00 50")
        mem[0x5001]=0; mem[0x4d7b]=0; mem[0x205b]=2
        cpu=cpu_model.CPU(0x45eb if direct else 0x447f,0x55,0x12,0,0,0xe0)
        mpr=mapping()
        if direct:
            compare_tail(dll,mem,cpu,mpr,37); count+=1
        else:
            compare_tail(dll,mem,cpu,mpr,35); count+=1
        assert cpu.pc==0x4483 and cpu.sp==0xde
        for _ in range(1200):
            pc=cpu.pc
            if pc==(0x45ee if direct else 0x443f): break
            if pc in (0x4483,0x4484,0x4486,0x4489): owner=35
            elif pc in (0x448c,0x448f,0x4491,0x4494,0x4496,0x4481): owner=36
            elif 0x4ec9<=pc<=0x4ef3 or 0x4f31<=pc<=0x4f47: owner=29
            elif 0x3a2e<=pc<=0x3a78 or 0x3965<=pc<=0x3970: owner=30
            else: raise AssertionError(f"unhandled reader boundary {pc:04x}")
            compare_tail(dll,mem,cpu,mpr,owner); count+=1
        else: raise AssertionError(f"reader exceeded step bound {cpu.pc:04x}")
        assert cpu.sp==0xe0
        assert cpu.pc==(0x45ee if direct else 0x443f)
    # Exercise both scan outcomes against authentic instruction bytes used
    # as a bounded data window. The pointer and comparison key are test inputs.
    for key in (0xc8,0x20,0xff):
        mem=image.copy()
        stack(mem,0xe0,[(0,0x4ed6),(2,0x448b),(4,0x4480)]+
              [(o+6,v) for o,v in root])
        mem[0x2000:0x2002]=bytes.fromhex("80 44")
        mem[0x37cc]=key
        cpu=cpu_model.CPU(0x3a2e,0x55,0x12,0,0,0xe0); mpr=mapping()
        for _ in range(150):
            if cpu.pc==0x4ed7: break
            compare_tail(dll,mem,cpu,mpr,30); count+=1
        else: raise AssertionError(f"3A2E scan did not return: {cpu.pc:04x}")
        assert bool(cpu.p&1)==(key==0xff) and cpu.sp==0xe2, (hex(key),hex(cpu.p),hex(cpu.sp))
    # Source, stack and bank guards at each new entry.
    for pc,owner,layout in (
        (0x447f,35,root),(0x4483,35,[(0,0x4480)]+[(o+2,v) for o,v in root]),
        (0x448c,36,[(0,0x45ed)]+[(o+2,v) for o,v in root]),(0x45eb,37,root),
        (0x4ec9,29,[(0,0x448b),(2,0x4480)]+[(o+4,v) for o,v in root]),
        (0x3a2e,30,[(0,0x4ed6),(2,0x448b),(4,0x4480)]+[(o+6,v) for o,v in root])):
        for problem in ("frame","code","bank"):
            mem=image.copy(); stack(mem,0xe0,layout)
            cpu=cpu_model.CPU(pc,0,0,0,0,0xe0); mpr=mapping()
            if problem=="frame": mem[0x21e1]^=1
            elif problem=="code": mem[pc]^=1
            else: mpr[3]^=1
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            boot={29:3,30:4}
            runner=dll.stage_run_boot if owner in boot else dll.stage_run_tail
            result=runner((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,boot.get(owner,owner))
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, (hex(pc),problem)
    print(f"{edition}: {count} $447F/$448C/$4EC9/$3A2E/$45EB reader comparisons and rejection passed")


def verify_record_builders(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    start=((224 if edition=="jp" else 225)+0x3e7)*2048
    image[0x4000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
                                 for a in range(start,start+16384))
    root=[(0,0x42c9),(2,0),(4,0x401d)]
    def mapping(bank=0x80):
        return (C.c_uint8*8)(0xff,0xf8,bank,0x81,0x69,0x6a,0x6b,0)
    count=0
    mem=image.copy(); stack(mem,0xe0,root)
    mem[0x201c:0x201e]=bytes.fromhex("00 50")
    cpu=cpu_model.CPU(0x4497,0x55,0x12,0xff,0,0xe0); mpr=mapping()
    for _ in range(30):
        if cpu.pc==0x3ab7: break
        compare_tail(dll,mem,cpu,mpr,31); count+=1
    else: raise AssertionError(f"4497 did not call: {cpu.pc:04x}")
    assert cpu.sp==0xde and mem[0x21df:0x21e1]==bytes.fromhex("b9 44")
    mem=image.copy(); stack(mem,0xe0,[(0,0x42bc),(2,0x429c),(4,0x4d60),(6,0x401d)])
    cpu=cpu_model.CPU(0x45ca,0x55,0x12,3,0,0xe0); mpr=mapping()
    compare_tail(dll,mem,cpu,mpr,32); count+=1
    assert cpu.pc==0x4446
    # The $4446 callee is outside this owner. Check its call separately,
    # then resume at the source return boundary with a controlled frame.
    assert mem[0x21df:0x21e1]==bytes.fromhex("cc 45")
    cpu.pc=0x45cd; cpu.sp=0xe0
    for _ in range(30):
        if cpu.pc==0x3ab7: break
        compare_tail(dll,mem,cpu,mpr,32); count+=1
    else: raise AssertionError(f"45ca did not call: {cpu.pc:04x}")
    assert cpu.sp==0xde and mem[0x21df:0x21e1]==bytes.fromhex("e7 45")
    # The far-call target runs with bank $82 and its saved mapping on stack.
    banked=image.copy()
    banked[0x4000:0x6000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(start+0x4000,start+0x6000))
    mem=banked.copy()
    stack(mem,0xe0,[(0,0x3ad4),(7,0x44b9),(9,0x42c9),(11,0),(13,0x401d)])
    cpu=cpu_model.CPU(0x45b1,0x55,0x12,3,0,0xe0); mpr=mapping(0x82)
    for _ in range(10):
        if cpu.pc==0x4696: break
        compare_tail(dll,mem,cpu,mpr,33); count+=1
    else: raise AssertionError(f"45b1 did not call: {cpu.pc:04x}")
    assert cpu.sp==0xdd
    # Both direct-page builders must reject altered source, bank and return.
    for pc,owner,layout in ((0x4497,31,root),(0x45ca,32,
        [(0,0x42bc),(2,0x429c),(4,0x4d60),(6,0x401d)])):
        for problem in ("frame","code","bank"):
            mem=image.copy(); stack(mem,0xe0,layout)
            cpu=cpu_model.CPU(pc,0,0,0,0,0xe0); mpr=mapping()
            if problem=="frame": mem[0x21e1]^=1
            elif problem=="code": mem[pc]^=1
            else: mpr[2]^=1
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            result=dll.stage_run_boot((C.c_uint8*65536).from_buffer(mem),
                C.byref(cpu),C.byref(cycles),mpr,owner-26)
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, (hex(pc),problem)
    print(f"{edition}: {count} $4497/$45CA builder comparisons and rejection passed")


def verify_45b1_resume(dll, track, edition):
    base=((224 if edition=="jp" else 225)+0x3e7)*2048
    image=bytearray(65536)
    # Bank $82 occupies $4000..$5FFF during this far-call target.
    image[0x4000:0x6000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(base+0x4000,base+0x6000))
    assert image[0x45b1:0x45bd]==bytes.fromhex("a5 12 48 a4 11 a9 08 85 0e 20 96 46")
    mem=image.copy()
    stack(mem,0xe0,[(0,0x3ad4),(7,0x44b9),(9,0x42c9),(11,0),(13,0x401d)])
    mem[0x21e3:0x21e8]=bytes.fromhex("6b 6a 69 81 80")
    cpu=cpu_model.CPU(0x45b1,0x55,0x12,3,0,0xe0)
    mpr=(C.c_uint8*8)(0xff,0xf8,0x82,0x81,0x69,0x6a,0x6b,0)
    calls=[]; count=0; checked=set()
    for _ in range(120):
        pc=cpu.pc
        if pc in (0x4696,0x4552,0x4932,0x458e,0x424b):
            # External callees are separate owners. Model only their return
            # boundary and inspect the real JSR frame before resuming.
            lo=mem[0x2100|((cpu.sp+1)&255)]
            hi=mem[0x2100|((cpu.sp+2)&255)]
            raw=lo|(hi<<8)
            assert raw in (0x45bc,0x45cd,0x45d8,0x45e8,0x45f5,0x4620)
            calls.append((pc,raw))
            if pc==0x424b: break
            cpu.sp=(cpu.sp+2)&255; cpu.pc=(raw+1)&65535
            continue
        if pc in (0x45b1,0x45b4,0x45df,0x45e0,0x4610,0x4611,0x461e):
            checked.add(pc)
            off=int(pc in (0x45b4,0x45df,0x4611,0x461e))
            if pc==0x4611:
                assert mem[0x2100|((cpu.sp+1)&255)]==cpu.x
            for problem in ("frame","code","bank","outer"):
                bad=mem.copy(); c=cpu_model.CPU.from_buffer_copy(cpu)
                m=(C.c_uint8*8)(*mpr)
                if problem=="frame": bad[0x2100|((c.sp+off+1)&255)]^=1
                elif problem=="outer": bad[0x2100|((c.sp+off+8)&255)]^=1
                elif problem=="code": bad[c.pc]^=1
                else: m[2]^=1
                before=bad.copy(); state=cpu_model.state(c); old=list(m); n=C.c_uint(999)
                ok=dll.stage_run_boot((C.c_uint8*65536).from_buffer(bad),
                    C.byref(c),C.byref(n),m,7)
                assert not ok and bad==before and cpu_model.state(c)==state and list(m)==old and n.value==999, (hex(pc),problem)
        compare_tail(dll,mem,cpu,mpr,33); count+=1
    else: raise AssertionError(f"45B1 did not reach final call: {cpu.pc:04x}")
    assert checked=={0x45b1,0x45b4,0x45df,0x45e0,0x4610,0x4611,0x461e}
    assert [pc for pc,_ in calls]==[0x4696,0x4696,0x4552,0x4932,0x458e,0x424b]
    print(f"{edition}: {count} $45B1 post-call/PHX comparisons and guard rejection passed")


def verify_panel_scan(dll, track, edition):
    base=0x75c8 if edition=="jp" else 0x75c6
    start=((224 if edition=="jp" else 225)+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(start,start+16384))
    assert image[base:base+19]==bytes.fromhex(
        "a2 01 bd 80 27 c9 02 d0 04 da 44 07 fa e8 e0 08 d0 f0 60")
    root=[(0,0x432a),(2,0x5a6d),(4,0x42bc),(6,0x429c),(8,0x4d60),(10,0x401d)]
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
    count=0
    for slots in ((0,1,3,4,5,6,7),(2,2,2,2,2,2,2),(0,2,0,2,0,2,0)):
        mem=image.copy(); stack(mem,0xe0,root)
        # Controlled slot status values exercise both branches independently
        # of the uninitialized original sector's panel state.
        mem[0x2781:0x2788]=bytes(slots)
        cpu=cpu_model.CPU(base,0x55,0x12,0,0,0xe0); mpr=mapping()
        calls=[]
        for _ in range(100):
            if cpu.pc==base+19:
                calls.append(cpu.x)
                # Renderer is outside this owner. Check the actual BSR frame
                # and model its return with X clobbered to test PLX.
                lo=mem[0x2100|((cpu.sp+1)&255)]
                hi=mem[0x2100|((cpu.sp+2)&255)]
                assert (lo|(hi<<8))==base+11
                cpu.sp=(cpu.sp+2)&255
                cpu.pc=(lo|(hi<<8))+1
                cpu.x^=0xff
            if cpu.pc==0x432b: break
            compare_tail(dll,mem,cpu,mpr,38); count+=1
        else: raise AssertionError(f"75C8 scan did not return: {cpu.pc:04x}")
        assert calls==[i+1 for i,v in enumerate(slots) if v==2]
        assert cpu.sp==0xe2
    for pc,layout in ((base,root),(base+10,[(o+1,v) for o,v in root]),
                      (base+12,[(o+1,v) for o,v in root])):
        for problem in ("frame","code","bank"):
            mem=image.copy(); stack(mem,0xe0,layout)
            cpu=cpu_model.CPU(pc,0,0,0,0,0xe0); mpr=mapping()
            if problem=="frame": mem[0x21e1+int(pc!=base)]^=1
            elif problem=="code": mem[base]^=1
            else: mpr[3]^=1
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); cycles=C.c_uint(999)
            result=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),
                C.byref(cpu),C.byref(cycles),mpr,38)
            assert not result and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and cycles.value==999, (hex(pc),problem)
    print(f"{edition}: {count} $75C8/$75C6 panel scan comparisons and rejection passed")


def verify_panel_render_prefix(dll, track, edition):
    jp=edition=="jp"
    start=((224 if jp else 225)+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(start,start+16384))
    base=0x75db if jp else 0x75d9
    table=0x764b if jp else 0x7649
    helper=0x5237 if jp else 0x51f9
    count=0
    # Controlled slot and sentinel inputs exercise both branches of the
    # authentic code. They are instruction tests, not captured game state.
    for slot in range(1,8):
        for sentinel in (False,True):
            mem=image.copy()
            stack(mem,0xe0,[(0,base-8),(3,0x432a),(5,0x826d),
                (7,0x42bc),(9,0x429c),(11,0x4d60),(13,0x401d)])
            mem[0x2100|0xe3]=slot
            mem[0x21e3]=slot
            put_frame(mem,0xe0,5,(slot*0x213d)&65535)  # saved $1C/$1D
            ptr=mem[table+2*(slot-1)]|(mem[table+2*(slot-1)+1]<<8)
            if sentinel: mem[ptr]=0xff
            cpu=cpu_model.CPU(base,0x55,slot,0x34,1,0xe0)
            mpr=(C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
            for _ in range(40):
                if cpu.pc in (helper,base-7): break
                compare_tail(dll,mem,cpu,mpr,80); count+=1
            else: raise AssertionError(f"panel prefix did not exit: {cpu.pc:04x}")
            if sentinel or image[ptr]==0xff:
                assert cpu.pc==base-7 and cpu.sp==0xe2
            else:
                assert cpu.pc==helper and cpu.sp==0xde
                assert mem[0x21df:0x21e1]==bytes(((base+52)&255,(base+52)>>8))
    for problem in ("frame","slot","outer","root","code","bank"):
        mem=image.copy()
        stack(mem,0xe0,[(0,base-8),(3,0x432a),(5,0x826d),
            (7,0x42bc),(9,0x429c),(11,0x4d60),(13,0x401d)])
        mem[0x21e3]=1
        cpu=cpu_model.CPU(base,0x55,1,0x34,1,0xe0)
        mpr=(C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
        if problem=="frame": mem[0x21e1]^=1
        elif problem=="slot": mem[0x21e3]=8
        elif problem=="outer": mem[0x21e8]^=1
        elif problem=="root": mem[0x21ea]^=1
        elif problem=="code": mem[base+24]^=1
        else: mpr[3]^=1
        before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
        ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),
            C.byref(cpu),C.byref(n),mpr,80)
        assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999, problem
    print(f"{edition}: {count} $75DB/$75D9 prefix comparisons and guard rejection passed")


def verify_panel_scale(dll, track, edition):
    jp=edition=="jp"
    start=((224 if jp else 225)+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(start,start+16384))
    base=0x5237 if jp else 0x51f9
    call=0x760d if jp else 0x760b
    scan=0x75d3 if jp else 0x75d1
    count=0
    def setup():
        mem=image.copy()
        stack(mem,0xe0,[(0,call+2),(2,scan),(5,0x432a),(7,0x826d),
            (9,0x42bc),(11,0x429c),(13,0x4d60),(15,0x401d)])
        mem[0x21e5]=1
        return mem
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
    # Constructed arithmetic operands exercise both carry paths in the
    # original helper, with the original code and authentic caller layout.
    for low,high,offset in ((0,0,0),(1,255,255),(255,255,255),(128,17,31)):
        mem=setup(); put_frame(mem,0xe0,7,(low*257+high)&65535)
        mem[0x4f8b]=low; mem[0x4f8c]=high
        cpu=cpu_model.CPU(base,offset,0x12,0x34,1,0xe0); mpr=mapping()
        for _ in range(25):
            if cpu.pc==call+3: break
            compare_tail(dll,mem,cpu,mpr,81); count+=1
        else: raise AssertionError(f"panel scale did not return: {cpu.pc:04x}")
        assert cpu.sp==0xe2
    for problem in ("frame","slot","outer","root","caller","code","bank"):
        mem=setup(); cpu=cpu_model.CPU(base,0,0,0,0,0xe0); mpr=mapping()
        if problem=="frame": mem[0x21e1]^=1
        elif problem=="slot": mem[0x21e5]=8
        elif problem=="outer": mem[0x21ea]^=1
        elif problem=="root": mem[0x21ec]^=1
        elif problem=="caller": mem[call]^=1
        elif problem=="code": mem[base]^=1
        else: mpr[3]^=1
        before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
        ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),
            C.byref(cpu),C.byref(n),mpr,81)
        assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999, problem
    print(f"{edition}: {count} panel $5237/$51F9 address-helper comparisons and rejection passed")


def verify_panel_vdc(dll, track, edition):
    jp=edition=="jp"
    start=((224 if jp else 225)+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(start,start+16384))
    base=0x75db if jp else 0x75d9
    counter=0x7649 if jp else 0x7647
    def setup():
        mem=image.copy()
        stack(mem,0xe0,[(0,0x75d3 if jp else 0x75d1),(3,0x432a),
            (5,0x826d),(7,0x42bc),(9,0x429c),(11,0x4d60),(13,0x401d)])
        mem[0x21e3]=1
        return mem
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
    count=0
    # Controlled VDC port values exercise instruction semantics, not device
    # timing. Code bytes come directly from the authenticated track.
    for iterations in (1,2,3):
        mem=setup(); mem[0x205a]=1; mem[0x200e]=0x23; mem[0x200f]=0x01
        mem[counter]=iterations; mem[counter+1]=0x40
        mem[2]=0x45; mem[3]=0x67
        cpu=cpu_model.CPU(base+53,0x55,0x12,0x34,1,0xe0); mpr=mapping()
        for _ in range(100):
            if cpu.pc==base+22: break
            compare_tail(dll,mem,cpu,mpr,82); count+=1
        else: raise AssertionError(f"panel VDC loop did not exit: {cpu.pc:04x}")
        assert mem[counter]==0 and mem[0x205a]==0
    # A zero counter wraps on DEC rather than terminating before the write.
    mem=setup(); mem[counter]=0; mem[0x205a]=1
    cpu=cpu_model.CPU(base+100,0x55,0x12,0x34,1,0xe0); mpr=mapping()
    compare_tail(dll,mem,cpu,mpr,82); count+=1
    assert mem[counter]==255 and cpu.pc==base+103 and not (cpu.p&2)
    for problem in ("frame","slot","outer","root","code","bank"):
        mem=setup(); cpu=cpu_model.CPU(base+53,0,0,0,0,0xe0); mpr=mapping()
        if problem=="frame": mem[0x21e1]^=1
        elif problem=="slot": mem[0x21e3]=8
        elif problem=="outer": mem[0x21e8]^=1
        elif problem=="root": mem[0x21ea]^=1
        elif problem=="code": mem[base+90]^=1
        else: mpr[3]^=1
        before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
        ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),
            C.byref(cpu),C.byref(n),mpr,82)
        assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999, problem
    print(f"{edition}: {count} panel VDC-loop comparisons and guard rejection passed")



def verify_choice_output(dll,track,edition):
    jp=edition=="jp"
    start=(224+0x3e7 if jp else 225+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x6000]=bytes(track[(a//2048)*2352+16+a%2048]
                              for a in range(start,start+8192))
    base,sub,callee,resume=(0x5b44,0x5b53,0x5ca7,0x59e3) if jp else (
                          0x5ac2,0x5ad1,0x5c25,0x5961)
    assert image[base:base+15]==bytes.fromhex(
        "20 53 5b 68 85 1b 68 85 1a 20 7a 4f 4c e3 59" if jp else
        "20 d1 5a 68 85 1b 68 85 1a 20 7a 4f 4c 61 59")
    assert image[sub:sub+12]==bytes.fromhex(
        "a0 0e b1 18 a8 b2 1a 91 0c 20 a7 5c" if jp else
        "a0 0e b1 18 a8 b2 1a 91 0c 20 25 5c")
    assert image[0x4313:0x4319]==bytes.fromhex(
        "20 29 57 4c f5 40" if jp else "20 af 56 4c f5 40")
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0)
    count=0
    # Controlled pointer inputs refer to authenticated code bytes. This is
    # an instruction fixture, not a reconstructed gameplay state.
    for ptr in (base,sub,base-0x40):
      mem=image.copy(); sp=0xe0
      stack(mem,sp,[(2,0x578a if jp else 0x5710),(4,0x1260),
                    (6,0x8a27),(8,0x4315),(10,0x42bc),(12,0x429c),(14,0x4d60)])
      mem[0x2100|((sp+1)&255)]=0x60
      mem[0x2100|((sp+2)&255)]=0xa5
      mem[0x2018:0x201a]=bytes((ptr&255,ptr>>8))
      mem[0x201a:0x201c]=bytes((sub&255,sub>>8))
      mem[0x200c:0x200e]=bytes((0,0x30))
      cpu=cpu_model.CPU(base,0x60,3,15,0,sp); mpr=mapping()
      for _ in range(32):
        pc=cpu.pc
        if pc==callee:
            # The nested callee and the remainder of the enclosing
            # subroutine are outside these owners. Check their real return
            # words and resume the separately verified caller.
            for expected in (sub+11,base+2):
                lo=mem[0x2100|((cpu.sp+1)&255)]
                hi=mem[0x2100|((cpu.sp+2)&255)]
                assert lo|hi<<8==expected
                cpu.sp=(cpu.sp+2)&255; cpu.pc=((lo|hi<<8)+1)&65535
            continue
        if pc==0x4f7a:
            lo=mem[0x2100|((cpu.sp+1)&255)]
            hi=mem[0x2100|((cpu.sp+2)&255)]
            assert lo|hi<<8==base+11
            cpu.sp=(cpu.sp+2)&255; cpu.pc=((lo|hi<<8)+1)&65535
            continue
        if pc==resume: break
        owner=83 if base<=pc<=base+12 else 84
        assert owner==83 or sub<=pc<=sub+9, f"unexpected output PC {pc:04x}"
        compare_tail(dll,mem,cpu,mpr,owner); count+=1
      else: raise AssertionError("choice output did not resume")
      assert cpu.sp==(sp+2)&255 and mem[0x201a:0x201c]==bytes((0xa5,0x60))
    # Each owner must reject source, mapping and nested/outer frame
    # mutations before changing CPU, memory, mapping or cycle output.
    for pc,owner in ((base,83),(sub,84)):
      for fault in ("code","operand","frame","caller","outer","root-code","bank","flags"):
        mem=image.copy(); sp=0xe0; mpr=mapping()
        if owner==83:
            stack(mem,sp,[(2,0x578a if jp else 0x5710),(4,0x1260),(6,0x8a27),
                          (8,0x4315),(10,0x42bc),(12,0x429c),(14,0x4d60)])
            frame,outer=2,8
        else:
            stack(mem,sp,[(0,base+2),(4,0x578a if jp else 0x5710),(6,0x1260),
                          (8,0x8a27),(10,0x4315),(12,0x42bc),(14,0x429c),(16,0x4d60)])
            frame,outer=0,10
        if fault=="code": mem[pc]^=1
        elif fault=="operand": mem[pc+2]^=1
        elif fault=="frame": mem[0x2100|((sp+frame+1)&255)]^=1
        elif fault=="caller": mem[0x2100|((sp+(8 if owner==83 else 4)+1)&255)]^=1
        elif fault=="outer": mem[0x2100|((sp+outer+3)&255)]^=1
        elif fault=="root-code": mem[0x4313]^=1
        elif fault=="bank": mpr[3]^=1
        cpu=cpu_model.CPU(pc,0x60,3,15,0x20 if fault=="flags" else 0,sp)
        before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
        ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(n),mpr,owner)
        assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999, (pc,fault)
    print(f"{edition}: {count} choice-output instruction comparisons and guard mutations passed")






def verify_world_toggle(dll,track,edition):
    jp=edition=="jp"
    start=(224+0x3e7 if jp else 225+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x6000]=bytes(track[(a//2048)*2352+16+a%2048]
                              for a in range(start,start+8192))
    base,field,dest=(0x5ca7,0x5ca6,0x53e8) if jp else (0x5c25,0x5c24,0x536e)
    assert image[base:base+15]==bytes.fromhex(
        "a9 f0 8d a6 5c 80 05 a9 ef 8d a6 5c 20 e8 53" if jp else
        "a9 f0 8d 24 5c 80 05 a9 ef 8d 24 5c 20 6e 53")
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0)
    count=0
    # Both real source entries are exercised with controlled caller frames.
    # The world-choice JSR has two saved pointer bytes between frames.
    for world in (False,True):
      for entry in (0,7):
        mem=image.copy(); sp=0xe0; mpr=mapping()
        if world:
            frames=[(0,0x5b5e if jp else 0x5adc),(2,0x5b46 if jp else 0x5ac4),
                    (4,0x1260),(6,0x578a if jp else 0x5710),(8,0x1260),
                    (10,0x8a27),(12,0x4315),(14,0x42bc),(16,0x429c),(18,0x4d60)]
        else:
            frames=[(0,0x5c9a if jp else 0x5c18),(2,0x5d10 if jp else 0x5c8e),
                    (4,0x59e5 if jp else 0x5963),(6,0x578a if jp else 0x5710),
                    (8,0x1260),(10,0x8a27),(12,0x4315),(14,0x42bc),
                    (16,0x429c),(18,0x4d60)]
        stack(mem,sp,frames)
        cpu=cpu_model.CPU(base+entry,0x60,3,15,0,sp)
        for _ in range(8):
            if cpu.pc==dest: break
            compare_tail(dll,mem,cpu,mpr,85); count+=1
        else: raise AssertionError("toggle did not call item service")
        assert mem[field]==(0xf0 if entry==0 else 0xef)
        assert mem[0x2100|((cpu.sp+1)&255)]==(base+14)&255
        assert mem[0x2100|((cpu.sp+2)&255)]==(base+14)>>8
        for fault in ("code","frame","caller","outer","root-code","bank","flags"):
            bad=image.copy(); stack(bad,sp,frames); mpr=mapping()
            if fault=="code": bad[base+1]^=1
            elif fault=="frame": bad[0x2100|((sp+1)&255)]^=1
            elif fault=="caller": bad[0x2100|((sp+3)&255)]^=1
            elif fault=="outer": bad[0x2100|((sp+13)&255)]^=1
            elif fault=="root-code": bad[0x4313]^=1
            elif fault=="bank": mpr[3]^=1
            cpu=cpu_model.CPU(base+entry,0x60,3,15,0x20 if fault=="flags" else 0,sp)
            before=bad.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
            ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(bad),C.byref(cpu),C.byref(n),mpr,85)
            assert not ok and bad==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999, (world,entry,fault)
    print(f"{edition}: {count} toggle instruction comparisons and guard mutations passed")

def verify_slot_dispatch(dll, track, edition):
    base=((224 if edition=="jp" else 225)+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(base,base+16384))
    assert image[0x6da4:0x6dbd]==bytes.fromhex(
        "73 81 27 8f 6d 07 00 a9 03 8d 81 27 a9 01 20 80 6e a9 01 20 88 6e 20 63 e0")
    root=[(0,0x432a),(2,0x746d),(4,0x42bc),(6,0x429c),(8,0x4d60),(10,0x401d)]
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
    count=0
    for slots in ((0,1,2,3,4,5,6),(2,0,2,0,2,0,2)):
        mem=image.copy(); stack(mem,0xe0,root)
        mem[0x2781:0x2788]=bytes(slots)
        cpu=cpu_model.CPU(0x6da4,0x55,0x12,3,0,0xe0); mpr=mapping()
        calls=[]
        for _ in range(20):
            if cpu.pc==0x6dba: break
            if cpu.pc in (0x6e80,0x6e88):
                target=cpu.pc
                lo=mem[0x2100|((cpu.sp+1)&255)]
                hi=mem[0x2100|((cpu.sp+2)&255)]
                raw=lo|(hi<<8); calls.append((target,raw))
                assert raw=={0x6e80:0x6db4,0x6e88:0x6db9,0xe063:0x6dbc}[target]
                cpu.sp=(cpu.sp+2)&255; cpu.pc=(raw+1)&65535
                continue
            compare_tail(dll,mem,cpu,mpr,39); count+=1
        else: raise AssertionError(f"6DA4 did not reach E063: {cpu.pc:04x}")
        assert mem[0x6d8f:0x6d96]==bytes(slots), "TII destination must advance"
        assert mem[0x2781]==3
        assert [x for x,_ in calls]==[0x6e80,0x6e88]
    for problem in ("frame","code","bank"):
        mem=image.copy(); stack(mem,0xe0,root)
        cpu=cpu_model.CPU(0x6da4,0,0,0,0,0xe0); mpr=mapping()
        if problem=="frame": mem[0x21e1]^=1
        elif problem=="code": mem[0x6da4]^=1
        else: mpr[3]^=1
        before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
        ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(n),mpr,39)
        assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999
    print(f"{edition}: {count} $6DA4 slot transfer/service bridge comparisons and rejection passed")


def verify_alternate_record_frames(dll, track, edition):
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    start=((224 if edition=="jp" else 225)+0x3e7)*2048
    image[0x4000:0x6000]=bytes(track[(a//2048)*2352+16+a%2048]
                                 for a in range(start,start+8192))
    count=0
    for pc,owner,bank in ((0x34f4,25,0x81),(0x34ff,26,0x81),
                           (0x3511,28,0x68),(0x3518,40,0x81)):
        for pair in ((0x4c10,0x49b8),(0x4c29,0x4a18)):
            frame=[(0,0x3141),(2,0x0080),(4,0x3117),(6,0x4f64),
                   (8,pair[0]),(10,pair[1]),(12,0x42bc),(14,0x429c),
                   (16,0x4d60),(18,0x401d)]
            mem=image.copy(); stack(mem,0xe0,frame)
            mpr=(C.c_uint8*8)(0xff,0xf8,0x80,bank,0x69,0x6a,0x6b,0)
            cpu=cpu_model.CPU(pc,0x55,0x12,0x34,1,0xe0)
            compare_tail(dll,mem,cpu,mpr,owner); count+=1
        # Both combinations of the two unrelated caller pairs must fail.
        for pair in ((0x4c10,0x4a18),(0x4c29,0x49b8)):
            mem=image.copy()
            stack(mem,0xe0,[(0,0x3141),(2,0x0080),(4,0x3117),(6,0x4f64),
                (8,pair[0]),(10,pair[1]),(12,0x42bc),(14,0x429c),
                (16,0x4d60),(18,0x401d)])
            mpr=(C.c_uint8*8)(0xff,0xf8,0x80,bank,0x69,0x6a,0x6b,0)
            cpu=cpu_model.CPU(pc,0,0,0,0,0xe0)
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
            ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(n),mpr,owner)
            assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999, (hex(pc),pair)
    # The same paired caller words must survive the bank mapper, table
    # scanner, and CD-register restore owners.
    for pc,ret,bank in ((0x329b,0x3501,0x81),(0x329b,0x352f,0x81),
                         (0x3315,0x34fc,0x81),(0x3315,0x352a,0x81),
                         (0x3692,0x3513,0x68)):
        for pair in ((0x4c10,0x49b8),(0x4c29,0x4a18),
                     (0x4c10,0x4a18),(0x4c29,0x49b8)):
            mem=image.copy()
            stack(mem,0xe0,[(0,ret),(2,0x3141),(4,0x0080),(6,0x3117),
                (8,0x4f64),(10,pair[0]),(12,pair[1]),(14,0x42bc),
                (16,0x429c),(18,0x4d60),(20,0x401d)])
            mpr=(C.c_uint8*8)(0xff,0xf8,0x80,bank,0x69,0x6a,0x6b,0)
            cpu=cpu_model.CPU(pc,0x55,0x12,0x34,1,0xe0)
            if pair in ((0x4c10,0x49b8),(0x4c29,0x4a18)):
                try: compare_tail(dll,mem,cpu,mpr,22)
                except AssertionError as e: raise AssertionError((hex(pc),hex(ret),pair,str(e))) from e
                count+=1
            else:
                before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
                ok=dll.stage_run_boot((C.c_uint8*65536).from_buffer(mem),
                    C.byref(cpu),C.byref(n),mpr,0)
                assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999, (hex(pc),pair)
    print(f"{edition}: {count} canonical/alternate $34F4/$34FF/$3511/$3518 comparisons and mixed-frame rejection passed")


def verify_pad_far_frames(dll, track, edition):
    base=((224 if edition=="jp" else 225)+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(base,base+16384))
    pairs={0x6e5d:0x6e80,0x6e6c:0x6e80,0x6e76:0x6e80,
           0x6e61:0x6e88,0x6e70:0x6e88,0x6e7e:0x6e88,0x6e7a:0x6e90}
    for ret,target in pairs.items():
        assert image[ret-1]==0x44
        rel=image[ret]
        assert (ret+1+(rel if rel<128 else rel-256))&65535==target
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
    count=0
    for ret,target in pairs.items():
        for candidate in (0x6e80,0x6e88,0x6e90):
            for delta in (0,2,4,7):
                mem=image.copy()
                stack(mem,0xe0,[(0,ret),(2,0x432a),(4,0x746d),(6,0x42bc),
                                (8,0x429c),(10,0x4d60),(12,0x401d)])
                cpu=cpu_model.CPU(candidate+delta,0x55,0x12,0x34,1,0xe0); mpr=mapping()
                if candidate==target:
                    compare_tail(dll,mem,cpu,mpr,44); count+=1
                else:
                    before=mem.copy(); state=cpu_model.state(cpu); n=C.c_uint(999)
                    ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),
                        C.byref(cpu),C.byref(n),mpr,44)
                    assert not ok and mem==before and cpu_model.state(cpu)==state and n.value==999, (hex(ret),hex(candidate),delta)
        # At the far trampoline, the inner JSR return identifies the
        # corresponding wrapper and the outer BSR identifies the caller.
        for inner in (0x6e86,0x6e8e,0x6e96):
            mem=image.copy()
            stack(mem,0xe0,[(0,inner),(2,ret),(4,0x432a),(6,0x746d),
                            (8,0x42bc),(10,0x429c),(12,0x4d60),(14,0x401d)])
            ok=dll.stage_run_padframe((C.c_uint8*65536).from_buffer(mem),0xe0,0,mapping())
            assert bool(ok)==(inner==target+6), (hex(ret),hex(inner))
    for ret,target in ((0x6db4,0x6e80),(0x6db9,0x6e88)):
        for candidate in (0x6e80,0x6e88,0x6e90):
            for delta in (0,2,4,7):
                mem=image.copy()
                stack(mem,0xe0,[(0,ret),(2,0x432a),(4,0x746d),(6,0x42bc),
                                (8,0x429c),(10,0x4d60),(12,0x401d)])
                cpu=cpu_model.CPU(candidate+delta,0x55,0x12,0x34,1,0xe0); mpr=mapping()
                if candidate==target:
                    compare_tail(dll,mem,cpu,mpr,44); count+=1
                else:
                    before=mem.copy(); state=cpu_model.state(cpu); n=C.c_uint(999)
                    ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),
                        C.byref(cpu),C.byref(n),mpr,44)
                    assert not ok and mem==before and cpu_model.state(cpu)==state and n.value==999
        for inner in (0x6e86,0x6e8e,0x6e96):
            mem=image.copy()
            stack(mem,0xe0,[(0,inner),(2,ret),(4,0x432a),(6,0x746d),
                            (8,0x42bc),(10,0x429c),(12,0x4d60),(14,0x401d)])
            ok=dll.stage_run_padframe((C.c_uint8*65536).from_buffer(mem),0xe0,0,mapping())
            assert bool(ok)==(inner==target+6), (hex(ret),hex(inner))
    print(f"{edition}: {count} far-pad instruction comparisons and paired/crossed frame guards passed")


def verify_stage_call_pointer(dll, track, edition):
    base=((224 if edition=="jp" else 225)+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(base,base+16384))
    assert image[0x4319:0x432b]==bytes.fromhex(
        "a5 1c 48 a5 1d 48 20 b9 41 a9 43 48 a9 2a 48 6c 1c 20")
    assert image[0x41b9:0x41c5]==bytes.fromhex("c8 b1 1c aa c8 b1 1c 85 1d 86 1c 60")
    assert image[0x432b:0x4334]==bytes.fromhex("68 85 1d 68 85 1c 4c f9 40")
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
    count=0
    # Controlled pointer-table inputs exercise byte order and page crossing.
    # The instructions under test remain the authenticated Track 02 bytes.
    for target in (0x6da4,0xe018):
      for ptr in (0x2700,0x27ff,0x2800,0x2900):
        mem=image.copy()
        stack(mem,0xe0,[(0,0x42bc),(2,0x429c),(4,0x4d60),(6,0x401d)])
        mem[0x201c:0x201e]=ptr.to_bytes(2,"little")
        mem[(ptr+1)&65535]=target&255; mem[(ptr+2)&65535]=target>>8
        cpu=cpu_model.CPU(0x4319,0x55,0x12,0,1,0xe0); mpr=mapping()
        for _ in range(32):
            if cpu.pc==target: break
            if cpu.pc==0x41b9 or 0x41ba<=cpu.pc<=0x41c4: owner=46
            else: owner=45
            compare_tail(dll,mem,cpu,mpr,owner); count+=1
        else: raise AssertionError(f"stage call did not dispatch: {cpu.pc:04x}")
        assert mem[0x201c:0x201e]==target.to_bytes(2,"little")
        assert mem[0x2100|((cpu.sp+1)&255)]==0x2a
        assert mem[0x2100|((cpu.sp+2)&255)]==0x43
        assert mem[0x2100|((cpu.sp+3)&255)]==ptr>>8
        assert mem[0x2100|((cpu.sp+4)&255)]==ptr&255
        if target==0xe018:
            def guard(context=0):
                return dll.stage_run_pause_guard((C.c_uint8*65536).from_buffer(mem),
                    cpu.sp,0,mpr,context)
            assert guard()
            # Saved pointer bytes are data and may take any value.
            for addr in (0x2100|((cpu.sp+1)&255),0x2100|((cpu.sp+5)&255),0x4319):
                mem[addr]^=1; assert not guard(),hex(addr); mem[addr]^=1
            mpr[4]^=1; assert not guard(); mpr[4]^=1
            # A nested System Card call retains the same caller frame.
            nested=mem.copy()
            sp=(cpu.sp-2)&255
            stack(nested,sp,[(0,0xef9d)])
            assert dll.stage_run_pause_guard((C.c_uint8*65536).from_buffer(nested),sp,0,mpr,1)
            nested[0x2100|((sp+1)&255)]^=1
            assert not dll.stage_run_pause_guard((C.c_uint8*65536).from_buffer(nested),sp,0,mpr,1)
        # Model only the callee's RTS. The native restoration owner must
        # consume the saved pointer, not a return address.
        cpu.sp=(cpu.sp+2)&255; cpu.pc=0x432b
        for _ in range(6):
            if cpu.pc==0x40f9: break
            compare_tail(dll,mem,cpu,mpr,47); count+=1
        else: raise AssertionError(f"stage restore did not finish: {cpu.pc:04x}")
        assert mem[0x201c:0x201e]==ptr.to_bytes(2,"little") and cpu.sp==0xe0
    for fault in ("root","code","mpr"):
        mem=image.copy(); stack(mem,0xe0,[(0,0x42bc),(2,0x429c),(4,0x4d60),(6,0x401d)])
        cpu=cpu_model.CPU(0x4319,0,0,0,0,0xe0); mpr=mapping()
        if fault=="root": mem[0x21e3]^=1
        elif fault=="code": mem[0x4319]^=1
        else: mpr[2]^=1
        before=mem.copy(); state=cpu_model.state(cpu); n=C.c_uint(999)
        ok=dll.stage_run_boot((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(n),mpr,8)
        assert not ok and mem==before and cpu_model.state(cpu)==state and n.value==999
    print(f"{edition}: {count} $4319/$4328/$432B instruction comparisons and root guards passed")


def verify_saved_slot_pointer(dll, track, edition):
    base=((224 if edition=="jp" else 225)+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(base,base+16384))
    scan=0x75c8 if edition=="jp" else 0x75c6
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
    count=0
    # Captured JP/US stream pointers and the older fixed test value.
    for ptr in (0x826d,0x856d,0x6d74):
        saved=((ptr&255)<<8)|(ptr>>8)
        root=[(0,0x432a),(2,saved),(4,0x42bc),(6,0x429c),(8,0x4d60),(10,0x401d)]
        for pc,owner in ((0x6da4,39),(scan,38)):
            mem=image.copy(); stack(mem,0xe0,root)
            cpu=cpu_model.CPU(pc,0x55,0x12,3,1,0xe0); mpr=mapping()
            compare_tail(dll,mem,cpu,mpr,owner); count+=1
            for addr in (0x21e1,0x21e5,0x21e7):
                bad=image.copy(); stack(bad,0xe0,root); bad[addr]^=1
                c=cpu_model.CPU(pc,0,0,0,0,0xe0); n=C.c_uint(999)
                ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(bad),C.byref(c),
                                      C.byref(n),mapping(),owner)
                assert not ok and n.value==999
        mem=image.copy()
        stack(mem,0xe0,[(0,0x6db4)]+[(o+2,v) for o,v in root])
        cpu=cpu_model.CPU(0x6e80,0x55,0x12,3,1,0xe0); mpr=mapping()
        compare_tail(dll,mem,cpu,mpr,44); count+=1
        stack(mem,0xe0,[(0,0x6e86),(2,0x6db4)]+[(o+4,v) for o,v in root])
        assert dll.stage_run_padframe((C.c_uint8*65536).from_buffer(mem),0xe0,0,mpr)
        mem[0x21e9]^=1
        assert not dll.stage_run_padframe((C.c_uint8*65536).from_buffer(mem),0xe0,0,mpr)
    print(f"{edition}: {count} saved-pointer slot/scan/far-pad comparisons and root guards passed")


def verify_slot_services(dll, track, edition):
    base=((224 if edition=="jp" else 225)+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(base,base+16384))
    wait=0x754b if image[0x7c80]==0xad else 0x7549
    assert image[0x6d89:0x6d8f]==bytes.fromhex("a9 0c 20 2d e0 60")
    assert image[wait:wait+9]==bytes.fromhex("9c 33 3b ad 33 3b f0 fb 60")
    assert image[0x6dcc:0x6dd1]==bytes((0x20,wait&255,wait>>8,0x80,0xe9))
    assert image[0x6dbd:0x6dcc]==bytes.fromhex(
        "ad 28 22 c9 40 f0 0d c9 10 f0 1c c9 01 f0 29")
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
    count=0
    for ptr in (0x826d,0x856d,0x6d74,0x27ff):
        saved=((ptr&255)<<8)|(ptr>>8)
        root=[(0,0x432a),(2,saved),(4,0x42bc),(6,0x429c),(8,0x4d60),(10,0x401d)]
        for pc,owner in ((0x6d89,48),(0x6df5,49),(0x6dcc,50),(0x6dbd,51)):
            # Use original instructions with controlled live slot and input values.
            for value in (0,1,0x10,0x40,0xff):
                mem=image.copy(); stack(mem,0xe0,root)
                mem[0x278a]=value if value<7 else value%7
                mem[0x2228]=value
                mem[0x6d8f:0x6d96]=bytes((0,1,2,3,4,5,6))
                mem[0x6d9d:0x6da4]=bytes((0,1,2,3,4,5,6))
                cpu=cpu_model.CPU(pc,0x55,0x12,3,0,0xe0); mpr=mapping()
                for iteration in range(24):
                    # An IRQ may set the VBlank byte while the wait is spinning.
                    if owner==50 and cpu.pc==wait+3: mem[0x3b33]=1
                    if cpu.pc==0xe02d:
                        # Fade service is independently owned. Model only RTS.
                        raw=mem[0x2100|((cpu.sp+1)&255)] | (mem[0x2100|((cpu.sp+2)&255)]<<8)
                        assert raw==0x6d8d
                        cpu.sp=(cpu.sp+2)&255; cpu.pc=raw+1
                    if owner==48 and cpu.pc==0x432b: break
                    if owner==49 and cpu.pc not in (0x6df5,0x6df8,0x6df9,0x6dfc,0x6dfd,0x6e00,0x6e02,0x6e09): break
                    if owner==50 and cpu.pc==0x6dcf: break
                    if owner==51 and cpu.pc not in (0x6dbd,0x6dc0,0x6dc2,0x6dc4,0x6dc6,0x6dc8,0x6dca): break
                    compare_tail(dll,mem,cpu,mpr,owner); count+=1
                else: raise AssertionError((hex(pc),hex(cpu.pc)))
            # The saved pointer is data. Real return words and mappings still matter.
            for fault in ("return","root","code","mpr"):
                mem=image.copy(); stack(mem,0xe0,root)
                cpu=cpu_model.CPU(pc,0x55,0x12,3,0,0xe0); mpr=mapping()
                if fault=="return": mem[0x21e1]^=1
                elif fault=="root": mem[0x21e5]^=1
                elif fault=="code": mem[pc]^=1
                else: mpr[3]^=1
                before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
                ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(n),mpr,owner)
                assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999, (hex(pc),fault)
        # Dispatch's final JSR enters the System Card joy owner. Check its
        # exact return frame and mapping while leaving the card body external.
        mem=image.copy(); stack(mem,0xe0,root)
        cpu=cpu_model.CPU(0x6dba,0x55,0x12,3,0,0xe0); mpr=mapping()
        compare_tail(dll,mem,cpu,mpr,39); count+=1
        assert cpu.pc==0xe063
        for fault in (None,"return","mpr"):
            m=mem.copy(); mapping2=mapping()
            c=cpu_model.CPU.from_buffer_copy(cpu); n=C.c_uint(999)
            if fault=="return": m[0x2100|((c.sp+1)&255)]^=1
            if fault=="mpr": mapping2[0]^=1
            before=m.copy(); state=cpu_model.state(c)
            ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(m),C.byref(c),C.byref(n),mapping2,52)
            if fault is None:
                assert ok and c.pc==0xe49a and n.value==4 and m==before
            else:
                assert not ok and cpu_model.state(c)==state and m==before and n.value==999
    print(f"{edition}: {count} slot fade/lookup/wait/input and joy handoff comparisons with variable saved pointers passed")


def verify_panel_poll_pointer(dll, track, edition):
    jp=edition=="jp"
    start=((224 if jp else 225)+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(start,start+16384))
    entry=0x755f if jp else 0x755d
    wait=entry-20
    assert image[entry:entry+11]==bytes((0xa9,0x3c,0x8d,0x8d,0x27,0x20,
        wait&255,wait>>8,0x20,0x63,0xe0))
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
    count=0
    # The stream pointer is data saved by $4319 below the $432A frame.
    # Exercise each input comparison and the VBlank wait with original code.
    for ptr in (0x826d,0x856d,0x6d0c,0x27ff):
        saved=((ptr&255)<<8)|(ptr>>8)
        root=[(0,0x432a),(2,saved),(4,0x42bc),(6,0x429c),(8,0x4d60),(10,0x401d)]
        for pad in (0,1,2,4,0xff):
            mem=image.copy(); stack(mem,0xe0,root)
            cpu=cpu_model.CPU(entry,0x55,0x12,3,0,0xe0); mpr=mapping()
            for _ in range(1000):
                if cpu.pc==0x432b: break
                if cpu.pc==0x7c80:
                    # The directory owner is a separate service boundary.
                    break
                if cpu.pc==0xe063:
                    raw=mem[0x2100|((cpu.sp+1)&255)]|(mem[0x2100|((cpu.sp+2)&255)]<<8)
                    assert raw in (entry+10,entry+25,entry+40)
                    cpu.sp=(cpu.sp+2)&255; cpu.pc=raw+1
                    mem[0x222d]=pad
                    continue
                if cpu.pc==wait+3: mem[0x3b33]=1  # VBlank wakes the wait.
                compare_tail(dll,mem,cpu,mpr,53); count+=1
            else: raise AssertionError(f"panel poll did not exit: {cpu.pc:04x}")
            assert cpu.pc in (0x432b,0x7c80)
        # A nested wait has an additional JSR frame above the trampoline.
        for nested in (False,True):
            for fault in ("return","outer1","outer2","root","code","mpr"):
                mem=image.copy()
                frames=[(o+(2 if nested else 0),v) for o,v in root]
                if nested: frames.insert(0,(0,entry+7))
                stack(mem,0xe0,frames)
                pc=wait if nested else entry
                cpu=cpu_model.CPU(pc,0,0,0,0,0xe0); mpr=mapping()
                off=2 if nested else 0
                if fault=="return": mem[0x2100|((0xe0+off+1)&255)]^=1
                elif fault=="outer1": mem[0x2100|((0xe0+off+5)&255)]^=1
                elif fault=="outer2": mem[0x2100|((0xe0+off+7)&255)]^=1
                elif fault=="root": mem[0x2100|((0xe0+off+11)&255)]^=1
                elif fault=="code": mem[pc]^=1
                else: mpr[3]^=1
                before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
                ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),
                    C.byref(cpu),C.byref(n),mpr,53)
                assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999, (hex(ptr),nested,fault)
    print(f"{edition}: {count} panel-poll comparisons with variable saved pointers and nested-frame rejection passed")


def verify_panel_directory_callers(dll,track,edition):
    jp=edition=="jp"
    start=((224 if jp else 225)+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(start,start+16384))
    poll=0x755f if jp else 0x755d
    directory=0x7c80 if jp else 0x7c7e
    flags=0x75b2 if jp else 0x75b0
    slots=0x7d76 if jp else 0x7d74
    assert image[poll+55:poll+61]==bytes((0x20,directory&255,directory>>8,0x44,0x1e,0x60))
    assert image[directory+88:directory+94]==bytes((0x44,0x47,0x20,flags&255,flags>>8,0xa9))
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
    count=0
    for ptr in (0x826d,0x856d,0x6d14,0x27ff):
        saved=((ptr&255)<<8)|(ptr>>8)
        root=[(0,0x432a),(2,saved),(4,0x42bc),(6,0x429c),(8,0x4d60),(10,0x401d)]
        def frames(nested):
            return ([(0,poll+57)]+[(o+2,v) for o,v in root]) if nested else root
        # Both direct stage dispatch and the poll's JSR enter the same
        # directory initializer. Its CD command is an external boundary.
        for nested in (False,True):
            mem=image.copy(); stack(mem,0xe0,frames(nested)); mem[0x2789]=0
            cpu=cpu_model.CPU(directory,0x55,0x12,3,0,0xe0); mpr=mapping()
            for _ in range(40):
                if cpu.pc==0xe04e: break
                compare_tail(dll,mem,cpu,mpr,54); count+=1
            else: raise AssertionError(f"directory setup did not call CD: {cpu.pc:04x}")
            for fault in ("return","outer1","outer2","root","code","mpr"):
                mem=image.copy(); stack(mem,0xe0,frames(nested))
                cpu=cpu_model.CPU(directory,0,0,0,0,0xe0); mpr=mapping()
                off=2 if nested else 0
                if fault=="return": mem[0x2100|0xe1]^=1
                elif fault=="outer1": mem[0x2100|((0xe0+off+5)&255)]^=1
                elif fault=="outer2": mem[0x2100|((0xe0+off+7)&255)]^=1
                elif fault=="root": mem[0x2100|((0xe0+off+11)&255)]^=1
                elif fault=="code": mem[directory]^=1
                else: mpr[3]^=1
                before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
                ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(n),mpr,54)
                assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999, (nested,fault)
        # Directory zero-state calls the flag initializer; the panel poll
        # calls its second entry after returning from the directory.
        for target,layout in ((flags,[(0,directory+92)]+[(o+2,v) for o,v in root]),
                              (flags,[(0,directory+92),(2,poll+57)]+[(o+4,v) for o,v in root]),
                              (flags+7,[(0,poll+59)]+[(o+2,v) for o,v in root])):
            mem=image.copy(); stack(mem,0xe0,layout)
            cpu=cpu_model.CPU(target,0x55,0x12,3,0,0xe0); mpr=mapping()
            for _ in range(60):
                if cpu.pc in ((directory+93),poll+60): break
                compare_tail(dll,mem,cpu,mpr,55); count+=1
            else: raise AssertionError(f"flag initializer did not return: {cpu.pc:04x}")
        # The nested directory's slot copier retains the same caller chain.
        mem=image.copy(); stack(mem,0xe0,[(0,slots-0x25),(2,directory+89),(4,poll+57)]+
            [(o+6,v) for o,v in root])
        cpu=cpu_model.CPU(slots,0x55,0x12,3,0,0xe0); mpr=mapping()
        for _ in range(12):
            compare_tail(dll,mem,cpu,mpr,56); count+=1
        # Poll's final JSR/BSR/RTS execute with their actual frame effects.
        mem=image.copy(); stack(mem,0xe0,root)
        cpu=cpu_model.CPU(poll+50,0x55,0x12,3,0,0xe0); mpr=mapping()
        for _ in range(3): compare_tail(dll,mem,cpu,mpr,53); count+=1
        assert cpu.pc==directory and mem[0x2100|((cpu.sp+1)&255)]==(poll+57)&255
    print(f"{edition}: {count} directory/flag/slot caller comparisons and nested-frame rejection passed")


def verify_panel_nonempty(dll,track,edition):
    jp=edition=="jp"
    start=((224 if jp else 225)+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(start,start+16384))
    entry=0x7c80 if jp else 0x7c7e
    init=0x7ce3 if jp else 0x7ce1
    scale=0x7dbf if jp else 0x7dbd
    sub=0x7d21 if jp else 0x7d1f
    flags=0x75b2 if jp else 0x75b0
    poll=0x755f if jp else 0x755d
    count=0
    for nested in (False,True):
        for mask in (1,2,4,8,16,31,32,128,255):
            for repetitions in (0,1,2):
                mem=image.copy()
                root=[(0,0x432a),(2,0x6d85),(4,0x42bc),(6,0x429c),(8,0x4d60),(10,0x401d)]
                layout=([(0,poll+57)]+[(o+2,v) for o,v in root]) if nested else root
                stack(mem,0xe0,layout)
                mem[0x2789]=1; mem[0x7e4b if jp else 0x7e49]=mask
                mem[0x278c]=repetitions
                cpu=cpu_model.CPU(entry,0x55,0x12,3,0,0xe0)
                mpr=(C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
                services=[]
                for _ in range(2500):
                    if cpu.pc in (0xe04e,0xe054,0xe051):
                        services.append(cpu.pc)
                        # Service behavior is tested separately. Resume with
                        # explicit success and the actual JSR return frame.
                        lo=mem[0x2100|((cpu.sp+1)&255)]
                        hi=mem[0x2100|((cpu.sp+2)&255)]
                        cpu.sp=(cpu.sp+2)&255
                        cpu.pc=((lo|(hi<<8))+1)&65535
                        cpu.a=0 if mask==128 and services==[0xe04e] else 1
                        continue
                    if cpu.pc in (0x432b,poll+58):
                        break
                    pc=cpu.pc
                    if pc in (entry,entry+3): owner=54
                    elif flags<=pc<=flags+21: owner=55
                    elif sub+49<=pc<=sub+84: owner=54
                    else: owner=58
                    compare_tail(dll,mem,cpu,mpr,owner); count+=1
                else: raise AssertionError(f"nonempty directory stalled at {cpu.pc:04x}")
                assert services==([0xe04e] if mask==128 else [0xe04e,0xe054,0xe051]), (mask,services)
        for pc,frames in ((init,[(0,entry+7)]),
                          (scale,[(0,init+26),(2,entry+7)])):
            for fault in ("return","root","code","mpr"):
                mem=image.copy()
                root=[(0,0x432a),(2,0x6d85),(4,0x42bc),(6,0x429c),(8,0x4d60),(10,0x401d)]
                outer=([(0,poll+57)]+[(o+2,v) for o,v in root]) if nested else root
                shift=4 if pc==scale else 2
                stack(mem,0xe0,frames+[(o+shift,v) for o,v in outer])
                cpu=cpu_model.CPU(pc,0,0,0,0,0xe0)
                mpr=(C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
                if fault=="return": mem[0x2100|0xe1]^=1
                elif fault=="root": mem[0x2100|((0xe0+shift+(2 if nested else 0)+5)&255)]^=1
                elif fault=="code": mem[pc]^=1
                else: mpr[3]^=1
                before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
                ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(n),mpr,58)
                assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999, (nested,hex(pc),fault)
    print(f"{edition}: {count} nonempty directory comparisons and corrupt-frame checks passed")


def verify_panel_write(dll,track,edition):
    jp=edition=="jp"
    start=((224 if jp else 225)+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(start,start+16384))
    base=0x7de5 if jp else 0x7de3
    assert image[base:base+6]==bytes((0xad,0x8c,0x27,0x8d,0x4b if jp else 0x49,0x7e))
    assert image[base+38:base+42]==bytes.fromhex("20 51 e0 60")
    count=0
    for ptr in (0x826d,0x856d,0x6d74):
        saved=((ptr&255)<<8)|(ptr>>8)
        root=[(0,0x432a),(2,saved),(4,0x42bc),(6,0x429c),(8,0x4d60),(10,0x401d)]
        mem=image.copy(); stack(mem,0xe0,root)
        cpu=cpu_model.CPU(base,0x55,0x12,3,0,0xe0)
        mpr=(C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
        for _ in range(32):
            if cpu.pc==0xe051:
                # The System Card write service owns the transfer.
                raw=mem[0x2100|((cpu.sp+1)&255)]|(mem[0x2100|((cpu.sp+2)&255)]<<8)
                assert raw==base+40
                cpu.sp=(cpu.sp+2)&255; cpu.pc=raw+1
            if cpu.pc==0x432b: break
            compare_tail(dll,mem,cpu,mpr,57); count+=1
        else: raise AssertionError(f"panel write did not return: {cpu.pc:04x}")
        assert mem[0x7e4b if jp else 0x7e49]==image[0x278c]
        assert mem[0x20f8:0x2100]==bytes((0x74 if jp else 0x72,0x7c,
            0x4b if jp else 0x49,0x7e,1,0,0x98,1))
        for fault in ("return","outer1","outer2","root","code","mpr"):
            mem=image.copy(); stack(mem,0xe0,root)
            cpu=cpu_model.CPU(base,0,0,0,0,0xe0)
            mpr=(C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
            if fault=="return": mem[0x21e1]^=1
            elif fault=="outer1": mem[0x21e5]^=1
            elif fault=="outer2": mem[0x21e7]^=1
            elif fault=="root": mem[0x21eb]^=1
            elif fault=="code": mem[base]^=1
            else: mpr[3]^=1
            before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
            ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(n),mpr,57)
            assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999, fault
    print(f"{edition}: {count} panel $7DE5/$7DE3 write comparisons and guard rejection passed")


def verify_bank_swap(dll,track,edition):
    """Compare authentic $3625/$3583 and nested $329B instructions.

    RAM, caller frames and initial bank indices are controlled test inputs.
    The code image is read from the pinned original Track 02.
    """
    base=0x25e800 if edition=="jp" else 0x25f000
    image=bytearray(65536)
    image[0x3000:0x4000]=bytes(track[((base+a)//2048)*2352+16+(base+a)%2048]
                                 for a in range(0x3000,0x4000))
    assert image[0x3625:0x3653]==bytes.fromhex(
        "ad 7a 30 48 20 9b 32 68 8d 7a 30 43 08 8d 7e 3b 43 10 8d 7f 3b "
        "43 20 8d 80 3b 43 40 8d 81 3b a9 00 85 2e 85 30 a9 60 85 2f 85 31 20 83 35")
    assert image[0x3583:0x35a1]==bytes.fromhex(
        "18 a9 14 6d 08 30 8d 82 3b 53 08 1a 8d 83 3b 53 10 1a 8d 84 3b "
        "53 20 1a 8d 85 3b 53 40 60")
    assert image[0x3653:0x3656]==bytes.fromhex("20 4e 35")
    assert image[0x329b:0x32a4]==bytes.fromhex("ac 00 30 20 fd 31 b1 00 f0")
    count=0
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
    def setup(index,root):
        mem=image.copy()
        stack(mem,0xe0,[(0,0x3141),(4,0x3117),(6,0x4f64),
            (8,0x4a38),(10,0x42bc),(12,0x429c),(14,0x2468),(16,root),(18,0x2468),(20,0x401d)])
        mem[0x2100|0xe3]=0x80
        mem[0x307a]=index
        mem[0x3008]=0x54
        mem[0x307b]=1
        mem[0x30a3:0x30a8]=bytes((index-0x54,index-0x53,index-0x52,index-0x51,0xff))
        return mem
    def run(mem,cpu,mpr,owner):
        nonlocal count
        expected=mem.copy()
        ref=cpu_model.CPU.from_buffer_copy(cpu)
        ref_mpr=list(mpr)
        op=expected[ref.pc]
        if op==0x43:  # TMA returns the actual live mapping, without changing P.
            mask=expected[(ref.pc+1)&65535]
            assert mask in (8,16,32,64)
            ref.a=ref_mpr[mask.bit_length()-1]
            ref.pc=(ref.pc+2)&65535
            wanted=4
        elif op==0x53:
            mask=expected[(ref.pc+1)&65535]
            assert mask in (8,16,32,64)
            ref_mpr[mask.bit_length()-1]=ref.a
            ref.pc=(ref.pc+2)&65535
            wanted=5
        else:
            wanted=step_ref(expected,ref)
        cycles=C.c_uint(999)
        fn=dll.stage_run_boot if owner==0 else dll.stage_run_tail
        ok=fn((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(cycles),mpr,owner)
        assert ok and cpu_model.state(cpu)==cpu_model.state(ref) and cycles.value==wanted and mem==expected and list(mpr)==ref_mpr, (
            f"owner={owner} pc={cpu.pc:04x} stack={mem[0x21de:0x21f0].hex()} 3000={mem[0x3000:0x3010].hex()} 3b7e={mem[0x3b7e:0x3b86].hex()} ok={ok} state={cpu_model.state(cpu)} "
            f"ref={cpu_model.state(ref)} cycles={cycles.value}/{wanted} mpr={list(mpr)}/{ref_mpr} "
            f"diff={[(hex(i),mem[i],expected[i]) for i in range(65536) if mem[i]!=expected[i]][:8]}")
        count+=1
    # The source maps the descriptor-selected bank, then calls the mapper.
    # Run the real nested $329B owner until its RTS, not a simulated return.
    for index in (0x68,0x70,0x7c):
      for root in (0x401d,0x42c9):
        mem=setup(index,root); cpu=cpu_model.CPU(0x3625,0x55,0x12,0x34,0x01,0xe0); mpr=mapping()
        for _ in range(250):
            pc=cpu.pc
            if pc==0x354e: break
            if 0x3625<=pc<=0x3650 and pc not in range(0x329b,0x32dd): owner=60
            elif 0x3583<=pc<=0x35a0 or pc==0x3653: owner=61
            elif 0x329b<=pc<=0x32e6 or 0x31fd<=pc<=0x320e or 0x3300<=pc<=0x3342: owner=0
            else: raise AssertionError(f"unexpected boundary {pc:04x}")
            run(mem,cpu,mpr,owner)
        else: raise AssertionError("bank swap did not reach nested mapper")
        assert list(mpr[3:7])==list(range(0x68,0x6c)), list(mpr)
        assert mem[0x3b7e:0x3b86]==bytes((index,index+1,index+2,index+3,0x68,0x69,0x6a,0x6b)), mem[0x3b7e:0x3b86].hex()
        assert mem[0x307a]==index and mem[0x202e:0x2032]==bytes((0,0x60,0,0x60))
        assert mem[0x2100|((cpu.sp+1)&255)]==0x55 and mem[0x2100|((cpu.sp+2)&255)]==0x36
    # Exercise ADC carry, sign, and wrap with the original mapper bytes.
    # These are scalar instruction inputs, not claims about reachable banks.
    for offset in (0x00,0x54,0x6b,0x7f,0xeb,0xf0,0xff):
        mem=setup(0x70,0x401d); mpr=mapping()
        for j in range(4): mpr[3+j]=0x70+j
        sp=0xde
        stack(mem,sp,[(0,0x3652),(2,0x3141),(6,0x3117),(8,0x4f64),
            (10,0x4a38),(12,0x42bc),(14,0x429c),(16,0x2468),(18,0x401d)])
        mem[0x2100|((sp+5)&255)]=0x80
        mem[0x3008]=offset
        cpu=cpu_model.CPU(0x3583,0x55,0x12,0x34,0x01,sp)
        for _ in range(32):
            if cpu.pc==0x354e: break
            run(mem,cpu,mpr,61)
        else: raise AssertionError("mapper did not return to $354E")
        first=(0x14+offset)&255
        assert list(mpr[3:7])==[(first+j)&255 for j in range(4)]
        assert mem[0x3b82:0x3b86]==bytes(mpr[3:7])
    # Each entry validates the entire source and its live caller chain before
    # mutating state. Corrupt source, mapping, saved-bank and outer frames.
    for pc,owner in ((0x3625,60),(0x3583,61)):
      for fault in ("code","operand","call","bank","frame","outer","saved"):
        mem=setup(0x70,0x401d); mpr=mapping(); sp=0xe0
        if pc==0x3583:
            # At the mapper entry, $3650 has saved the raw $3652 JSR word.
            sp=0xde
            stack(mem,sp,[(0,0x3652),(2,0x3141),(6,0x3117),(8,0x4f64),
                (10,0x4a38),(12,0x42bc),(14,0x429c),(16,0x2468),(18,0x401d)])
            mem[0x2100|((sp+5)&255)]=0x80
            for j in range(4): mpr[3+j]=0x70+j
        if fault=="code": mem[pc]^=1
        elif fault=="operand": mem[pc+2]^=1
        elif fault=="call": mem[0x3655 if pc==0x3583 else 0x3652]^=1
        elif fault=="bank": mpr[2]^=1
        elif fault=="frame": mem[0x2100|((sp+1)&255)]^=1
        elif fault=="outer": mem[0x2100|((sp+(19 if pc==0x3583 else 17))&255)]^=1
        else: mem[0x2100|((sp+(5 if pc==0x3583 else 3))&255)]^=1
        cpu=cpu_model.CPU(pc,0x55,0x12,0x34,0x01,sp)
        before=mem.copy(); state=cpu_model.state(cpu); old_mpr=list(mpr); n=C.c_uint(999)
        ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),C.byref(cpu),C.byref(n),mpr,owner)
        assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old_mpr and n.value==999, (hex(pc),fault)
    print(f"{edition}: {count} $3625/$329B/$3583 instruction, mapping and stack comparisons; mutation guards passed")

def verify_signal_dispatch(dll, track, edition):
    """Compare the two $46B8 paths using the authenticated bank-$80 code.

    The stream byte and outer frame are controlled instruction-test inputs.
    The two external calls are checked at their actual JSR boundaries.
    """
    jp=edition=="jp"
    start=((224 if jp else 225)+0x3e7)*2048
    image=bytearray(65536)
    image[0x4000:0x6000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(start,start+8192))
    palette=0x5e7d if jp else 0x5e4d
    code=bytes.fromhex("c8 b1 1c d0 07 a9 13 20 b7 3a 80 03 20")
    code+=palette.to_bytes(2,"little")+bytes.fromhex("4c f5 40")
    assert image[0x46b8:0x46ca]==code
    assert image[0x42f6]==(0x57 if jp else 0x27)
    comparisons=0
    def setup(value):
        mem=image.copy()
        stack(mem,0xe0,[(0,0x42bc),(2,0x429c),(4,0x2468),(6,0x401d)])
        mem[0x201c:0x201e]=bytes.fromhex("00 22")
        mem[0x2201]=value
        return mem
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
    for value,target in ((0,0x3ab7),(1,palette),(0x80,palette),(0xff,palette)):
        mem=setup(value); mpr=mapping()
        cpu=cpu_model.CPU(0x46b8,0x6a,0x6a,0,0,0xe0)
        for _ in range(10):
            if cpu.pc==target: break
            compare_tail(dll,mem,cpu,mpr,66); comparisons+=1
        else: raise AssertionError(f"signal call not reached: {cpu.pc:04x}")
        raw=mem[0x2100|((cpu.sp+1)&255)] | (mem[0x2100|((cpu.sp+2)&255)]<<8)
        assert raw==(0x46c1 if not value else 0x46c6)
        assert cpu.sp==0xde
        # The external owner is tested separately. Resume at the authentic
        # return address, preserving its caller's stack and live registers.
        cpu.sp=(cpu.sp+2)&255; cpu.pc=raw+1
        if not value:
            compare_tail(dll,mem,cpu,mpr,66); comparisons+=1
            assert cpu.pc==0x46c7
        compare_tail(dll,mem,cpu,mpr,66); comparisons+=1
        assert cpu.pc==0x40f5
    for problem in ("code","region","frame","outer","bank"):
        mem=setup(0); mpr=mapping()
        cpu=cpu_model.CPU(0x46b8,0x6a,0x6a,0,0,0xe0)
        if problem=="code": mem[0x46bc]^=1
        elif problem=="region": mem[0x42f6]^=1
        elif problem=="frame": mem[0x21e1]^=1
        elif problem=="outer": mem[0x21e7]^=1
        else: mpr[3]^=1
        before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
        ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),
            C.byref(cpu),C.byref(n),mpr,66)
        assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999, problem
    print(f"{edition}: {comparisons} $46B8 dispatch comparisons and guard rejection passed")


def verify_direct_pad(dll, track, edition):
    """Compare the indirect-call wait loop against original bank-$81 bytes.

    The wait and joy services are separate owners. Their return frames are
    checked here, then their returns are supplied at the service boundary.
    """
    jp=edition=="jp"
    start=((224 if jp else 225)+0x3e7)*2048+8192
    image=bytearray(65536)
    image[0x6000:0x8000]=bytes(track[(a//2048)*2352+16+a%2048]
        for a in range(start,start+8192))
    entry=0x7554 if jp else 0x7552
    wait=entry-9
    assert image[entry:entry+11]==bytes.fromhex("44 f5 20 63 e0 ad 2d 22 f0 f6 60")
    assert image[0x6e3f]==(0x4b if jp else 0x49)
    def setup():
        mem=image.copy()
        stack(mem,0xe0,[(0,0x432a),(2,0x9169),(4,0x42bc),(6,0x429c),
                         (8,0x8060),(10,0x401d)])
        return mem
    def mapping():
        return (C.c_uint8*8)(0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0)
    def service_return(mem,cpu,raw):
        lo=mem[0x2100|((cpu.sp+1)&255)]
        hi=mem[0x2100|((cpu.sp+2)&255)]
        assert lo|(hi<<8)==raw
        cpu.sp=(cpu.sp+2)&255
        cpu.pc=(raw+1)&65535
    count=0
    for value in (0,1,0x80,0xff):
        mem=setup(); mpr=mapping()
        cpu=cpu_model.CPU(entry,0x2a,0x54,2,0,0xe0)
        mem[0x222d]=value
        compare_tail(dll,mem,cpu,mpr,67); count+=1
        assert cpu.pc==wait
        service_return(mem,cpu,entry+1)
        compare_tail(dll,mem,cpu,mpr,67); count+=1
        assert cpu.pc==0xe063
        service_return(mem,cpu,entry+4)
        compare_tail(dll,mem,cpu,mpr,67); count+=1
        compare_tail(dll,mem,cpu,mpr,67); count+=1
        if value==0:
            assert cpu.pc==entry
        else:
            assert cpu.pc==entry+10
            compare_tail(dll,mem,cpu,mpr,67); count+=1
            assert cpu.pc==0x432b and cpu.sp==0xe2
    for problem in ("code","region","frame","outer","bank","flags"):
        mem=setup(); mpr=mapping()
        cpu=cpu_model.CPU(entry,0x2a,0x54,2,0,0xe0)
        if problem=="code": mem[entry+1]^=1
        elif problem=="region": mem[0x6e3f]^=1
        elif problem=="frame": mem[0x21e1]^=1
        elif problem=="outer": mem[0x21e5]^=1
        elif problem=="bank": mpr[4]^=1
        else: cpu.p|=0x20
        before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
        ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),
            C.byref(cpu),C.byref(n),mpr,67)
        assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999, problem
    for fault in ("return","crossed","caller","outer","bank","code"):
        mem=setup(); mpr=mapping()
        stack(mem,0xe0,[(0,entry+4),(2,0x432a),(4,0x9169),
                         (6,0x42bc),(8,0x429c),(10,0x8060),(12,0x401d)])
        cpu=cpu_model.CPU(entry,0,0,0,0,0xe0)
        if fault=="return": mem[0x21e1]^=1
        elif fault=="crossed":
            wrong=0x7556 if jp else 0x7558
            mem[0x21e1:0x21e3]=wrong.to_bytes(2,"little")
        elif fault=="caller": mem[0x21e3]^=1
        elif fault=="outer": mem[0x21e7]^=1
        elif fault=="bank": mpr[4]^=1
        else: mem[entry+1]^=1
        # The return word passed to the owner must match the candidate too.
        cpu.pc=0x7554 if jp else 0x7552
        before=mem.copy(); state=cpu_model.state(cpu); old=list(mpr); n=C.c_uint(999)
        ok=dll.stage_run_tail((C.c_uint8*65536).from_buffer(mem),
            C.byref(cpu),C.byref(n),mpr,68)
        assert not ok and mem==before and cpu_model.state(cpu)==state and list(mpr)==old and n.value==999, fault
    print(f"{edition}: {count} direct pad comparisons and guard rejection passed")


def main():
    root=Path(__file__).resolve().parents[2]
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--track",type=Path,required=True)
    p.add_argument("--edition",choices=cpu_model.TRACK_MD5,required=True)
    p.add_argument("--source",type=Path,default=root/"src/theron/theron_v1_native_boot_pointer.c")
    p.add_argument("--include",type=Path,default=root/"include")
    p.add_argument("--cc",default=os.environ.get("CC","cc"))
    p.add_argument("--build-root",type=Path)
    p.add_argument("--ad-source",type=Path,
        default=root/"src/theron/theron_v1_syscard_ad_read.c")
    p.add_argument("--loaded-source",type=Path,
        default=root/"src/theron/theron_v1_native_loaded_entry.c")
    p.add_argument("--pause-source",type=Path,
        default=root/"src/theron/theron_v1_syscard_cdda_pause_prefix.c")
    p.add_argument("--joy-source",type=Path,
        default=root/"src/theron/theron_v1_native_joy_call.c")
    a=p.parse_args()
    if a.track.stat().st_size != cpu_model.TRACK_SIZE[a.edition]:
        p.error("Track 02 size does not match the pinned original edition")
    track=a.track.read_bytes()
    if hashlib.md5(track).hexdigest()!=cpu_model.TRACK_MD5[a.edition]:
        p.error("Track 02 does not match the pinned original edition")
    with tempfile.TemporaryDirectory(prefix="theron-stage-",dir=a.build_root or Path.cwd()) as work:
        dll=compile_stage(a.source,a.loaded_source,a.ad_source,a.pause_source,a.joy_source,a.include,a.cc,work)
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
        verify_record_dispatch(dll,track,a.edition)
        verify_record_transfer(dll,track,a.edition)
        verify_record_restore(dll,track,a.edition)
        verify_record_transfer_return(dll,track,a.edition)
        verify_record_reader(dll,track,a.edition)
        verify_record_builders(dll,track,a.edition)
        verify_45b1_resume(dll,track,a.edition)
        verify_panel_scan(dll,track,a.edition)
        verify_panel_render_prefix(dll,track,a.edition)
        verify_panel_scale(dll,track,a.edition)
        verify_panel_vdc(dll,track,a.edition)
        verify_signal_dispatch(dll,track,a.edition)
        verify_direct_pad(dll,track,a.edition)
        verify_pad_far_frames(dll,track,a.edition)
        verify_slot_dispatch(dll,track,a.edition)
        verify_alternate_record_frames(dll,track,a.edition)
        verify_stage_call_pointer(dll,track,a.edition)
        verify_saved_slot_pointer(dll,track,a.edition)
        verify_slot_services(dll,track,a.edition)
        verify_panel_poll_pointer(dll,track,a.edition)
        verify_panel_directory_callers(dll,track,a.edition)
        verify_panel_write(dll,track,a.edition)
        verify_panel_nonempty(dll,track,a.edition)
        verify_bank_swap(dll,track,a.edition)
        verify_mapped_record_transfer(dll,track,a.edition)
        verify_live_mapped_caller(dll,track,a.edition)
        verify_decode_frame_layouts(dll,a.edition)
        verify_live_vdc_transfer(dll,track,a.edition)
        verify_live_stage_remap(dll,track,a.edition)
        verify_choice_output(dll,track,a.edition)
        verify_world_toggle(dll,track,a.edition)
if __name__=="__main__":
    main()
