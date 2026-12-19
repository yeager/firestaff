#!/usr/bin/env python3
"""Compare bounded direction-caller, pending-input and queue instructions with Track 02.

The physical bus contains original track bytes. CPU, RAM and caller frames
are controlled instruction vectors, not captured gameplay. Device clocks
are stubbed; master ticks are checked against instruction cycle counts.
"""
import argparse
import ctypes as C
import os
import shlex
import subprocess
import tempfile
import hashlib
from pathlib import Path
import sys
sys.dont_write_bytecode=True
import verify_huc6280_stage as stage

U8=C.c_uint8

def configure(path):
    global lib
    lib=C.CDLL(str(path))
    U8=C.c_uint8
    P=C.POINTER
    lib.init_test.argtypes=[P(U8),P(U8),P(U8),C.c_int]
    lib.init_test.restype=C.c_int
    lib.step_test.restype=lib.pending_test.restype=lib.queue_test.restype=lib.render_test.restype=lib.divide_test.restype=C.c_int
    lib.cpu_test.restype=P(stage.cpu_model.CPU)
    lib.mpr_test.restype=P(U8)
    lib.ticks_test.restype=C.c_uint64

def reference(mem,c,mpr):
    pc=c.pc; op=mem[pc]
    if op==0x25:  # AND direct page
        c.a &= mem[0x2000|mem[(pc+1)&65535]]
        stage.cpu_model.nz(c,c.a); c.pc=(pc+2)&65535
        return 4
    if op==0x2a:  # ROL A
        carry=c.p&1
        c.p=(c.p&~1)|(c.a>>7); c.a=((c.a<<1)|carry)&255
        stage.cpu_model.nz(c,c.a); c.pc=(pc+1)&65535
        return 2
    if op==0xb9:  # LDA absolute,Y
        addr=mem[(pc+1)&65535]|(mem[(pc+2)&65535]<<8)
        c.a=mem[(addr+c.y)&65535]; stage.cpu_model.nz(c,c.a)
        c.pc=(pc+3)&65535
        return 5
    if op==0xec:
        addr=mem[(pc+1)&65535]|(mem[(pc+2)&65535]<<8)
        v=mem[addr]; c.p=(c.p&~1)|int(c.x>=v)
        stage.cpu_model.nz(c,(c.x-v)&255); c.pc=(pc+3)&65535
        return 5
    if op in (0x43,0x53):
        mask=mem[(pc+1)&65535]
        assert mask and not mask&(mask-1)
        page=mask.bit_length()-1
        if op==0x43: c.a=mpr[page]
        else: mpr[page]=c.a
        c.pc=(pc+2)&65535
        return 4 if op==0x43 else 5
    if op in (0x08,0x28):
        if op==0x08:
            mem[0x2100|c.sp]=c.p|0x10; c.sp=(c.sp-1)&255
        else:
            c.sp=(c.sp+1)&255; c.p=mem[0x2100|c.sp]
        c.pc=(pc+1)&65535
        return 3 if op==0x08 else 4
    if op in (0x4a,0x6a):
        carry=c.p&1
        c.p=(c.p&~1)|(c.a&1)
        c.a=(c.a>>1)|((carry<<7) if op==0x6a else 0)
        stage.cpu_model.nz(c,c.a); c.pc=(pc+1)&65535
        return 2
    if op in (0x10,0x30):
        rel=mem[(pc+1)&65535]; take=bool(c.p&128)==(op==0x30)
        c.pc=(pc+2+((rel if rel<128 else rel-256) if take else 0))&65535
        return 4 if take else 2
    return stage.step_ref(mem,c)

def check(track,edition):
    jp=edition=="jp"
    assert hashlib.md5(track).hexdigest()==stage.cpu_model.TRACK_MD5[edition]
    base=0x81800 if jp else 0x82000
    original=bytes(track[(i//2048)*2352+16+i%2048]
                   for i in range(base,base+32*8192))
    assert original[(0x4720 if jp else 0x4726)&8191:][:2]==bytes.fromhex("80 06")
    assert original[5*8192+0xc4d:][:3]==bytes.fromhex("ad 06 2e" if jp else "ad 07 2e")
    count=0; outcomes={}
    # Vary input, cached direction, timer, and pending state. All code and
    # mapping changes are executed from the authenticated original bytes.
    scenarios=[
      (0,0,0,0,0,0,0),(0x12,0,0,0,0,0,0),
      (1,1,0,0,0,0,0),(1,0,0,0,1,0,0),(1,0,0,1,0,0,0),
      (1,0,0,0,0,1,0),(1,0,0,0,0,0,1),
      (0xff,0xff,0,0,0,1,1),(0x80,0,0,0,0,0,0),
    ] + [(1,0,0,0,cb,0,0) for cb in (0,1,2,4,8,4,8)] + [
        (1,0,0,0,cb,0,0) for dividend in range(36) for cb in (4,8)
    ]
    for scenario,(inp,last,timer,shadowval,cb,pa,pb) in enumerate(scenarios):
        ram=bytearray(8192); cd=bytearray(original); backup=bytearray(2048)
        cr=(U8*8192).from_buffer(ram); cc=(U8*len(cd)).from_buffer(cd)
        cbk=(U8*2048).from_buffer(backup)
        ram[0]=0x68; ram[0x1f1]=0x1f if jp else 0x25; ram[0x1f2]=0x47
        ram[0x8b8]=inp; ram[0x91d]=last; ram[0x90c]=timer
        sh=0 if jp else 1
        ram[0xe06+sh]=shadowval
        # A damaged popped return frame cannot transfer caller ownership.
        ram[0x1f1]^=1
        assert not lib.init_test(cr,cc,cbk,int(jp))
        ram[0x1f1]^=1
        assert lib.init_test(cr,cc,cbk,int(jp))
        if scenario==0:
            # Mutating the first caller instruction fails before any write or
            # clock advance. Reinitialize after this deliberate fault.
            pos=(0x4720 if jp else 0x4726)&8191
            cd[pos]^=1
            state=cpu_state(); oldram=bytes(ram); oldcd=bytes(cd)
            assert lib.step_test()==-1 and cpu_state()==state
            assert not lib.ticks_test() and bytes(ram)==oldram and bytes(cd)==oldcd
            cd[pos]^=1
            assert lib.init_test(cr,cc,cbk,int(jp))
        mpr=[0xff,0xf8,0x68,0x6b,0x69,0x6a,0x6b,0]
        ref=stage.cpu_model.CPU(0x4720 if jp else 0x4726,0,0,0,4,0xf2)
        pending=False; queue=False; render=False
        def logical():
            mem=bytearray(65536)
            for page,bank in enumerate(mpr):
                a=page*8192
                if 0x68<=bank<=0x87: mem[a:a+8192]=cd[(bank-0x68)*8192:(bank-0x67)*8192]
                elif 0xf8<=bank<=0xfb: mem[a:a+8192]=ram
                else: pass  # Unmapped pages are never accessed by these bounded paths.
            return mem
        for _ in range(700):
            before=logical(); mem=before.copy(); old_mpr=mpr.copy()
            old_pc=ref.pc; old_ticks=lib.ticks_test()
            result=lib.step_test()
            if result in (3,4,5,6,7,8):
                assert cpu_state()==stage.cpu_model.state(ref)
                assert list(lib.mpr_test()[:8])==mpr and lib.ticks_test()==old_ticks
                outcomes[result]=outcomes.get(result,0)+1
                if result==3:
                    assert ref.pc==0xcc4d, (hex(ref.pc),old_pc,edition,inp)
                    # Reject changed source, mapping, and return frame before
                    # accepting the pending-input continuation.
                    pos=5*8192+0xc4d
                    cd[pos]^=1; assert not lib.pending_test(); cd[pos]^=1
                    ram[0x1f1]^=1; assert not lib.pending_test(); ram[0x1f1]^=1
                    mp=lib.mpr_test(); mp[6]^=1
                    assert not lib.pending_test(); mp[6]^=1
                    assert lib.pending_test() and not lib.pending_test()
                    pending=True
                    if scenario==3:
                        # An operand changed after admission is also rejected
                        # before the first pending instruction commits.
                        pos=5*8192+0xc4e
                        cd[pos]^=1
                        state=cpu_state(); oldram=bytes(ram); oldcd=bytes(cd)
                        assert lib.step_test()==-1 and cpu_state()==state
                        assert lib.ticks_test()==old_ticks
                        assert bytes(ram)==oldram and bytes(cd)==oldcd
                        cd[pos]^=1
                        break
                    sh=0 if jp else 1
                    # Apply controlled pending-state inputs to both test runs.
                    for addr,val in ((0xe06+sh,pa),(0xe07+sh,pb),(0xcb,cb),
                                     (0xe02+sh,shadowval),(0xe04+sh,timer),
                                     (0x922,0x10),(0x923,0x20)):
                        ram[addr]=val
                    continue
                if result==5:
                    assert pending and ref.pc==0xcc80
                    pos=5*8192+0xc80
                    cd[pos]^=1; assert not lib.queue_test(); cd[pos]^=1
                    ram[0x1f1]^=1; assert not lib.queue_test(); ram[0x1f1]^=1
                    assert lib.queue_test() and not lib.queue_test()
                    queue=True
                    ram[0x909]=scenario&1 if scenario<9 else 1
                    ram[0x908]=1 if scenario<9 else 2
                    ram[0xcd]=(0x20 if scenario==9 else
                               int(scenario!=4 and scenario<9))
                    continue
                if result in (6,7):
                    assert queue and ref.pc==(0xcc8c if result==6 else 0xcc9e)
                    if scenario>=9:
                        # Controlled selector/coordinate vectors, not captured
                        # gameplay. Cover both in-range and rejected selectors.
                        ram[0xcb]=scenarios[scenario][4]
                        ram[0xc7]=((scenario-16)//2)*4 if scenario>=16 else (
                            0x90 if scenario==15 else (0x8c if scenario==13 else 0x10))
                        ram[0xc9]=0x20 if scenario==14 else 0x12
                        ram[0x911]=0x6a
                    pos=5*8192+0xc8c
                    cd[pos]^=1; assert not lib.render_test(); cd[pos]^=1
                    ram[0x1f1]^=1; assert not lib.render_test(); ram[0x1f1]^=1
                    assert lib.render_test() and not lib.render_test()
                    render=True
                    continue
                if result==8:
                    assert render and ref.pc==(0x5a74 if jp else 0x5a76)
                    assert ref.a==9 and ref.x<36 and ref.y==0 and ref.sp==0xec
                    pos=(0x5a74 if jp else 0x5a76)&8191
                    cd[pos]^=1; assert not lib.divide_test(); cd[pos]^=1
                    ram[0x1ed]^=1; assert not lib.divide_test(); ram[0x1ed]^=1
                    assert lib.divide_test() and not lib.divide_test()
                    continue
                assert result==4 and ref.pc==(0x477d if jp else 0x4783)
                break
            assert result==0, f"{edition} unexpected result={result} pc={old_pc:04x}"
            cycles=reference(mem,ref,mpr)
            # Apply stores in the old mapping. A TAM only changes mapping.
            for page,bank in enumerate(old_mpr):
                lo=page*8192; hi=lo+8192
                if mem[lo:hi]==before[lo:hi]: continue
                if 0xf8<=bank<=0xfb: ram[:]=mem[lo:hi]
                elif 0x68<=bank<=0x87:
                    start=(bank-0x68)*8192
                    cd[start:start+8192]=mem[lo:hi]
                else: raise AssertionError("unexpected write")
            assert cpu_state()==stage.cpu_model.state(ref), (
                f"{edition} pc={old_pc:04x} cpu={cpu_state()} ref={stage.cpu_model.state(ref)}")
            assert list(lib.mpr_test()[:8])==mpr, (hex(old_pc),list(lib.mpr_test()[:8]),mpr)
            assert lib.ticks_test()-old_ticks==cycles*3, (hex(old_pc),cycles,lib.ticks_test()-old_ticks)
            assert bytes(cr)==ram and bytes(cc)==cd, f"memory mismatch at {old_pc:04x}"
            count+=1
        else: raise AssertionError("instruction budget exceeded")
    assert {3,4,5,6,7,8}<=set(outcomes) and outcomes[8]>=74, outcomes
    print(f"{edition}: {count} caller/queue/render/divide instruction comparisons; boundaries {outcomes}")

def cpu_state():
    return stage.cpu_model.state(lib.cpu_test().contents)


# Only the device clock is stubbed. The native direction and mapped bus
# sources are compiled unchanged against the project's own headers.
SHIM = r"""
#include "theron_v1_native_game_direction.h"
#include "theron_v1_scene_direction_zero.h"
#include <string.h>
static TheronV1SceneColdHost host;
static TheronV1NativeGameDirection owner;
static TheronV1HostLineClock line;
static TheronV1AdpcmSchedule audio;
static TheronV1HostAudioClockBridge bridge;
static uint64_t ticks;
/* Device clock is deliberately isolated from this instruction comparison. */
bool theron_v1_host_line_clock_can_advance(const TheronV1HostLineClock *p,uint64_t t,uint64_t b)
{ (void)p;(void)t;(void)b;return true; }
TheronV1AdpcmAdvanceResult theron_v1_adpcm_schedule_advance(TheronV1AdpcmSchedule *p,uint64_t t)
{ (void)p;(void)t;return THERON_V1_ADPCM_ADVANCE_OK; }
TheronV1HostAudioClockResult theron_v1_host_audio_clock_advance(
    TheronV1HostAudioClockBridge *p,uint64_t t,uint64_t b,uint64_t *used)
{ (void)p;(void)b;*used=t;ticks+=t;return THERON_V1_CLOCK_BRIDGE_ADVANCED; }
bool theron_v1_scene_direction_zero_read(const uint8_t *t,size_t n,const char *m,
    TheronV1SceneDirectionZeroSource *s)
{ (void)t;(void)n;(void)m;(void)s;return false; }
int init_test(uint8_t *ram,uint8_t *cd,uint8_t *backup,int jp)
{
    memset(&host,0,sizeof host); memset(&owner,0,sizeof owner); ticks=0;
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x69,0x6a,0x6b,0};
    if (!theron_v1_scene_cold_bus_bind(&host.bus,&storage,mpr,false)) return 0;
    host.bound=true;
    host.cpu=(TheronV1ColdCpu){jp?0x4720:0x4726,0,0,0,4,0xf2};
    bridge=(TheronV1HostAudioClockBridge){.line=&line,.audio=&audio};
    owner=(TheronV1NativeGameDirection){.host=&host,.audio=&bridge,
      .speed=THERON_CPU_CLOCK_HIGH,.mpr0=0xff,.mpr1=0xf8,.mpr2=0x68,.mpr6=0x6b,
      .entry_sp=0xf0,.jp=jp,.active=true,.boundary=true};
    return theron_v1_native_game_direction_continue_caller(&owner);
}
int step_test(void) { return theron_v1_native_game_direction_step(&owner,10000); }
int pending_test(void) { return theron_v1_native_game_direction_continue_pending(&owner); }
int queue_test(void) { return theron_v1_native_game_direction_continue_queue(&owner); }
int render_test(void) { return theron_v1_native_game_direction_continue_render(&owner); }
int divide_test(void) { return theron_v1_native_game_direction_continue_divide(&owner); }
TheronV1ColdCpu *cpu_test(void) { return &host.cpu; }
uint8_t *mpr_test(void) { return host.bus.mpr; }
uint64_t ticks_test(void) { return ticks; }
"""

def main():
    root=Path(__file__).resolve().parents[2]
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--track",type=Path,required=True)
    p.add_argument("--edition",choices=stage.cpu_model.TRACK_MD5,required=True)
    p.add_argument("--source",type=Path,default=root/"src/theron/theron_v1_native_game_direction.c")
    p.add_argument("--bus-source",type=Path,default=root/"src/theron/theron_v1_scene_cold_mapped_bus.c")
    p.add_argument("--include",type=Path,default=root/"include")
    p.add_argument("--cc",default=os.environ.get("CC","cc"))
    p.add_argument("--build-root",type=Path)
    a=p.parse_args()
    track=a.track.read_bytes()
    if len(track)!=stage.cpu_model.TRACK_SIZE[a.edition] or hashlib.md5(track).hexdigest()!=stage.cpu_model.TRACK_MD5[a.edition]:
        p.error("Track 02 does not match the pinned original edition")
    if sys.platform=="darwin": flags,ext=["-dynamiclib"],".dylib"
    elif sys.platform.startswith("linux"): flags,ext=["-shared","-fPIC","-Wl,-z,defs"],".so"
    else: p.error("supported compiler platforms are Linux and macOS")
    with tempfile.TemporaryDirectory(prefix="theron-direction-",dir=a.build_root) as tmp:
        tmp=Path(tmp); shim=tmp/"shim.c"; shim.write_text(SHIM)
        lib=tmp/("direction"+ext)
        cmd=shlex.split(a.cc)+["-std=c11","-O1","-I",str(a.include.resolve()),
            str(shim),str(a.source.resolve()),str(a.bus_source.resolve()),*flags,"-o",str(lib)]
        subprocess.run(cmd,check=True)
        configure(lib)
        check(track,a.edition)

if __name__=="__main__":
    main()
