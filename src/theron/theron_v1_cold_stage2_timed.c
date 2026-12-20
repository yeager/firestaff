#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_native_save_manager.h"
#include "theron_v1_cold_stage2_timed.h"
#include "theron_v1_cold_stage2_entry.h"
#include "theron_v1_cold_startup_colors.h"
#include "theron_v1_cold_startup_call.h"
#include "theron_v1_syscard_vblank_wait.h"
#include "theron_v1_syscard_cd_select.h"
#include "theron_v1_syscard_cd_handshake.h"
#include "theron_v1_syscard_cd_input.h"
#include "theron_v1_syscard_cd_finish.h"
#include "theron_v1_syscard_cd_recovery.h"
#include "theron_v1_syscard_cd_init.h"
#include "theron_v1_cold_stage2_cd_return.h"
#include "theron_v1_syscard_cd_exec.h"
#include "theron_v1_syscard_cd_command.h"
#include "theron_v1_syscard_cd_read_prefix.h"
#include "theron_v1_syscard_cd_hw_prefix.h"

static bool current(const TheronV1ColdStage2Timed *t)
{
    return t && t->bound && t->host && t->host->bound && t->host->bus.bound &&
        t->audio && t->audio->line && t->audio->audio;
}
static TheronV1ColdStage2TimedResult preflight(TheronV1ColdStage2Timed *t,
    uint64_t ticks,uint64_t budget)
{
    if (!theron_v1_host_line_clock_can_advance(t->audio->line,ticks,budget))
        return THERON_STAGE2_TIMED_BLOCKED;
    TheronV1AdpcmSchedule probe=*t->audio->audio;
    switch (theron_v1_adpcm_schedule_advance(&probe,ticks)) {
    case THERON_V1_ADPCM_ADVANCE_OK: return THERON_STAGE2_TIMED_READY;
    case THERON_V1_ADPCM_ADVANCE_QUEUE_FULL: return THERON_STAGE2_TIMED_BACKPRESSURE;
    case THERON_V1_ADPCM_ADVANCE_OVERFLOW: return THERON_STAGE2_TIMED_OVERFLOW;
    default: return THERON_STAGE2_TIMED_INVALID;
    }
}
static TheronV1ColdStage2TimedResult advance(TheronV1ColdStage2Timed *t,uint64_t budget)
{
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        t->audio,t->pending_master,budget,&used);
    if (used>t->pending_master) goto fault;
    t->pending_master-=used;
    if (r==THERON_V1_CLOCK_BRIDGE_ADVANCED) return THERON_STAGE2_TIMED_READY;
    if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_STAGE2_TIMED_FRAME;
fault:
    t->faulted=true;
    return THERON_STAGE2_TIMED_FAILED;
}
/* The cold host stops at these game instructions. Continue only the
 * source-checked common return and the direct $4512 call. The other
 * branches remain explicit handoffs. */
static TheronV1ColdHostResult startup_boundary_step(TheronV1SceneColdHost *h,
    unsigned *cycles)
{
    TheronV1SceneColdMappedBus *b=&h->bus;
    TheronV1ColdCpu c=h->cpu;
    static const uint8_t call[]={0x20,0x12,0x45,0x10,0x15};
    static const uint8_t common[]={0x20,0x79,0x41,0x60};
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4125u+i),&v) || v!=call[i])
            return THERON_COLD_HOST_INVALID;
    for (unsigned i=0;i<sizeof common;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x413fu+i),&v) || v!=common[i])
            return THERON_COLD_HOST_INVALID;
    if (!theron_v1_scene_cold_bus_read(b,0x41ab,&v) || v!=0x60)
        return THERON_COLD_HOST_INVALID;
    unsigned n;
    if (c.pc==0x4125) {
        uint16_t hi_addr=(uint16_t)(0x2100u|c.sp);
        uint16_t lo_addr=(uint16_t)(0x2100u|(uint8_t)(c.sp-1u));
        if (!theron_v1_scene_cold_bus_write(b,hi_addr,0x41) ||
            !theron_v1_scene_cold_bus_write(b,lo_addr,0x27)) return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=0x4512; n=7;
    } else if (c.pc==0x4128) {
        bool take=!(c.p&0x80u);
        c.pc=take ? 0x413f : 0x412a; n=take ? 4 : 2;
    } else if (c.pc==0x41ab || c.pc==0x4142) {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            (c.pc==0x41ab ? (lo!=0x41 || hi!=0x41) : (lo!=0x4f || hi!=0x40)))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7;
    } else return THERON_COLD_HOST_INVALID;
    h->cpu=c; *cycles=n; return THERON_COLD_HOST_STEP;
}
/* $476F saves A/X/Y, delays for three 256x256 iterations and restores
 * the registers. Each instruction remains an IRQ sampling boundary. */
static void startup_nz(TheronV1ColdCpu *c,uint8_t v);
static bool startup_format_delay_pc(uint16_t pc)
{
    switch (pc) {
    case 0x476f: case 0x4770: case 0x4771: case 0x4772: case 0x4774:
    case 0x4775: case 0x4776: case 0x4777: case 0x4779: case 0x477a:
    case 0x477c: case 0x477d: case 0x477f: case 0x4780: case 0x4781: case 0x4782:
        return true;
    default: return false;
    }
}
static TheronV1ColdHostResult startup_format_delay_step(TheronV1SceneColdHost *h,
    unsigned *cycles)
{
    static const uint8_t code[]={0x48,0xda,0x5a,0xa9,0x03,0x82,0xc2,
        0x88,0xd0,0xfd,0xca,0xd0,0xf9,0x3a,0xd0,0xf5,0x7a,0xfa,0x68,0x60};
    TheronV1SceneColdMappedBus *b=&h->bus;
    TheronV1ColdCpu c=h->cpu;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x476fu+i),&v) || v!=code[i])
            return THERON_COLD_HOST_INVALID;
    unsigned n=0;
    switch (c.pc) {
    case 0x476f: case 0x4770: case 0x4771:
        v=c.pc==0x476f ? c.a : c.pc==0x4770 ? c.x : c.y;
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),v))
            return THERON_COLD_HOST_INVALID;
        --c.sp; ++c.pc; n=3; break;
    case 0x4772: c.a=3; startup_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4774: c.x=0; ++c.pc; n=2; break; /* CLX */
    case 0x4775: c.y=0; ++c.pc; n=2; break; /* CLY */
    case 0x4776: --c.y; startup_nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4779: --c.x; startup_nz(&c,c.x); ++c.pc; n=2; break;
    case 0x477c: --c.a; startup_nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4777: case 0x477a: case 0x477d: {
        bool take=!(c.p&2u);
        uint16_t target=c.pc==0x4777 ? 0x4776 : c.pc==0x477a ? 0x4775 : 0x4774;
        c.pc=take ? target : (uint16_t)(c.pc+2u); n=take ? 4 : 2; break;
    }
    case 0x477f: case 0x4780: case 0x4781: {
        ++c.sp;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c.sp),&v))
            return THERON_COLD_HOST_INVALID;
        if (c.pc==0x477f) c.y=v; else if (c.pc==0x4780) c.x=v; else c.a=v;
        startup_nz(&c,v); ++c.pc; n=4; break;
    }
    case 0x4782:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    default: return THERON_COLD_HOST_INVALID;
    }
    h->cpu=c; *cycles=n; return THERON_COLD_HOST_STEP;
}
/* Execute the source-backed first negative-branch call. The next display
 * routine and the destructive BM_FORMAT service remain explicit boundaries. */
static bool startup_negative_pc(uint16_t pc)
{
    switch (pc) {
    case 0x45cb: case 0x45c7: case 0x45c8:
    case 0x4619:
    case 0x461a:
    case 0x461b:
    case 0x461c:
    case 0x461e:
    case 0x4620:
    case 0x4622:
    case 0x4624:
    case 0x4626:
    case 0x4629:
    case 0x462a:
    case 0x462c:
    case 0x462f:
    case 0x4630:
    case 0x4632:
    case 0x4635:
    case 0x4636:
    case 0x4638:
    case 0x463b:
    case 0x465c:
    case 0x465e:
    case 0x4661:
    case 0x4663:
    case 0x4666:
    case 0x4668:
    case 0x466b:
    case 0x466d:
    case 0x4670:
    case 0x479d:
    case 0x47a0:
    case 0x47a2:
    case 0x47a5:
    case 0x47a7:
    case 0x47aa:
    case 0x47ac:
    case 0x47af:
    case 0x47b1:
    case 0x47b4:
    case 0x47b7:
    case 0x47ba:
    case 0x47bd:
    case 0x47c0:
    case 0x47c1:
    case 0x47c3:
    case 0x47c6:
    case 0x47c9:
    case 0x487a: case 0x487d: case 0x487f: case 0x4880: case 0x4862: case 0x485c:
    case 0x4831: case 0x4832: case 0x4836:
    case 0x483c: case 0x482e: case 0x4830: case 0x4834: case 0x47e4:
    case 0x47dc: case 0x47df: case 0x47e1:
    case 0x4844: case 0x4846: case 0x4848: case 0x484a: case 0x484c:
    case 0x484e: case 0x4857: case 0x4858:
    case 0x4838: case 0x483a: case 0x4845:
    case 0x486e: case 0x4870: case 0x4872: case 0x4874: case 0x4876: case 0x4878:
    case 0x4856: case 0x485a:
    case 0x47d1: case 0x47d4: case 0x47d6: case 0x47d9: case 0x47db:
    case 0x4673: case 0x4859: case 0x485b: case 0x485d: case 0x485f:
    case 0x4861: case 0x4863: case 0x486c: case 0x486d:
    case 0x4847: case 0x4849: case 0x484b: case 0x4854: case 0x4855:
    case 0x483d: case 0x483f: case 0x4841: case 0x4843:
    case 0x4835: case 0x4837:
    case 0x47cc: case 0x47cf:
    case 0x4792: case 0x4793: case 0x4795: case 0x4797: case 0x4798:
    case 0x479a: case 0x479c: case 0x4799: case 0x479b:
    case 0x412a: case 0x45c4: case 0x4b21: case 0x4b24: case 0x4b25:
    case 0x4b26: case 0x4b29: case 0x4b2c: case 0x4b2d: case 0x4b30:
    case 0x4b33: case 0x4b36:
    case 0x4abc: case 0x4abf: case 0x4ac0: case 0x4ac1: case 0x4ac4:
    case 0x4ac7: case 0x4ac8: case 0x4acb: case 0x4ace: case 0x4ad1:
    case 0x42ee: case 0x42f0: case 0x42f1: case 0x42f2: case 0x42f4: case 0x42f6: case 0x42f8: case 0x42fa: case 0x42fd:
    case 0x4300: case 0x4302: case 0x4304: case 0x4306: case 0x4308: case 0x430b:
        return true;
    default: return false;
    }
}
static void startup_nz(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u));
}
/* Source-owned drawing preparation. The first hardware wait remains a
 * boundary. All data, including stack frames, comes from the live bus. */
/* Post-draw BSR advances the live source pointer, then returns to the
 * $47D1 caller with carry clear. */
/* US copy continuation advances the live tile coordinates and prepares
 * the next row. The next nested BSR remains a source boundary. */
static bool startup_us_row_pc(TheronV1SceneColdHost *h,bool boundary)
{
    uint8_t region;
    if (!theron_v1_scene_cold_bus_read(&h->bus,0x45c5,&region) || region!=0xbc) return false;
    uint16_t pc=h->cpu.pc;
    if (boundary) return pc==0x49e2;
    if (pc==0x4bde || pc==0x49de || pc==0x49e0) return true;
    if (pc==0x4a18) return true;
    switch ((uint16_t)(pc-0x49f3)) {
    case 0: case 3: case 5: case 8: case 10: case 11: case 14: case 16:
    case 18: case 19: case 22: case 24: case 26: case 28: case 29: case 31:
    case 32: case 34: case 35: case 37: return true;
    default: return false;
    }
}
static TheronV1ColdHostResult startup_us_row_step(TheronV1SceneColdHost *h,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0x6c,0x47,0x85,0x06,0xad,0x6d,0x47,0x85,0x07,
        0x18,0xad,0x6a,0x47,0x69,0x20,0x85,0x04,0x62,0x6d,0x6b,0x47,0x85,0x05,
        0xa9,0x10,0x85,0x15,0x1a,0x85,0x14,0x62,0x85,0x17,0x1a,0x85,0x16,0x60};
    TheronV1SceneColdMappedBus *b=&h->bus;
    TheronV1ColdCpu c=h->cpu;
    uint8_t v,lo,hi;
    if (!startup_us_row_pc(h,false)) return THERON_COLD_HOST_INVALID;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x49f3u+i),&v) || v!=code[i])
            return THERON_COLD_HOST_INVALID;
    unsigned n;
    if (c.pc==0x4bde || c.pc==0x4a18) {
        uint16_t expected=c.pc==0x4bde ? 0x49dd : 0x49df;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            (uint16_t)(lo|((uint16_t)hi<<8))!=expected) return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(expected+1u); n=7;
    } else if (c.pc==0x49de) {
        if (!theron_v1_scene_cold_bus_read(b,0x49de,&v) || v!=0x44 ||
            !theron_v1_scene_cold_bus_read(b,0x49df,&v) || v!=0x13 ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),0x49) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),0xdf))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=0x49f3; n=8;
    } else if (c.pc==0x49e0) {
        if (!theron_v1_scene_cold_bus_read(b,0x49e0,&v) || v!=0xa2 ||
            !theron_v1_scene_cold_bus_read(b,0x49e1,&v) || v!=3) return THERON_COLD_HOST_INVALID;
        c.x=3; startup_nz(&c,c.x); c.pc+=2; n=2;
    } else {
        unsigned off=(unsigned)(c.pc-0x49f3u);
        if (off==0 || off==5 || off==11) {
            uint16_t addr=off==0 ? 0x476c : off==5 || off==19 ? 0x476d : 0x476a;
            if (!theron_v1_scene_cold_bus_read(b,addr,&c.a)) return THERON_COLD_HOST_INVALID;
            startup_nz(&c,c.a); c.pc+=3; n=5;
        } else if (off==3 || off==8 || off==16 || off==22 || off==26 || off==29 || off==32 || off==35) {
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|code[off+1]),c.a))
                return THERON_COLD_HOST_INVALID;
            c.pc+=2; n=4;
        } else if (off==10) { c.p&=(uint8_t)~1u; ++c.pc; n=2; }
        else if (off==14 || off==19) {
            if (c.p&0x28u) return THERON_COLD_HOST_INVALID;
            v=0x20;
            if (off==19 && !theron_v1_scene_cold_bus_read(b,0x476b,&v)) return THERON_COLD_HOST_INVALID;
            unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t result=(uint8_t)sum;
            bool ov=((~(c.a^v))&(c.a^result)&0x80u)!=0;
            c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|(ov ? 0x40u : 0u));
            c.a=result; startup_nz(&c,c.a); c.pc+=off==14 ? 2 : 3; n=off==14 ? 2 : 5;
        } else if (off==18 || off==31) { c.a=0; ++c.pc; n=2; }
        else if (off==24) { c.a=0x10; startup_nz(&c,c.a); c.pc+=2; n=2; }
        else if (off==28 || off==34) { ++c.a; startup_nz(&c,c.a); ++c.pc; n=2; }
        else return THERON_COLD_HOST_INVALID;
    }
    h->cpu=c; *cycles=n; return THERON_COLD_HOST_STEP;
}
/* US tile copy. The source index is calculated from A and the destination
 * pointer is supplied by the preceding fill routine. */
static const uint8_t startup_us_tile_code[]={
    0xda,0x5a,0xa5,0xf8,0x64,0xf8,0x64,0xf9,0x38,0xe9,0x20,0x0a,0x26,0xf9,
    0x0a,0x26,0xf9,0x0a,0x26,0xf9,0x18,0x69,0xa9,0x85,0xf8,0xa5,0xf9,0x69,
    0x4d,0x85,0xf9,0xa0,0x07,0xa2,0x0e,0xb1,0xf8,0x02,0x91,0xfa,0x02,
    0xca,0xca,0x88,0x10,0xf5,0x7a,0xfa,0x60};
static bool startup_us_tile_pc(TheronV1SceneColdHost *h,bool boundary)
{
    uint8_t region;
    if (!theron_v1_scene_cold_bus_read(&h->bus,0x45c5,&region) || region!=0xbc) return false;
    uint16_t pc=h->cpu.pc;
    if (boundary) return false;
    switch ((uint16_t)(pc-0x4bae)) {
    case 0: case 1: case 2: case 4: case 6: case 8: case 9: case 11:
    case 12: case 14: case 15: case 17: case 18: case 20: case 21: case 23:
    case 25: case 27: case 29: case 31: case 33: case 35: case 37: case 38:
    case 40: case 41: case 42: case 43: case 44: case 46: case 47:
        return true;
    default: return false;
    }
}
static TheronV1ColdHostResult startup_us_tile_step(TheronV1SceneColdHost *h,unsigned *cycles)
{
    TheronV1SceneColdMappedBus *b=&h->bus;
    TheronV1ColdCpu c=h->cpu;
    uint8_t v,lo,hi;
    if (!startup_us_tile_pc(h,false)) return THERON_COLD_HOST_INVALID;
    for (unsigned i=0;i<sizeof startup_us_tile_code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4baeu+i),&v) || v!=startup_us_tile_code[i])
            return THERON_COLD_HOST_INVALID;
    unsigned off=(unsigned)(c.pc-0x4baeu),n=0;
    if (off==0 || off==1) {
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),off==0 ? c.x : c.y))
            return THERON_COLD_HOST_INVALID;
        --c.sp; ++c.pc; n=3;
    } else if (off==2 || off==25) {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|startup_us_tile_code[off+1]),&c.a))
            return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=2; n=4;
    } else if (off==4 || off==6) {
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|startup_us_tile_code[off+1]),0))
            return THERON_COLD_HOST_INVALID;
        c.pc+=2; n=4;
    } else if (off==8 || off==20) {
        if (off==8) c.p|=1u; else c.p&=(uint8_t)~1u;
        ++c.pc; n=2;
    } else if (off==9 || off==21 || off==27) {
        if (c.p&0x28u) return THERON_COLD_HOST_INVALID;
        v=startup_us_tile_code[off+1];
        unsigned sum=off==9 ? (unsigned)c.a+(uint8_t)~v+(c.p&1u) :
            (unsigned)c.a+v+(c.p&1u);
        uint8_t result=(uint8_t)sum;
        bool ov=off==9 ? ((c.a^v)&(c.a^result)&0x80u)!=0 :
            ((~(c.a^v))&(c.a^result)&0x80u)!=0;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|(ov ? 0x40u : 0u));
        c.a=result; startup_nz(&c,c.a); c.pc+=2; n=2;
    } else if (off==11 || off==14 || off==17) {
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1);
        startup_nz(&c,c.a); ++c.pc; n=2;
    } else if (off==12 || off==15 || off==18) {
        if (!theron_v1_scene_cold_bus_read(b,0x20f9,&v)) return THERON_COLD_HOST_INVALID;
        unsigned val=(unsigned)v*2u+(c.p&1u);
        c.p=(uint8_t)((c.p&~1u)|(val>255u ? 1u : 0u)); v=(uint8_t)val;
        if (!theron_v1_scene_cold_bus_write(b,0x20f9,v)) return THERON_COLD_HOST_INVALID;
        startup_nz(&c,v); c.pc+=2; n=6;
    } else if (off==23 || off==29) {
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|startup_us_tile_code[off+1]),c.a))
            return THERON_COLD_HOST_INVALID;
        c.pc+=2; n=4;
    } else if (off==31 || off==33) {
        if (off==31) c.y=7; else c.x=14;
        startup_nz(&c,off==31 ? c.y : c.x); c.pc+=2; n=2;
    } else if (off==35) {
        if (!theron_v1_scene_cold_bus_read(b,0x20f8,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x20f9,&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)((((uint16_t)hi<<8)|lo)+c.y),&c.a))
            return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=2; n=7;
    } else if (off==37 || off==40) {
        v=c.x; c.x=c.y; c.y=v; ++c.pc; n=3; /* SXY preserves flags. */
    } else if (off==38) {
        if (!theron_v1_scene_cold_bus_read(b,0x20fa,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x20fb,&hi) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)((((uint16_t)hi<<8)|lo)+c.y),c.a))
            return THERON_COLD_HOST_INVALID;
        c.pc+=2; n=7;
    } else if (off==41 || off==42 || off==43) {
        if (off==43) { --c.y; startup_nz(&c,c.y); }
        else { --c.x; startup_nz(&c,c.x); }
        ++c.pc; n=2;
    } else if (off==44) {
        bool take=!(c.p&0x80u); c.pc=(uint16_t)(c.pc+2u+(take ? -11 : 0)); n=take ? 4 : 2;
    } else if (off==46 || off==47) {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&v))
            return THERON_COLD_HOST_INVALID;
        ++c.sp;
        if (off==46) c.y=v; else if (off==47) c.x=v; else c.a=v;
        startup_nz(&c,v); ++c.pc; n=4;
    } else return THERON_COLD_HOST_INVALID;
    h->cpu=c; *cycles=n; return THERON_COLD_HOST_STEP;
}
/* The JP System Card entry jumps to $F124. The US helper is a
 * separate source boundary. */
static bool startup_fill_entry_pc(TheronV1SceneColdHost *h,bool boundary)
{
    uint8_t region;
    if (!theron_v1_scene_cold_bus_read(&h->bus,0x45c5,&region)) return false;
    bool us=region==0xbc;
    return !us && (boundary ? h->cpu.pc==0xf1e3 :
        (h->cpu.pc==0xe060 || h->cpu.pc==0xf124));
}
static TheronV1ColdHostResult startup_fill_entry_step(TheronV1SceneColdHost *h,unsigned *cycles)
{
    TheronV1SceneColdMappedBus *b=&h->bus;
    if (!startup_fill_entry_pc(h,false)) return THERON_COLD_HOST_INVALID;
    /* syscard3.pce SHA-256 df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1 */
    if (h->cpu.pc==0xe060) {
        if (b->storage.system_rom && (b->storage.system_rom[0x60]!=0x4c ||
            b->storage.system_rom[0x61]!=0x24 || b->storage.system_rom[0x62]!=0xf1))
            return THERON_COLD_HOST_INVALID;
        h->cpu.pc=0xf124; *cycles=4;
    } else {
        if (b->storage.system_rom && (b->storage.system_rom[0x1124]!=0x20 ||
            b->storage.system_rom[0x1125]!=0xe3 || b->storage.system_rom[0x1126]!=0xf1))
            return THERON_COLD_HOST_INVALID;
        TheronV1ColdCpu c=h->cpu;
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),0xf1) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),0x26))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=0xf1e3; h->cpu=c; *cycles=7;
    }
    return THERON_COLD_HOST_STEP;
}
/* The regional graphics call enters either System Card $E060 or the
 * US helper $4BAE. Preserve the actual JSR frame for the next owner. */
static bool startup_fill_call_pc(TheronV1SceneColdHost *h,bool target)
{
    uint8_t region;
    if (!theron_v1_scene_cold_bus_read(&h->bus,0x45c5,&region)) return false;
    bool us=region==0xbc;
    return h->cpu.pc==(target ? (us ? 0x4bae : 0xe060) : (us ? 0x49db : 0x4a37));
}
static TheronV1ColdHostResult startup_fill_call_step(TheronV1SceneColdHost *h,unsigned *cycles)
{
    TheronV1SceneColdMappedBus *b=&h->bus;
    TheronV1ColdCpu c=h->cpu;
    uint8_t region,v;
    if (!theron_v1_scene_cold_bus_read(b,0x45c5,&region) || !startup_fill_call_pc(h,false))
        return THERON_COLD_HOST_INVALID;
    bool us=region==0xbc;
    const uint8_t code[]={0x20,us ? 0xae : 0x60,us ? 0x4b : 0xe0};
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(c.pc+i),&v) || v!=code[i])
            return THERON_COLD_HOST_INVALID;
    uint16_t ret=(uint16_t)(c.pc+2u);
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8)) ||
        !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)ret))
        return THERON_COLD_HOST_INVALID;
    c.sp=(uint8_t)(c.sp-2u); c.pc=us ? 0x4bae : 0xe060;
    h->cpu=c; *cycles=7; return THERON_COLD_HOST_STEP;
}
/* The nested graphics BSR prepares a live destination pointer and fills
 * four bytes per row before the next System Card call. */
static bool startup_fill_pc(TheronV1SceneColdHost *h,bool boundary)
{
    uint8_t region;
    if (!theron_v1_scene_cold_bus_read(&h->bus,0x45c5,&region)) return false;
    bool us=region==0xbc;
    uint16_t pc=h->cpu.pc, call=us ? 0x4990 : 0x49b8, base=us ? 0x49d1 : 0x4a14;
    if (boundary) return false;
    if (pc==call) return true;
    switch ((uint16_t)(pc-base)) {
    case 0: case 3: case 5: case 8: case 10: case 12: case 14: case 16:
    case 17: case 18: case 20: case 21: case 22: case 24: case 25: case 27: case 29:
    case 31: case 33: return true;
    default: return false;
    }
}
static TheronV1ColdHostResult startup_fill_step(TheronV1SceneColdHost *h,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0x6a,0x47,0x85,0xfa,0xad,0x6b,0x47,0x85,0xfb,
        0xa5,0xff,0xf0,0x15,0xa2,0x04,0xc2,0x62,0x91,0xfa,0xc8,0xca,0xd0,0xfa,
        0x18,0xa5,0xfa,0x69,0x04,0x85,0xfa,0x90,0x02,0xe6,0xfb,0x20,0x60,0xe0};
    TheronV1SceneColdMappedBus *b=&h->bus;
    TheronV1ColdCpu c=h->cpu;
    uint8_t region,v,lo,hi;
    if (!theron_v1_scene_cold_bus_read(b,0x45c5,&region) || !startup_fill_pc(h,false))
        return THERON_COLD_HOST_INVALID;
    bool us=region==0xbc;
    uint16_t base=us ? 0x49d1 : 0x4a14, call=us ? 0x4990 : 0x49b8;
    for (unsigned i=0;i<(us ? 10u : sizeof code);i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_COLD_HOST_INVALID;
    if (!theron_v1_scene_cold_bus_read(b,call,&v) || v!=0x44 ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(call+1u),&v) || v!=(us ? 0x3f : 0x5a))
        return THERON_COLD_HOST_INVALID;
    unsigned n;
    if (c.pc==call) {
        uint16_t ret=(uint16_t)(call+1u);
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8)) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)ret))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=base; n=8;
    } else {
        unsigned off=(unsigned)(c.pc-base);
        switch (off) {
        case 0: case 5:
            if (!theron_v1_scene_cold_bus_read(b,off==0 ? 0x476a : 0x476b,&c.a)) return THERON_COLD_HOST_INVALID;
            startup_nz(&c,c.a); c.pc+=3; n=5; break;
        case 3: case 8: case 29:
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|code[off+1]),c.a)) return THERON_COLD_HOST_INVALID;
            c.pc+=2; n=4; break;
        case 10: case 25:
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|code[off+1]),&c.a)) return THERON_COLD_HOST_INVALID;
            startup_nz(&c,c.a); c.pc+=2; n=4; break;
        case 12: case 22: case 31: {
            bool take=off==12 ? (c.p&2u)!=0 : off==22 ? !(c.p&2u) : !(c.p&1u);
            c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)code[off+1] : 0)); n=take ? 4 : 2; break;
        }
        case 14: c.x=4; startup_nz(&c,c.x); c.pc+=2; n=2; break;
        case 16: c.y=0; ++c.pc; n=2; break;
        case 17: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags. */
        case 18:
            if (!theron_v1_scene_cold_bus_read(b,0x20fa,&lo) ||
                !theron_v1_scene_cold_bus_read(b,0x20fb,&hi) ||
                !theron_v1_scene_cold_bus_write(b,(uint16_t)((((uint16_t)hi<<8)|lo)+c.y),c.a))
                return THERON_COLD_HOST_INVALID;
            c.pc+=2; n=7; break;
        case 20: ++c.y; startup_nz(&c,c.y); ++c.pc; n=2; break;
        case 21: --c.x; startup_nz(&c,c.x); ++c.pc; n=2; break;
        case 24: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 27: {
            if (c.p&0x28u) return THERON_COLD_HOST_INVALID;
            unsigned sum=(unsigned)c.a+4u+(c.p&1u);
            uint8_t result=(uint8_t)sum;
            bool ov=((~(c.a^4u)&(c.a^result)&0x80u)!=0);
            c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|(ov ? 0x40u : 0u));
            c.a=result; startup_nz(&c,c.a); c.pc+=2; n=2; break;
        }
        case 33:
            if (!theron_v1_scene_cold_bus_read(b,0x20fb,&v)) return THERON_COLD_HOST_INVALID;
            ++v;
            if (!theron_v1_scene_cold_bus_write(b,0x20fb,v)) return THERON_COLD_HOST_INVALID;
            startup_nz(&c,v); c.pc+=2; n=6; break;
        default: return THERON_COLD_HOST_INVALID;
        }
    }
    h->cpu=c; *cycles=n; return THERON_COLD_HOST_STEP;
}
/* The nested graphics operation clips against the live coordinate limits.
 * Stop before the next graphics subroutine, or at the clipping RTS. */
static bool startup_nested_pc(TheronV1SceneColdHost *h,bool boundary)
{
    uint8_t region;
    if (!theron_v1_scene_cold_bus_read(&h->bus,0x45c5,&region)) return false;
    bool us=region==0xbc;
    uint16_t base=us ? 0x4973 : 0x499b, pc=h->cpu.pc;
    if (boundary) return pc==(us ? 0x499f : 0x49d5);
    switch ((uint16_t)(pc-base)) {
    case 0: case 3: case 5: case 7: case 9: case 12: case 14: case 16:
    case 19: case 20: case 23: case 24: case 27: return true;
    default: return false;
    }
}
static TheronV1ColdHostResult startup_nested_step(TheronV1SceneColdHost *h,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0x6d,0x47,0xc9,0x7f,0x90,0x07,0xd0,0x05,
        0xad,0x6c,0x47,0xc9,0xc1,0xb0,0x2a,0xad,0x6c,0x47,0x48,
        0xad,0x6d,0x47,0x48,0xad,0x4e,0x47,0x85,0xff,0x44,0x5a};
    TheronV1SceneColdMappedBus *b=&h->bus;
    TheronV1ColdCpu c=h->cpu;
    uint8_t region,v;
    if (!theron_v1_scene_cold_bus_read(b,0x45c5,&region) || !startup_nested_pc(h,false))
        return THERON_COLD_HOST_INVALID;
    bool us=region==0xbc;
    uint16_t base=us ? 0x4973 : 0x499b;
    for (unsigned i=0;i<sizeof code;i++) {
        uint8_t expected=us && i==15 ? 0x1c : us && i==30 ? 0x3f : code[i];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=expected)
            return THERON_COLD_HOST_INVALID;
    }
    unsigned off=(unsigned)(c.pc-base),n;
    if (off==0 || off==9 || off==16 || off==20 || off==24) {
        uint16_t addr=off==0 || off==20 ? 0x476d : off==24 ? 0x474e : 0x476c;
        if (!theron_v1_scene_cold_bus_read(b,addr,&c.a)) return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=3; n=5;
    } else if (off==3 || off==12) {
        v=off==3 ? 0x7f : 0xc1;
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
        startup_nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=2;
    } else if (off==5 || off==7 || off==14) {
        bool take=off==5 ? !(c.p&1u) : off==7 ? !(c.p&2u) : (c.p&1u)!=0;
        int8_t delta=(int8_t)(off==14 && us ? 0x1c : code[off+1]);
        c.pc=(uint16_t)(c.pc+2u+(take ? delta : 0)); n=take ? 4 : 2;
    } else if (off==19 || off==23) {
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),c.a))
            return THERON_COLD_HOST_INVALID;
        --c.sp; ++c.pc; n=3;
    } else if (off==27) {
        if (!theron_v1_scene_cold_bus_write(b,0x20ff,c.a)) return THERON_COLD_HOST_INVALID;
        c.pc+=2; n=4;
    } else return THERON_COLD_HOST_INVALID;
    h->cpu=c; *cycles=n; return THERON_COLD_HOST_STEP;
}
/* Save the live graphics zero-page registers before the nested operation. */
static bool startup_graphics_save_pc(TheronV1SceneColdHost *h)
{
    uint8_t region;
    if (!theron_v1_scene_cold_bus_read(&h->bus,0x45c5,&region)) return false;
    uint16_t base=region==0xbc ? 0x4873 : 0x4897;
    return h->cpu.pc>=base && h->cpu.pc<=base+12u;
}
static TheronV1ColdHostResult startup_graphics_save_step(TheronV1SceneColdHost *h,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x00,0x48,0xa5,0x01,0x48,0xa5,0x04,0x48,
        0xa5,0x05,0x48,0x20,0x9b,0x49,0x68,0x85,0x05,0x68,0x85,0x04,
        0x68,0x85,0x01,0x68,0x85,0x00,0x60};
    TheronV1SceneColdMappedBus *b=&h->bus;
    TheronV1ColdCpu c=h->cpu;
    uint8_t region,v;
    if (!theron_v1_scene_cold_bus_read(b,0x45c5,&region) || !startup_graphics_save_pc(h))
        return THERON_COLD_HOST_INVALID;
    bool us=region==0xbc;
    uint16_t base=us ? 0x4873 : 0x4897;
    for (unsigned i=0;i<sizeof code;i++) {
        uint8_t expected=us && i==13 ? 0x73 : code[i];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=expected)
            return THERON_COLD_HOST_INVALID;
    }
    unsigned off=(unsigned)(c.pc-base),n;
    if (off==0 || off==3 || off==6 || off==9) {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|code[off+1]),&c.a))
            return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=2; n=4;
    } else if (off==2 || off==5 || off==8 || off==11) {
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),c.a))
            return THERON_COLD_HOST_INVALID;
        --c.sp; ++c.pc; n=3;
    } else if (off==12) {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8)) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)ret))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=us ? 0x4973 : 0x499b; n=7;
    } else return THERON_COLD_HOST_INVALID;
    h->cpu=c; *cycles=n; return THERON_COLD_HOST_STEP;
}
/* After the marker, the source either loops or calls the next graphics
 * operation with the previous $4757 value saved on the live stack. */
static bool startup_marker_return_pc(uint16_t pc)
{
    switch (pc) {
    case 0x47e9: case 0x47eb: case 0x47ee: case 0x47f0: case 0x47f3:
    case 0x47f4: case 0x47f6: case 0x47f9: case 0x47fc: case 0x47fd: case 0x4800: return true;
    default: return false;
    }
}
static TheronV1ColdHostResult startup_marker_return_step(TheronV1SceneColdHost *h,unsigned *cycles)
{
    TheronV1SceneColdMappedBus *b=&h->bus;
    TheronV1ColdCpu c=h->cpu;
    uint8_t region,v;
    static const uint8_t code[]={0x90,0xe4,0xad,0x96,0x48,0xf0,0x10,
        0xad,0x57,0x47,0x48,0xa9,0x0a,0x8d,0x57,0x47,0x20,0x83,0x47,
        0x68,0x8d,0x57,0x47,0x20,0x97,0x48};
    if (!theron_v1_scene_cold_bus_read(b,0x45c5,&region) || !startup_marker_return_pc(c.pc))
        return THERON_COLD_HOST_INVALID;
    bool us=region==0xbc;
    for (unsigned i=0;i<sizeof code;i++) {
        uint8_t expected=us && i==3 ? 0x72 : us && i==24 ? 0x73 : code[i];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x47e9u+i),&v) || v!=expected)
            return THERON_COLD_HOST_INVALID;
    }
    unsigned n;
    switch (c.pc) {
    case 0x47e9: {
        bool take=!(c.p&1u); c.pc=take ? 0x47cf : 0x47eb; n=take ? 4 : 2; break;
    }
    case 0x47eb: case 0x47f0: {
        uint16_t addr=c.pc==0x47eb ? (us ? 0x4872 : 0x4896) : 0x4757;
        if (!theron_v1_scene_cold_bus_read(b,addr,&c.a)) return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 0x47ee: {
        bool take=(c.p&2u)!=0; c.pc=take ? 0x4800 : 0x47f0; n=take ? 4 : 2; break;
    }
    case 0x47f3:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),c.a))
            return THERON_COLD_HOST_INVALID;
        --c.sp; ++c.pc; n=3; break;
    case 0x47f4: c.a=0x0a; startup_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x47f6:
        if (!theron_v1_scene_cold_bus_write(b,0x4757,c.a)) return THERON_COLD_HOST_INVALID;
        c.pc+=3; n=5; break;
    case 0x47f9:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),0x47) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),0xfb))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=0x4783; n=7; break;
    case 0x47fc:
        ++c.sp;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c.sp),&c.a))
            return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); ++c.pc; n=4; break;
    case 0x47fd:
        if (!theron_v1_scene_cold_bus_write(b,0x4757,c.a)) return THERON_COLD_HOST_INVALID;
        c.pc+=3; n=5; break;
    case 0x4800:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),0x48) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),0x02))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=us ? 0x4873 : 0x4897; n=7; break;
    default: return THERON_COLD_HOST_INVALID;
    }
    h->cpu=c; *cycles=n; return THERON_COLD_HOST_STEP;
}
/* The carry path checks the live marker and advances the source on success. */
static bool startup_marker_pc(TheronV1SceneColdHost *h)
{
    uint8_t region;
    if (!theron_v1_scene_cold_bus_read(&h->bus,0x45c5,&region)) return false;
    bool us=region==0xbc;
    uint16_t pc=h->cpu.pc, base=us ? 0x4863 : 0x4881;
    return pc==0x47e6 || (pc>=base && pc<=base+(us ? 14u : 20u));
}
static TheronV1ColdHostResult startup_marker_step(TheronV1SceneColdHost *h,unsigned *cycles)
{
    static const uint8_t jp[]={0xa5,0xf8,0xc9,0x50,0xd0,0xe5,0xa5,0xf9,0xc9,0x81,
        0xd0,0xdf,0xa9,0xff,0x8d,0x96,0x48,0x44,0x9d,0x18,0x60};
    static const uint8_t uscode[]={0xa5,0xf8,0xc9,0x03,0xd0,0xeb,0xa9,0xff,
        0x8d,0x72,0x48,0x44,0xbe,0x18,0x60};
    TheronV1SceneColdMappedBus *b=&h->bus;
    TheronV1ColdCpu c=h->cpu;
    uint8_t region,v,lo,hi;
    if (!theron_v1_scene_cold_bus_read(b,0x45c5,&region) || !startup_marker_pc(h))
        return THERON_COLD_HOST_INVALID;
    bool us=region==0xbc;
    uint16_t base=us ? 0x4863 : 0x4881;
    const uint8_t *code=us ? uscode : jp;
    unsigned len=us ? sizeof uscode : sizeof jp;
    const uint8_t call[]={0x20,(uint8_t)base,0x48,0x90,0xe4};
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x47e6u+i),&v) || v!=call[i])
            return THERON_COLD_HOST_INVALID;
    for (unsigned i=0;i<len;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_COLD_HOST_INVALID;
    unsigned n;
    if (c.pc==0x47e6) {
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),0x47) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),0xe8))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=base; n=7;
    } else {
        unsigned off=(unsigned)(c.pc-base);
        if (off==0 || (!us && off==6)) {
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|code[off+1]),&c.a))
                return THERON_COLD_HOST_INVALID;
            startup_nz(&c,c.a); c.pc+=2; n=4;
        } else if (off==2 || (!us && off==8)) {
            v=code[off+1]; c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
            startup_nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=2;
        } else if (off==4 || (!us && off==10)) {
            bool take=!(c.p&2u);
            c.pc=take ? (us ? 0x4854 : 0x486c) : (uint16_t)(c.pc+2u);
            n=take ? 4 : 2;
        } else {
            unsigned start=us ? 6u : 12u;
            if (off==start) { c.a=0xff; startup_nz(&c,c.a); c.pc+=2; n=2; }
            else if (off==start+2u) {
                if (!theron_v1_scene_cold_bus_write(b,us ? 0x4872 : 0x4896,c.a))
                    return THERON_COLD_HOST_INVALID;
                c.pc+=3; n=5;
            } else if (off==start+5u) {
                uint16_t ret=(uint16_t)(c.pc+1u);
                if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8)) ||
                    !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)ret))
                    return THERON_COLD_HOST_INVALID;
                c.sp=(uint8_t)(c.sp-2u); c.pc=us ? 0x482e : 0x4831; n=8;
            } else if (off==start+7u) { c.p&=(uint8_t)~1u; ++c.pc; n=2; }
            else if (off==start+8u) {
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                    !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
                    lo!=0xe8 || hi!=0x47) return THERON_COLD_HOST_INVALID;
                c.sp=(uint8_t)(c.sp+2u); c.pc=0x47e9; n=7;
            } else return THERON_COLD_HOST_INVALID;
        }
    }
    h->cpu=c; *cycles=n; return THERON_COLD_HOST_STEP;
}
static bool startup_post_draw_pc(TheronV1SceneColdHost *h)
{
    uint8_t region;
    if (!theron_v1_scene_cold_bus_read(&h->bus,0x45c5,&region)) return false;
    bool us=region==0xbc;
    return h->cpu.pc==(us ? 0x4850 : 0x4868) ||
        h->cpu.pc==(us ? 0x4852 : 0x486a) ||
        h->cpu.pc==(us ? 0x4853 : 0x486b);
}
static TheronV1ColdHostResult startup_post_draw_step(TheronV1SceneColdHost *h,unsigned *cycles)
{
    TheronV1SceneColdMappedBus *b=&h->bus;
    TheronV1ColdCpu c=h->cpu;
    uint8_t region,v,lo,hi;
    static const uint8_t code[]={0x44,0xc7,0x18,0x60};
    if (!theron_v1_scene_cold_bus_read(b,0x45c5,&region) || !startup_post_draw_pc(h))
        return THERON_COLD_HOST_INVALID;
    bool us=region==0xbc;
    uint16_t base=us ? 0x4850 : 0x4868;
    for (unsigned i=0;i<sizeof code;i++) {
        uint8_t expected=us && i==1 ? 0xdc : code[i];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=expected)
            return THERON_COLD_HOST_INVALID;
    }
    unsigned n;
    if (c.pc==base) {
        uint16_t ret=(uint16_t)(base+1u);
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8)) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)ret))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=us ? 0x482e : 0x4831; n=8;
    } else if (c.pc==base+2u) {
        c.p&=(uint8_t)~1u; ++c.pc; n=2;
    } else {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            lo!=0xd3 || hi!=0x47) return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x47d4; n=7;
    }
    h->cpu=c; *cycles=n; return THERON_COLD_HOST_STEP;
}
static bool startup_draw_pc(TheronV1SceneColdHost *h)
{
    uint8_t region;
    if (!theron_v1_scene_cold_bus_read(&h->bus,0x45c5,&region)) return false;
    bool us=region==0xbc;
    uint16_t pc=h->cpu.pc;
    if (pc==(us ? 0x484d : 0x4865)) return true;
    if (us && pc>=0x4915 && pc<=0x494c) pc+=0x28;
    switch (pc) {
    case 0x493d: case 0x493f: case 0x4942: case 0x4944: case 0x4947: case 0x4948: case 0x494b: case 0x494e: case 0x494f: case 0x4952: case 0x4953: case 0x4956: case 0x4959: case 0x495c: case 0x495d: case 0x495f: case 0x4962: case 0x4963: case 0x4966: case 0x4967: case 0x4969: case 0x496b: case 0x496c: case 0x496f: case 0x4970: case 0x4973:
        return true;
    default: return false;
    }
}
static TheronV1ColdHostResult startup_draw_step(TheronV1SceneColdHost *h,unsigned *cycles)
{
    static const uint8_t entry[]={0x20,0x5d,0x49},entry_us[]={0x20,0x35,0x49};
    static const uint8_t draw[]={0x44,0xf0,0xad,0x4c,0x47,0x48,0xad,0x4d,0x47,0x48,
        0x44,0xd4,0x44,0xdd,0x68,0x8d,0x4d,0x47,0x68,0x8d,0x4c,0x47,0x60};
    static const uint8_t pointer[]={0xad,0x48,0x47,0x3a,0x8d,0x52,0x47,
        0xad,0x49,0x47,0x8d,0x53,0x47,0x60};
    static const uint8_t params[]={0xa9,1,0x8d,0x54,0x47,0xa9,2,0x8d,0x55,0x47,0x60};
    static const uint8_t params_us[]={0xa9,1,0x8d,0x54,0x47,0xa9,1,0x8d,0x55,0x47,0x60};
    static const uint8_t calls[]={0x20,0x94,0x4b,0x20,0xa0,0x4b,0x60};
    static const uint8_t calls_us[]={0x20,0x2f,0x4b,0x20,0x3b,0x4b,0x60};
    TheronV1SceneColdMappedBus *b=&h->bus;
    TheronV1ColdCpu c=h->cpu;
    uint8_t region,v,lo,hi;
    if (!theron_v1_scene_cold_bus_read(b,0x45c5,&region)) return THERON_COLD_HOST_INVALID;
    bool us=region==0xbc;
    struct { uint16_t at; const uint8_t *data; unsigned size; } blocks[]={
        {us ? 0x484d : 0x4865,us ? entry_us : entry,sizeof entry},
        {us ? 0x4935 : 0x495d,draw,sizeof draw},
        {us ? 0x4927 : 0x494f,pointer,sizeof pointer},
        {us ? 0x4915 : 0x493d,us ? params_us : params,sizeof params},
        {us ? 0x4920 : 0x4948,us ? calls_us : calls,sizeof calls}};
    for (unsigned j=0;j<sizeof blocks/sizeof blocks[0];j++)
        for (unsigned i=0;i<blocks[j].size;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(blocks[j].at+i),&v) ||
                v!=blocks[j].data[i]) return THERON_COLD_HOST_INVALID;
    if (!startup_draw_pc(h) || !theron_v1_scene_cold_bus_read(b,c.pc,&v))
        return THERON_COLD_HOST_INVALID;
    unsigned n;
    switch (v) {
    case 0x20: case 0x44: { /* JSR / BSR */
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(c.pc+1u),&lo))
            return THERON_COLD_HOST_INVALID;
        uint16_t ret,target;
        if (v==0x20) {
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(c.pc+2u),&hi))
                return THERON_COLD_HOST_INVALID;
            ret=(uint16_t)(c.pc+2u); target=(uint16_t)((uint16_t)hi<<8|lo); n=7;
        } else {
            ret=(uint16_t)(c.pc+1u); target=(uint16_t)(c.pc+2u+(int8_t)lo); n=8;
        }
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8)) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)ret))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=target; break;
    }
    case 0xad:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(c.pc+1u),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(c.pc+2u),&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)((uint16_t)hi<<8|lo),&c.a))
            return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x8d:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(c.pc+1u),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(c.pc+2u),&hi) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)((uint16_t)hi<<8|lo),c.a))
            return THERON_COLD_HOST_INVALID;
        c.pc+=3; n=5; break;
    case 0xa9:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(c.pc+1u),&c.a))
            return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x3a: --c.a; startup_nz(&c,c.a); ++c.pc; n=2; break;
    case 0x48:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),c.a))
            return THERON_COLD_HOST_INVALID;
        --c.sp; ++c.pc; n=3; break;
    case 0x68:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&c.a))
            return THERON_COLD_HOST_INVALID;
        ++c.sp; startup_nz(&c,c.a); ++c.pc; n=4; break;
    case 0x60:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    default: return THERON_COLD_HOST_INVALID;
    }
    h->cpu=c; *cycles=n; return THERON_COLD_HOST_STEP;
}
static bool startup_draw_delay_pc(TheronV1SceneColdHost *h)
{
    uint8_t region;
    if (!theron_v1_scene_cold_bus_read(&h->bus,0x45c5,&region)) return false;
    bool us=region==0xbc;
    uint16_t pc=h->cpu.pc;
    if (pc==(us ? 0x4b2f : 0x4b94) || pc==(us ? 0x4b3e : 0x4ba3) || pc==(us ? 0x4b3b : 0x4ba0) || pc==(us ? 0x4b3c : 0x4ba1) || pc==(us ? 0x4b3d : 0x4ba2)) return true;
    if (us) {
        switch (pc) {
        case 0x4783: case 0x4784: case 0x4785: case 0x4786: case 0x4788:
        case 0x478b: case 0x478c: case 0x478f: case 0x4790: case 0x4792:
        case 0x4793: case 0x4795: case 0x4796: case 0x4797: case 0x4798: return true;
        default: return false;
        }
    }
    switch (pc) {
    case 0x4783: case 0x4784: case 0x4785: case 0x4788: case 0x4789:
    case 0x478c: case 0x478d: case 0x478f: case 0x4790: case 0x4791: return true;
    default: return false;
    }
}
static TheronV1ColdHostResult startup_draw_delay_step(TheronV1SceneColdHost *h,unsigned *cycles)
{
    static const uint8_t call[]={0x20,0x83,0x47,0x20,0x63,0xe0};
    static const uint8_t delay[]={0xda,0x5a,0xae,0x57,0x47,0xc2,0x88,0xd0,0xfd,
        0xca,0xd0,0xf9,0x7a,0xfa,0x60};
    static const uint8_t delay_us[]={0x48,0xda,0x5a,0xa9,1,0xae,0x57,0x47,0xc2,
        0x88,0xd0,0xfd,0xca,0xd0,0xf9,0x3a,0xd0,0xf6,0x7a,0xfa,0x68,0x60};
    TheronV1SceneColdMappedBus *b=&h->bus;
    TheronV1ColdCpu c=h->cpu;
    uint8_t region,v,lo,hi;
    if (!theron_v1_scene_cold_bus_read(b,0x45c5,&region)) return THERON_COLD_HOST_INVALID;
    bool us=region==0xbc;
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)((us ? 0x4b2fu : 0x4b94u)+i),&v) ||
            v!=call[i]) return THERON_COLD_HOST_INVALID;
    static const uint8_t release_call[]={0x48,0xda,0x5a,0x20,0x83,0x47,0x20,0x63,0xe0,0xad,0x28,0x22,0xd0,0xf5,0x7a,0xfa,0x68,0x60};
    for (unsigned i=0;i<sizeof release_call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)((us ? 0x4b3bu : 0x4ba0u)+i),&v) ||
            v!=release_call[i]) return THERON_COLD_HOST_INVALID;
    const uint8_t *code=us ? delay_us : delay;
    unsigned length=us ? sizeof delay_us : sizeof delay;
    for (unsigned i=0;i<length;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4783u+i),&v) || v!=code[i])
            return THERON_COLD_HOST_INVALID;
    if (!startup_draw_delay_pc(h)) return THERON_COLD_HOST_INVALID;
    unsigned n=0;
    if (c.pc>=(us ? 0x4b3b : 0x4ba0) && c.pc<=(us ? 0x4b3d : 0x4ba2)) {
        uint8_t value=c.pc==(us ? 0x4b3b : 0x4ba0) ? c.a : c.pc==(us ? 0x4b3c : 0x4ba1) ? c.x : c.y;
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),value)) return THERON_COLD_HOST_INVALID;
        --c.sp; ++c.pc; n=3;
    } else if (c.pc==(us ? 0x4b2f : 0x4b94) || c.pc==(us ? 0x4b3e : 0x4ba3)) {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8)) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)ret))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=0x4783; n=7;
    } else {
        switch (v=code[c.pc-0x4783u]) {
        case 0x48: case 0xda: case 0x5a:
            v=v==0x48 ? c.a : v==0xda ? c.x : c.y;
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),v))
                return THERON_COLD_HOST_INVALID;
            --c.sp; ++c.pc; n=3; break;
        case 0xa9: c.a=1; startup_nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xae:
            if (!theron_v1_scene_cold_bus_read(b,0x4757,&c.x)) return THERON_COLD_HOST_INVALID;
            startup_nz(&c,c.x); c.pc+=3; n=5; break;
        case 0xc2: c.y=0; ++c.pc; n=2; break; /* CLY */
        case 0x88: {
            unsigned count=c.y ? c.y : 256u;
            /* DEY/BNE until Y reaches zero. The final BNE is untaken. */
            c.y=0; startup_nz(&c,c.y); c.pc+=3; n=count*6u-2u; break;
        }
        case 0xca: --c.x; startup_nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd0: {
            uint8_t offset;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(c.pc+1u),&offset))
                return THERON_COLD_HOST_INVALID;
            bool take=!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)offset : 0)); n=take ? 4 : 2; break;
        }
        case 0x3a: --c.a; startup_nz(&c,c.a); ++c.pc; n=2; break;
        case 0x7a: case 0xfa: case 0x68:
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&v))
                return THERON_COLD_HOST_INVALID;
            ++c.sp;
            if (code[c.pc-0x4783u]==0x7a) c.y=v;
            else if (code[c.pc-0x4783u]==0xfa) c.x=v;
            else c.a=v;
            startup_nz(&c,v); ++c.pc; n=4; break;
        case 0x60:
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
                ((uint16_t)(lo|((uint16_t)hi<<8))!=(us ? 0x4b31u : 0x4b96u) &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=(us ? 0x4b40u : 0x4ba5u) &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x47fbu))
                return THERON_COLD_HOST_INVALID;
            c.sp=(uint8_t)(c.sp+2u); c.pc=hi==0x47 ? 0x47fc : (lo==(us ? 0x31 : 0x96)) ?
                (us ? 0x4b32 : 0x4b97) : (us ? 0x4b41 : 0x4ba6); n=7; break;
        default: return THERON_COLD_HOST_INVALID;
        }
    }
    h->cpu=c; *cycles=n; return THERON_COLD_HOST_STEP;
}
/* System Card III $E063 -> $E49A. The instruction bytes below are from
 * syscard3.pce SHA-256 df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1.
 * Controller reads and writes go through the live mapped I/O owner. */
static const uint8_t startup_syscard_code[]={
    0xa9,0x01,0x8d,0x00,0x10,0xa9,0x03,0x8d,0x00,0x10,0xc2,0xa9,0x01,0x8d,0x00,0x10,0x48,0x68,0xea,0xea,0xb9,0x28,0x22,0x99,0x32,0x22,0xad,0x00,0x10,0x0a,0x0a,0x0a,0x0a,0x99,0x28,0x22,0x9c,0x00,0x10,0x48,0x68,0xea,0xea,0xad,0x00,0x10,0x29,0x0f,0x19,0x28,0x22,0x49,0xff,0x99,0x28,0x22,0x59,0x32,0x22,0x39,0x28,0x22,0x99,0x2d,0x22,0xc8,0xc0,0x05,0x90,0xc5,0xc2,0xad,0x27,0x22,0x39,0x04,0xe5,0xf0,0x15,0xb9,0x2d,0x22,0xc9,0x04,0xd0,0x0e,0xb9,0x28,0x22,0xc9,0x0c,0xd0,0x07,0xa9,0x80,0x85,0xe7,0x6c,0x84,0x22,0xc8,0xc0,0x05,0x90,0xde,0x60
};
static unsigned startup_syscard_length(uint8_t op)
{
    switch (op) {
    case 0xa9: case 0x29: case 0x49: case 0xc0: case 0xc9: case 0x85:
    case 0x90: case 0xf0: case 0xd0: return 2;
    case 0x8d: case 0xb9: case 0x99: case 0xad: case 0x9c: case 0x19:
    case 0x59: case 0x39: case 0x6c: return 3;
    case 0xc2: case 0x48: case 0x68: case 0xea: case 0x0a: case 0xc8:
    case 0x60: return 1;
    default: return 0;
    }
}
static bool startup_syscard_pc(TheronV1SceneColdHost *h)
{
    uint16_t pc=h->cpu.pc;
    if (pc==0xe063) return true;
    if (pc>=0xe49a && pc<=0xe503) {
        unsigned i=0;
        while (i<sizeof startup_syscard_code) {
            if (pc==0xe49au+i) return true;
            unsigned n=startup_syscard_length(startup_syscard_code[i]);
            if (!n) return false;
            i+=n;
        }
    }
    uint8_t region;
    if (!theron_v1_scene_cold_bus_read(&h->bus,0x45c5,&region)) return false;
    bool us=region==0xbc;
    return pc==(us ? 0x4b32 : 0x4b97) || pc==(us ? 0x4b35 : 0x4b9a) ||
        pc==(us ? 0x4b38 : 0x4b9d) || pc==(us ? 0x4b3a : 0x4b9f) ||
        pc==(us ? 0x4b41 : 0x4ba6) || pc==(us ? 0x4b44 : 0x4ba9) || pc==(us ? 0x4b47 : 0x4bac) ||
        (pc>=(us ? 0x4b49 : 0x4bae) && pc<=(us ? 0x4b4c : 0x4bb1));
}
static TheronV1ColdHostResult startup_syscard_step(TheronV1SceneColdHost *h,unsigned *cycles)
{
    TheronV1SceneColdMappedBus *b=&h->bus;
    TheronV1ColdCpu c=h->cpu;
    uint8_t region,v,lo,hi;
    if ((c.p&0x20u) || !theron_v1_scene_cold_bus_read(b,0x45c5,&region) ||
        !startup_syscard_pc(h)) return THERON_COLD_HOST_INVALID;
    bool us=region==0xbc;
    static const uint8_t caller[]={0x20,0x83,0x47,0x20,0x63,0xe0,0xad,0x28,0x22,0xf0,0xf5,0x60};
    for (unsigned i=0;i<sizeof caller;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)((us ? 0x4b2fu : 0x4b94u)+i),&v) ||
            v!=caller[i]) return THERON_COLD_HOST_INVALID;
    static const uint8_t pad_masks[]={1,2,4,8,16};
    if (b->storage.system_rom &&
        (memcmp(b->storage.system_rom+0x504,pad_masks,sizeof pad_masks) ||
         b->storage.system_rom[0x63]!=0x4c || b->storage.system_rom[0x64]!=0x9a ||
         b->storage.system_rom[0x65]!=0xe4 ||
         memcmp(b->storage.system_rom+0x49a,startup_syscard_code,sizeof startup_syscard_code)))
        return THERON_COLD_HOST_INVALID;
    unsigned n=0;
    if (c.pc==(us ? 0x4b32 : 0x4b97) || c.pc==(us ? 0x4b41 : 0x4ba6)) {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8)) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)ret))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=0xe063; n=7;
    } else if (c.pc==0xe063) {
        c.pc=0xe49a; n=4; /* JMP $E49A */
    } else if (c.pc==(us ? 0x4b35 : 0x4b9a) || c.pc==(us ? 0x4b44 : 0x4ba9)) {
        if (!theron_v1_scene_cold_bus_read(b,0x2228,&c.a)) return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=3; n=5;
    } else if (c.pc==(us ? 0x4b47 : 0x4bac)) {
        bool take=!(c.p&2u);
        c.pc=take ? (us ? 0x4b3b : 0x4ba0) : (uint16_t)(c.pc+2u); n=take ? 4 : 2;
    } else if (c.pc==(us ? 0x4b38 : 0x4b9d)) {
        bool take=(c.p&2u)!=0;
        c.pc=take ? (us ? 0x4b2f : 0x4b94) : (uint16_t)(c.pc+2u); n=take ? 4 : 2;
    } else if (c.pc>=(us ? 0x4b49 : 0x4bae) && c.pc<=(us ? 0x4b4b : 0x4bb0)) {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&v)) return THERON_COLD_HOST_INVALID;
        ++c.sp;
        if (c.pc==(us ? 0x4b49 : 0x4bae)) c.y=v;
        else if (c.pc==(us ? 0x4b4a : 0x4baf)) c.x=v;
        else c.a=v;
        startup_nz(&c,v); ++c.pc; n=4;
    } else if (c.pc==(us ? 0x4b3a : 0x4b9f) || c.pc==(us ? 0x4b4c : 0x4bb1)) {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            (uint16_t)(lo|((uint16_t)hi<<8))!=(c.pc==(us ? 0x4b4c : 0x4bb1) ?
                (us ? 0x4925u : 0x494du) : (us ? 0x4922u : 0x494au)))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7;
    } else {
        if (c.pc<0xe49a || c.pc>0xe503) return THERON_COLD_HOST_INVALID;
        unsigned i=c.pc-0xe49au;
        uint8_t op=startup_syscard_code[i];
        if (op==0x6c) return THERON_COLD_HOST_BOUNDARY;
        unsigned len=startup_syscard_length(op);
        uint16_t addr=len==3 ? (uint16_t)(startup_syscard_code[i+1u]|
            ((uint16_t)startup_syscard_code[i+2u]<<8)) : 0;
        uint8_t imm=len==2 ? startup_syscard_code[i+1u] : 0;
        uint16_t next=(uint16_t)(c.pc+len);
        switch (op) {
        case 0xa9: c.a=imm; startup_nz(&c,c.a); n=2; break;
        case 0xc2: c.y=0; n=2; break; /* CLY preserves flags */
        case 0x8d: case 0x99: case 0x9c:
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(addr+(op==0x99 ? c.y : 0u)),
                    op==0x9c ? 0 : c.a)) return THERON_COLD_HOST_INVALID;
            n=5; break;
        case 0xad: case 0xb9: case 0x19: case 0x59: case 0x39:
            if (addr==0xe504 && op==0x39) {
                if (c.y>=sizeof pad_masks) return THERON_COLD_HOST_INVALID;
                v=pad_masks[c.y];
            } else if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(addr+(op==0xad ? 0u : c.y)),&v))
                return THERON_COLD_HOST_INVALID;
            c.a=op==0xad || op==0xb9 ? v : op==0x19 ? (uint8_t)(c.a|v) :
                op==0x59 ? (uint8_t)(c.a^v) : (uint8_t)(c.a&v);
            startup_nz(&c,c.a); n=5; break;
        case 0x29: case 0x49:
            c.a=op==0x29 ? (uint8_t)(c.a&imm) : (uint8_t)(c.a^imm);
            startup_nz(&c,c.a); n=2; break;
        case 0x85:
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|imm),c.a))
                return THERON_COLD_HOST_INVALID;
            n=4; break;
        case 0x0a:
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1);
            startup_nz(&c,c.a); n=2; break;
        case 0xc8: ++c.y; startup_nz(&c,c.y); n=2; break;
        case 0xc0: case 0xc9: {
            uint8_t x=op==0xc0 ? c.y : c.a;
            c.p=(uint8_t)((c.p&~1u)|(x>=imm ? 1u : 0u));
            startup_nz(&c,(uint8_t)(x-imm)); n=2; break;
        }
        case 0x90: case 0xf0: case 0xd0: {
            bool take=op==0x90 ? !(c.p&1u) : op==0xf0 ? (c.p&2u)!=0 : !(c.p&2u);
            if (take) next=(uint16_t)(next+(int8_t)imm);
            n=take ? 4 : 2; break;
        }
        case 0x48:
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),c.a))
                return THERON_COLD_HOST_INVALID;
            --c.sp; n=3; break;
        case 0x68:
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&c.a))
                return THERON_COLD_HOST_INVALID;
            ++c.sp; startup_nz(&c,c.a); n=4; break;
        case 0xea: n=2; break;
        case 0x60:
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
                ((uint16_t)(lo|((uint16_t)hi<<8))!=(us ? 0x4b34u : 0x4b99u) &&
             (uint16_t)(lo|((uint16_t)hi<<8))!=(us ? 0x4b43u : 0x4ba8u)))
                return THERON_COLD_HOST_INVALID;
            c.sp=(uint8_t)(c.sp+2u); next=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
        default: return THERON_COLD_HOST_INVALID;
        }
        c.pc=next;
    }
    h->cpu=c; *cycles=n; return THERON_COLD_HOST_STEP;
}
static TheronV1ColdHostResult startup_negative_step(TheronV1SceneColdHost *h,
    unsigned *cycles)
{
    static const uint8_t call[]={0x20,0xc4,0x45,0x20,0xc7,0x42};
    static const uint8_t entry[]={0x20,0x21,0x4b,0x62,0x20,0x19,0x46};
    static const uint8_t write[]={0xad,0x5b,0x47,0x0a,0xaa,0xad,0x6c,0x47,
        0x9d,0x5c,0x47,0xe8,0xad,0x6d,0x47,0x9d,0x5c,0x47,0xee,0x5b,0x47,0x60};
    static const uint8_t entry_us[]={0x20,0xbc,0x4a,0x62,0x20,0x19,0x46};
    static const uint8_t table_code[]={0x0a,0x0a,0xa8,0xa9,0x3c,0x85,0x00,
        0xa9,0x46,0x85,0x01,0xb1,0x00,0x8d,0x68,0x47,0xc8,0xb1,0x00,
        0x8d,0x69,0x47,0xc8,0xb1,0x00,0x8d,0x48,0x47,0xc8,0xb1,0x00,
        0x8d,0x49,0x47,0x60};
    static const uint8_t table_call[]={0x62,0x20,0x19,0x46};
    static const uint8_t setup_code[]={0xa9,0x1e,0x8d,0x4c,0x47,0xa9,0x0f,0x8d,0x46,0x47,0xa9,0x0c,0x8d,0x47,0x47,0xa9,0x02,0x8d,0x50,0x47,0x20,0x9d,0x47};
    static const uint8_t setup_code_us[]={0xa9,0x1e,0x8d,0x4c,0x47,0xa9,0x0f,0x8d,0x46,0x47,0xa9,0x0c,0x8d,0x47,0x47,0xa9,0x02,0x8d,0x50,0x47,0x20,0x9e,0x47};
    static const uint8_t hardware_code[]={0xad,0x68,0x47,0x85,0x00,0xad,0x69,0x47,0x85,0x01,0xad,0x46,0x47,0x85,0x10,0xad,0x47,0x47,0x85,0x11,0xad,0x48,0x47,0x8d,0x4a,0x47,0xad,0x49,0x47,0x8d,0x4b,0x47,0xad,0x4c,0x47,0x4a,0x85,0x04,0x8d,0x4f,0x47,0xad,0x50,0x47,0x8d,0x51,0x47};
    static const uint8_t fetch_jp[]={0xc2,0xb1,0x00,0x85,0xf9,0xc8,0xb1,0x00,0x85,0xf8,0x60};
    static const uint8_t fetch_us[]={0xb2,0x00,0x85,0xf8,0x60};
    static const uint8_t next_jp[]={0x9c,0x96,0x48,0x44,0xc1};
    static const uint8_t next_us[]={0x9c,0x72,0x48,0x44,0xc8};
    static const uint8_t dispatch_jp[]={0x20,0x59,0x48,0x90,0xf9,0x20,0x3d,0x48,0xd0,0x01,0x60};
    static const uint8_t dispatch_us[]={0x20,0x47,0x48,0x90,0xf9,0x20,0x35,0x48,0xd0,0x01,0x60};
    static const uint8_t check_jp[]={0xa5,0xf8,0xc9,0x4f,0xd0,0x0d,0xa5,0xf9,0xc9,0x81,0xd0,0x07};
    static const uint8_t check_us[]={0xa5,0xf8,0xc9,0x04,0xd0,0x07};
    static const uint8_t zero_jp[]={0xa5,0xf8,0xd0,0x02,0xa5,0xf9,0x60};
    static const uint8_t zero_us[]={0xa5,0xf8,0x60};
    static const uint8_t sec_rts[]={0x38,0x60};
    static const uint8_t rts[]={0x60};
    static const uint8_t dispatch2[]={0x20,0x44,0x48,0x90,0xee,0x20,0x6e,0x48};
    static const uint8_t dispatch2_us[]={0x20,0x38,0x48,0x90,0xee,0x20,0x56,0x48};
    static const uint8_t check2[]={0xa5,0xf8,0xc9,0x8f,0xd0,0x0d,0xa5,0xf9,0xc9,0x81,0xd0,0x07};
    static const uint8_t check2_us[]={0xa5,0xf8,0xc9,0x01,0xd0,0x07};
    static const uint8_t loop3[]={0xa5,0xf8,0xc9,0x4e,0xd0,0xf8,0xa5,0xf9,0xc9,0x81,0xd0,0xf2};
    static const uint8_t loop3_us[]={0xa5,0xf8,0xc9,0x02,0xd0,0xf8};
    static const uint8_t advance_jp[]={0x18,0xa5,0x00,0x69,0x02,0x85,0x00,0x90,0x02,0xe6,0x01,0x60};
    static const uint8_t advance_us[]={0xe6,0x00,0xd0,0x02,0xe6,0x01,0x60};
    static const uint8_t dma_jp[]={0x9c,0x96,0x48,0x44,0xb2,0x18,0x60};
    static const uint8_t dma_us[]={0x9c,0x72,0x48,0x44,0xcd,0x18,0x60};
    static const uint8_t carry_loop[]={0x90,0xe9};
    static const uint8_t format[]={0x44,0x02,0x38,0x60,0xa9,0x0c,0x85,0xf8,
        0xa9,0x43,0x85,0xf9,0x20,0x48,0xe0,0x20,0x6f,0x47};
    TheronV1SceneColdMappedBus *b=&h->bus;
    TheronV1ColdCpu c=h->cpu;
    uint8_t v,lo,hi;
    if (!theron_v1_scene_cold_bus_read(b,0x45c5,&v)) return THERON_COLD_HOST_INVALID;
    bool us=v==0xbc;
    if (c.pc>=0x4300u && c.pc<=0x430bu) {
        static const uint8_t second[]={0xa9,0x0c,0x85,0xf8,0xa9,0x43,
            0x85,0xf9,0x20,0x48,0xe0,0x60};
        for (unsigned i=0;i<sizeof second;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4300u+i),&v) || v!=second[i])
                return THERON_COLD_HOST_INVALID;
    }

    struct { uint16_t at; const uint8_t *data; unsigned size; } blocks[]={
        {0x412a,call,sizeof call},{0x45c4,us ? entry_us : entry,sizeof entry},
        {us ? 0x4abc : 0x4b21,write,sizeof write},{0x4619,table_code,sizeof table_code},
        {0x45c7,table_call,sizeof table_call},{0x465c,us ? setup_code_us : setup_code,sizeof setup_code},
        {us ? 0x479e : 0x479d,hardware_code,35},
        {0x47c0,hardware_code+35,us ? 0u : 1u},{0x47c1,hardware_code+36,11},
        {0x47cc,us ? next_us : next_jp,sizeof next_jp},
        {us ? 0x4799 : 0x4792,us ? fetch_us : fetch_jp,us ? sizeof fetch_us : sizeof fetch_jp},
        {0x47dc,us ? dispatch2_us : dispatch2,sizeof dispatch2},
        {us ? 0x4838 : 0x4844,us ? check2_us : check2,us ? sizeof check2_us : sizeof check2},
        {us ? 0x4845 : 0x4857,sec_rts,sizeof sec_rts},
        {us ? 0x4856 : 0x486e,us ? loop3_us : loop3,us ? sizeof loop3_us : sizeof loop3},
        {us ? 0x482e : 0x4831,us ? advance_us : advance_jp,us ? sizeof advance_us : sizeof advance_jp},
        {us ? 0x485c : 0x487a,us ? dma_us : dma_jp,sizeof dma_jp},
        {0x47e4,carry_loop,sizeof carry_loop},{0x4673,rts,sizeof rts},{0x47d1,us ? dispatch_us : dispatch_jp,sizeof dispatch_jp},
        {us ? 0x4847 : 0x4859,us ? check_us : check_jp,us ? sizeof check_us : sizeof check_jp},
        {us ? 0x4854 : 0x486c,sec_rts,sizeof sec_rts},
        {us ? 0x4835 : 0x483d,us ? zero_us : zero_jp,us ? sizeof zero_us : sizeof zero_jp},
        {0x42ee,format,sizeof format}};
    for (unsigned j=0;j<sizeof blocks/sizeof blocks[0];j++)
        for (unsigned i=0;i<blocks[j].size;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(blocks[j].at+i),&v) ||
                v!=blocks[j].data[i]) return THERON_COLD_HOST_INVALID;
    if (us && c.pc>=0x4abc && c.pc<=0x4ad1) c.pc+=0x65;
    unsigned n=0;
    if (us && c.pc==0x479d) {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            lo!=0xd0 || hi!=0x47) return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x47d1; h->cpu=c; *cycles=7;
        return THERON_COLD_HOST_STEP;
    }
    if (us && (c.pc==0x4799 || c.pc==0x479b)) {
        if (c.pc==0x4799) {
            if (!theron_v1_scene_cold_bus_read(b,0x2000,&lo) ||
                !theron_v1_scene_cold_bus_read(b,0x2001,&hi) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)((uint16_t)hi<<8|lo),&c.a))
                return THERON_COLD_HOST_INVALID;
            startup_nz(&c,c.a); n=7;
        } else {
            if (!theron_v1_scene_cold_bus_write(b,0x20f8,c.a)) return THERON_COLD_HOST_INVALID;
            n=4;
        }
        c.pc+=2; h->cpu=c; *cycles=n; return THERON_COLD_HOST_STEP;
    }
    if (us && c.pc>=0x479e && c.pc<=0x47c0) --c.pc;
    switch (c.pc) {
    case 0x412a: case 0x45c4: case 0x45c8: case 0x45cb: case 0x42ee: {
        uint16_t ret=c.pc==0x412a ? 0x412c : c.pc==0x45c4 ? 0x45c6 : c.pc==0x45c8 ? 0x45ca : c.pc==0x45cb ? 0x45cd : 0x42ef;
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8)) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)ret))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u);
        c.pc=c.pc==0x412a ? 0x45c4 : c.pc==0x45c4 ? (us ? 0x4abc : 0x4b21) : c.pc==0x45c8 ? 0x4619 : c.pc==0x45cb ? 0x465c : 0x42f2;
        n=8; /* HuC6280 BSR takes 8 cycles, JSR takes 7. */
        if (ret!=0x42ef) n=7;
        break;
    }
    case 0x465c: c.a=0x1e; startup_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x465e: if (!theron_v1_scene_cold_bus_write(b,0x474c,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=3; n=5; break;
    case 0x4661: c.a=0x0f; startup_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4663: if (!theron_v1_scene_cold_bus_write(b,0x4746,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=3; n=5; break;
    case 0x4666: c.a=0x0c; startup_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4668: if (!theron_v1_scene_cold_bus_write(b,0x4747,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=3; n=5; break;
    case 0x466b: c.a=0x02; startup_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x466d: if (!theron_v1_scene_cold_bus_write(b,0x4750,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=3; n=5; break;
    case 0x4670: if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),0x46) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),0x72))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=0x479d; n=7; break;
    case 0x479d: if (!theron_v1_scene_cold_bus_read(b,0x4768,&c.a)) return THERON_COLD_HOST_INVALID; startup_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x47a0: if (!theron_v1_scene_cold_bus_write(b,0x2000,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=2; n=4; break;
    case 0x47a2: if (!theron_v1_scene_cold_bus_read(b,0x4769,&c.a)) return THERON_COLD_HOST_INVALID; startup_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x47a5: if (!theron_v1_scene_cold_bus_write(b,0x2001,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=2; n=4; break;
    case 0x47a7: if (!theron_v1_scene_cold_bus_read(b,0x4746,&c.a)) return THERON_COLD_HOST_INVALID; startup_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x47aa: if (!theron_v1_scene_cold_bus_write(b,0x2010,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=2; n=4; break;
    case 0x47ac: if (!theron_v1_scene_cold_bus_read(b,0x4747,&c.a)) return THERON_COLD_HOST_INVALID; startup_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x47af: if (!theron_v1_scene_cold_bus_write(b,0x2011,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=2; n=4; break;
    case 0x47b1: if (!theron_v1_scene_cold_bus_read(b,0x4748,&c.a)) return THERON_COLD_HOST_INVALID; startup_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x47b4: if (!theron_v1_scene_cold_bus_write(b,0x474a,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=3; n=5; break;
    case 0x47b7: if (!theron_v1_scene_cold_bus_read(b,0x4749,&c.a)) return THERON_COLD_HOST_INVALID; startup_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x47ba: if (!theron_v1_scene_cold_bus_write(b,0x474b,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=3; n=5; break;
    case 0x47bd: if (!theron_v1_scene_cold_bus_read(b,0x474c,&c.a)) return THERON_COLD_HOST_INVALID; startup_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x47c0: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; startup_nz(&c,c.a); ++c.pc; n=2; break;
    case 0x47c1: if (!theron_v1_scene_cold_bus_write(b,0x2004,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=2; n=4; break;
    case 0x47c3: if (!theron_v1_scene_cold_bus_write(b,0x474f,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=3; n=5; break;
    case 0x47c6: if (!theron_v1_scene_cold_bus_read(b,0x4750,&c.a)) return THERON_COLD_HOST_INVALID; startup_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x47c9: if (!theron_v1_scene_cold_bus_write(b,0x4751,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=3; n=5; break;
    case 0x487a: case 0x485c:
        if (!theron_v1_scene_cold_bus_write(b,us ? 0x4872 : 0x4896,0))
            return THERON_COLD_HOST_INVALID;
        c.pc+=3; n=5; break;
    case 0x487d: {
        uint16_t ret=us ? 0x4860 : 0x487e;
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8)) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)ret))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=us ? 0x482e : 0x4831; n=8; break;
    }
    case 0x4831: /* JP CLC. US $4831 is an operand. */
        c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x4832: /* JP LDA $00; US INC $01 */
        if (!us) {
            if (!theron_v1_scene_cold_bus_read(b,0x2000,&c.a)) return THERON_COLD_HOST_INVALID;
            startup_nz(&c,c.a); c.pc+=2; n=4; break;
        }
        if (!theron_v1_scene_cold_bus_read(b,0x2001,&v)) return THERON_COLD_HOST_INVALID;
        ++v;
        if (!theron_v1_scene_cold_bus_write(b,0x2001,v)) return THERON_COLD_HOST_INVALID;
        startup_nz(&c,v); c.pc+=2; n=6; break;
    case 0x4830: {
        c.pc=(c.p&2u) ? 0x4832 : 0x4834; n=(c.p&2u) ? 2 : 4; break;
    }
    case 0x482e: {
        uint16_t addr=(c.pc==0x483a || c.pc==0x4832) ? 0x2001 : 0x2000;
        if (!theron_v1_scene_cold_bus_read(b,addr,&v)) return THERON_COLD_HOST_INVALID;
        ++v;
        if (!theron_v1_scene_cold_bus_write(b,addr,v)) return THERON_COLD_HOST_INVALID;
        startup_nz(&c,v); c.pc+=2; n=6; break;
    }
    case 0x4834:
        if (us) { /* US RTS */
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
                hi!=0x48 || (lo!=0x60 && lo!=0x51 && lo!=0x6f)) return THERON_COLD_HOST_INVALID;
            c.sp=(uint8_t)(c.sp+2u); c.pc=lo==0x60 ? 0x4861 : lo==0x6f ? 0x4870 : 0x4852; n=7; break;
        }
        if (c.p&0x28u) return THERON_COLD_HOST_INVALID;
        { unsigned sum=(unsigned)c.a+2u+(c.p&1u); uint8_t result=(uint8_t)sum;
          bool ov=((~(c.a^2u)&(c.a^result)&0x80u)!=0);
          c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|(ov ? 0x40u : 0u));
          c.a=result; startup_nz(&c,c.a); c.pc+=2; n=2; break; }
    case 0x4836:
        if (!theron_v1_scene_cold_bus_write(b,0x2000,c.a)) return THERON_COLD_HOST_INVALID;
        c.pc+=2; n=4; break;
    case 0x4838: /* JP BCC; US is a separate comparison entry. */
        if (us) goto check2_us_entry;
        c.pc=(c.p&1u) ? 0x483a : 0x483c; n=(c.p&1u) ? 2 : 4; break;
    case 0x483c: /* JP RTS */
        if (us) goto check2_us_branch;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            hi!=0x48 || (lo!=0x7e && lo!=0x69 && lo!=0x93)) return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=lo==0x7e ? 0x487f : lo==0x93 ? 0x4894 : 0x486a; n=7; break;
    case 0x487f: c.p&=(uint8_t)~1u; ++c.pc; n=2; break; /* CLC */
    case 0x4880: case 0x4862: {
        uint16_t ret=us ? 0x47e3 : 0x47e3;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            (uint16_t)(lo|((uint16_t)hi<<8))!=ret) return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x47e4; n=7; break;
    }
    case 0x47e4:
        c.pc=(c.p&1u) ? 0x47e6 : 0x47cf; n=(c.p&1u) ? 2 : 4; break;
    case 0x47dc: case 0x47e1: {
        uint16_t ret=c.pc==0x47dc ? 0x47de : 0x47e3;
        uint16_t target=c.pc==0x47dc ? (us ? 0x4838 : 0x4844) : (us ? 0x4856 : 0x486e);
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8)) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)ret))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=target; n=7; break;
    }
    case 0x47df: {
        bool take=!(c.p&1u); c.pc=take ? 0x47cf : 0x47e1; n=take ? 4 : 2; break;
    }
    case 0x4844: case 0x484a: case 0x486e: case 0x4874: case 0x4856:
    check2_us_entry:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|
            ((c.pc==0x484a || c.pc==0x4874) ? 0xf9u : 0xf8u)),&c.a)) return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x4846: case 0x484c: case 0x483a: case 0x4870: case 0x4876: case 0x4858: {
        if (c.pc==0x483a && !us) {
            if (!theron_v1_scene_cold_bus_read(b,0x2001,&v)) return THERON_COLD_HOST_INVALID;
            ++v;
            if (!theron_v1_scene_cold_bus_write(b,0x2001,v)) return THERON_COLD_HOST_INVALID;
            startup_nz(&c,v); c.pc+=2; n=6; break;
        }
        if ((c.pc==0x4858 && !us) || (c.pc==0x4846 && us)) {
            uint8_t rlo,rhi;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&rlo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&rhi) ||
                rlo!=0xde || rhi!=0x47) return THERON_COLD_HOST_INVALID;
            c.sp=(uint8_t)(c.sp+2u); c.pc=0x47df; n=7; break;
        }
        uint8_t value=c.pc==0x4846 ? 0x8f : c.pc==0x483a ? 1 :
            c.pc==0x4870 ? 0x4e : c.pc==0x4858 ? 2 : 0x81;
        uint8_t diff=(uint8_t)(c.a-value);
        c.p=(uint8_t)((c.p&~1u)|(c.a>=value ? 1u : 0u));
        startup_nz(&c,diff); c.pc+=2; n=2; break;
    }
    case 0x4848: case 0x484e: case 0x4872: case 0x4878: case 0x485a: {
    check2_us_branch: ;
        bool take=!(c.p&2u);
        uint16_t target=c.pc==0x4848 ? 0x4857 : c.pc==0x484e ? 0x4857 :
            c.pc==0x483c ? 0x4845 : c.pc==0x4872 ? 0x486c :
            c.pc==0x4878 ? 0x486c : 0x4854;
        /* The two $486E polling branches loop to their own entry. */
        if (c.pc==0x4872 || c.pc==0x4878 || c.pc==0x485a)
            target=us ? 0x4856 : 0x486e;
        c.pc=take ? target : (uint16_t)(c.pc+2u); n=take ? 4 : 2; break;
    }
    case 0x4857: case 0x4845: c.p|=1u; ++c.pc; n=2; break;
    case 0x47d1: case 0x47d6: {
        uint16_t ret=c.pc==0x47d1 ? 0x47d3 : 0x47d8;
        uint16_t target=c.pc==0x47d1 ? (us ? 0x4847 : 0x4859) : (us ? 0x4835 : 0x483d);
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8)) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)ret))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=target; n=7; break;
    }
    case 0x47d4: {
        bool take=!(c.p&1u); c.pc=take ? 0x47cf : 0x47d6; n=take ? 4 : 2; break;
    }
    case 0x47d9: {
        bool take=!(c.p&2u); c.pc=take ? 0x47dc : 0x47db; n=take ? 4 : 2; break;
    }
    case 0x4859: case 0x485f: case 0x4847: case 0x483d: case 0x4841: case 0x4835:
        if (us && c.pc==0x485f) {
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),0x48) ||
                !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),0x60))
                return THERON_COLD_HOST_INVALID;
            c.sp=(uint8_t)(c.sp-2u); c.pc=0x482e; n=8; break;
        }
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|
            ((c.pc==0x485f || c.pc==0x4841) ? 0xf9u : 0xf8u)),&c.a)) return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x485b: case 0x4861: case 0x4849: {
        if (us && c.pc==0x4861) { c.p&=(uint8_t)~1u; ++c.pc; n=2; break; }
        uint8_t value=c.pc==0x485b ? 0x4f : c.pc==0x4861 ? 0x81 : 0x04;
        uint8_t diff=(uint8_t)(c.a-value);
        c.p=(uint8_t)((c.p&~1u)|(c.a>=value ? 1u : 0u));
        startup_nz(&c,diff); c.pc+=2; n=2; break;
    }
    case 0x485d: case 0x4863: case 0x484b: case 0x483f: {
        bool take=!(c.p&2u);
        uint16_t next=(uint16_t)(c.pc+2u);
        uint8_t offset=c.pc==0x485d ? 0x0d : c.pc==0x483f ? 0x02 : 0x07;
        c.pc=(uint16_t)(next+(take ? offset : 0u)); n=take ? 4 : 2; break;
    }
    case 0x486c: case 0x4854:
        c.p|=1u; ++c.pc; n=2; break; /* SEC */
    case 0x486d: case 0x4855: case 0x4843: case 0x4837: case 0x47db: case 0x4673: {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
            return THERON_COLD_HOST_INVALID;
        uint16_t ret=(uint16_t)(lo|((uint16_t)hi<<8));
        if ((c.pc==0x486d || c.pc==0x4855) && ret!=0x47d3 && ret!=0x47e8) return THERON_COLD_HOST_INVALID;
        if ((c.pc==0x4843 || c.pc==0x4837) && ret!=0x47d8) return THERON_COLD_HOST_INVALID;
        if (c.pc==0x47db && ret!=0x4672) return THERON_COLD_HOST_INVALID;
        if (c.pc==0x4673 && ret!=0x45cd) return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(ret+1u); n=7; break;
    }
    case 0x47cc:
        if (!theron_v1_scene_cold_bus_write(b,us ? 0x4872 : 0x4896,0))
            return THERON_COLD_HOST_INVALID;
        c.pc+=3; n=5; break;
    case 0x47cf:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),0x47) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),0xd0))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp-2u); c.pc=us ? 0x4799 : 0x4792; n=8; break;
    case 0x4792: c.y=0; ++c.pc; n=2; break; /* CLY preserves flags */
    case 0x4793: case 0x4798: {
        if (!theron_v1_scene_cold_bus_read(b,0x2000,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x2001,&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(((uint16_t)hi<<8|lo)+
                (us ? 0u : c.y)),&c.a)) return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 0x4795: case 0x479a:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|
            (c.pc==0x4795 ? 0xf9u : 0xf8u)),c.a)) return THERON_COLD_HOST_INVALID;
        c.pc+=2; n=4; break;
    case 0x4797: ++c.y; startup_nz(&c,c.y); ++c.pc; n=2; break;
    case 0x479c:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            lo!=0xd0 || hi!=0x47) return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x47d1; n=7; break;
    case 0x45c7: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
    case 0x4619: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1); startup_nz(&c,c.a); ++c.pc; n=2; break;
    case 0x461a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1); startup_nz(&c,c.a); ++c.pc; n=2; break;
    case 0x461b: c.y=c.a; startup_nz(&c,c.y); ++c.pc; n=2; break;
    case 0x461c: c.a=0x3c; startup_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x461e: if (!theron_v1_scene_cold_bus_write(b,0x2000,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=2; n=4; break;
    case 0x4620: c.a=0x46; startup_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4622: if (!theron_v1_scene_cold_bus_write(b,0x2001,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=2; n=4; break;
    case 0x4624: if (!theron_v1_scene_cold_bus_read(b,0x2000,&lo) || !theron_v1_scene_cold_bus_read(b,0x2001,&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(((uint16_t)hi<<8|lo)+c.y),&c.a))
            return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4626: if (!theron_v1_scene_cold_bus_write(b,0x4768,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=3; n=5; break;
    case 0x4629: ++c.y; startup_nz(&c,c.y); ++c.pc; n=2; break;
    case 0x462a: if (!theron_v1_scene_cold_bus_read(b,0x2000,&lo) || !theron_v1_scene_cold_bus_read(b,0x2001,&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(((uint16_t)hi<<8|lo)+c.y),&c.a))
            return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x462c: if (!theron_v1_scene_cold_bus_write(b,0x4769,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=3; n=5; break;
    case 0x462f: ++c.y; startup_nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4630: if (!theron_v1_scene_cold_bus_read(b,0x2000,&lo) || !theron_v1_scene_cold_bus_read(b,0x2001,&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(((uint16_t)hi<<8|lo)+c.y),&c.a))
            return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4632: if (!theron_v1_scene_cold_bus_write(b,0x4748,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=3; n=5; break;
    case 0x4635: ++c.y; startup_nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4636: if (!theron_v1_scene_cold_bus_read(b,0x2000,&lo) || !theron_v1_scene_cold_bus_read(b,0x2001,&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(((uint16_t)hi<<8|lo)+c.y),&c.a))
            return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4638: if (!theron_v1_scene_cold_bus_write(b,0x4749,c.a)) return THERON_COLD_HOST_INVALID; c.pc+=3; n=5; break;
    case 0x463b: if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            lo!=0xca || hi!=0x45) return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    case 0x4b21: case 0x4b26: case 0x4b2d:
        if (!theron_v1_scene_cold_bus_read(b,c.pc==0x4b21 ? 0x475b :
            c.pc==0x4b26 ? 0x476c : 0x476d,&c.a)) return THERON_COLD_HOST_INVALID;
        startup_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x4b24:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1);
        startup_nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4b25:
        c.x=c.a; startup_nz(&c,c.x); ++c.pc; n=2; break;
    case 0x4b29: case 0x4b30:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x475cu+c.x),c.a))
            return THERON_COLD_HOST_INVALID;
        c.pc+=3; n=5; break;
    case 0x4b2c:
        ++c.x; startup_nz(&c,c.x); ++c.pc; n=2; break;
    case 0x4b33:
        if (!theron_v1_scene_cold_bus_read(b,0x475b,&v)) return THERON_COLD_HOST_INVALID;
        ++v;
        if (!theron_v1_scene_cold_bus_write(b,0x475b,v)) return THERON_COLD_HOST_INVALID;
        startup_nz(&c,v); c.pc+=3; n=7; break;
    case 0x4b36:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            lo!=0xc6 || hi!=0x45) return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    case 0x42fa: case 0x42fd: case 0x4308: {
        /* $42FA JSR BM_FORMAT, then $42FD JSR $476F. */
        uint16_t ret=c.pc==0x42fa ? 0x42fcu : c.pc==0x42fd ? 0x42ffu : 0x430au;
        uint8_t sp=c.sp;
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|sp),(uint8_t)(ret>>8)) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(sp-1u)),(uint8_t)ret))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(sp-2u);
        if (c.pc==0x42fd) {
            uint8_t v;
            if (!theron_v1_scene_cold_bus_read(b,0x42ff,&v) || v!=0x47)
                return THERON_COLD_HOST_INVALID;
            c.pc=0x476f; n=7; break;
        }
        c.pc=0xe048;
        h->external_target=0xe048; h->external_resume=(uint16_t)(ret+1u);
        h->external_sp=sp; h->waiting=true; n=7; break;
    }
    case 0x4300: case 0x4304:
        c.a=c.pc==0x4300 ? 0x0c : 0x43;
        startup_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4302:
        if (!theron_v1_scene_cold_bus_write(b,0x20f8,c.a))
            return THERON_COLD_HOST_INVALID;
        c.pc+=2; n=4; break;
    case 0x4306:
        if (!theron_v1_scene_cold_bus_write(b,0x20f9,c.a)) return THERON_COLD_HOST_INVALID;
        c.pc+=2; n=4; break;
    case 0x42f0: c.p|=1u; ++c.pc; n=2; break;
    case 0x42f1: case 0x430b:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
            return THERON_COLD_HOST_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    case 0x42f2: case 0x42f6:
        c.a=c.pc==0x42f2 ? 0x0c : 0x43;
        startup_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x42f4: case 0x42f8:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0x42f4 ? 0x20f8 : 0x20f9,c.a))
            return THERON_COLD_HOST_INVALID;
        c.pc+=2; n=4; break;
    default: return THERON_COLD_HOST_BOUNDARY;
    }
    if (us && c.pc>=0x4b21 && c.pc<=0x4b36) c.pc-=0x65;
    if (us && c.pc>=0x479d && c.pc<=0x47c0) ++c.pc;
    h->cpu=c; *cycles=n; return THERON_COLD_HOST_STEP;
}
bool theron_v1_cold_stage2_timed_bind(TheronV1ColdStage2Timed *t,
    TheronV1SceneColdHost *h,TheronV1HostAudioClockBridge *a)
{
    if (!t || !h || !h->bound || h->waiting || !h->bus.bound || h->cpu.pc!=0x4002u ||
        (h->cpu.p&0x28u) || h->bus.mpr[0]!=0xff || h->bus.mpr[1]!=0xf8 ||
        h->bus.mpr[2]!=0x80 || h->bus.mpr[7]!=0 || !a || !a->line || !a->audio || a->busy || a->faulted ||
        !theron_v1_host_line_clock_can_advance(a->line,0,0)) return false;
    TheronV1AdpcmSchedule probe=*a->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,0)!=THERON_V1_ADPCM_ADVANCE_OK) return false;
    *t=(TheronV1ColdStage2Timed){.host=h,.audio=a,.bound=true};
    return true;
}
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_step(
    TheronV1ColdStage2Timed *t,TheronV1CpuClockSpeed speed,uint64_t budget)
{
    if (!current(t)) return THERON_STAGE2_TIMED_INVALID;
    if (t->faulted || t->audio->faulted || t->audio->line->faulted) return THERON_STAGE2_TIMED_FAILED;
    if (t->busy || t->audio->busy || t->pending_master || t->service_wait) return THERON_STAGE2_TIMED_BLOCKED;
    if (t->audio->line->between_frames) return THERON_STAGE2_TIMED_FRAME;
    unsigned ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : speed==THERON_CPU_CLOCK_LOW ? 12u : 0u;
    if (!ratio) return THERON_STAGE2_TIMED_INVALID;
    /* TII at $4002/$4009/$4055 transfers 15/128/227 bytes.
     * The grouped $44E5/$44FB word loops take at most 14 cycles.
     * Other dispatched instructions take at most 8 cycles. */
    unsigned max=(t->startup_call_active && (t->host->cpu.pc==0x4789 || t->host->cpu.pc==0x478c)) ? 1534u :
        (t->startup_call_active && t->host->cpu.pc==0x4181) ? 2465u :
        (t->host->cpu.pc==0x4b61 || t->host->cpu.pc==0x4bc6) ? 401u :
        t->host->cpu.pc==0x4002 ? 107u : t->host->cpu.pc==0x4009 ? 785u :
        t->host->cpu.pc==0x4055 ? 1379u :
        (t->host->cpu.pc==0x44e5 || t->host->cpu.pc==0x44fb) ? 14u : 8u;
    TheronV1ColdStage2TimedResult ready=preflight(t,(uint64_t)max*ratio,budget);
    if (ready!=THERON_STAGE2_TIMED_READY) return ready;
    t->busy=true;
    unsigned cycles=0;
    TheronStage2DispatchResult r;
    if (t->host->cpu.pc==0x42d1 && !t->startup_call_active) {
        if (!theron_v1_cold_startup_call_bind(t->host,&t->host->bus,&t->host->cpu)) {
            t->faulted=true; t->busy=false; return THERON_STAGE2_TIMED_FAILED;
        }
        t->startup_call_active=true;
    }
    if (t->startup_call_active) {
        uint16_t pc=t->host->cpu.pc;
        if ((pc==0x4850 && !startup_post_draw_pc(t->host)) || pc==0x483e || startup_nested_pc(t->host,true) || startup_fill_entry_pc(t->host,true) || startup_us_row_pc(t->host,true) || pc==0xe4fb || pc==0x45ce) {
            t->busy=false; return THERON_STAGE2_TIMED_UNSUPPORTED;
        }
        TheronV1ColdHostResult hr;
        if (startup_us_row_pc(t->host,false)) {
            hr=startup_us_row_step(t->host,&cycles);
        } else if (startup_us_tile_pc(t->host,false)) {
            hr=startup_us_tile_step(t->host,&cycles);
        } else if (startup_fill_entry_pc(t->host,false)) {
            hr=startup_fill_entry_step(t->host,&cycles);
        } else if (startup_fill_call_pc(t->host,false)) {
            hr=startup_fill_call_step(t->host,&cycles);
        } else if (startup_fill_pc(t->host,false)) {
            hr=startup_fill_step(t->host,&cycles);
        } else if (startup_nested_pc(t->host,false)) {
            hr=startup_nested_step(t->host,&cycles);
        } else if (startup_graphics_save_pc(t->host)) {
            hr=startup_graphics_save_step(t->host,&cycles);
        } else if (startup_marker_return_pc(pc)) {
            hr=startup_marker_return_step(t->host,&cycles);
        } else if (startup_marker_pc(t->host)) {
            hr=startup_marker_step(t->host,&cycles);
        } else if (startup_post_draw_pc(t->host)) {
            hr=startup_post_draw_step(t->host,&cycles);
        } else if (startup_syscard_pc(t->host)) {
            hr=startup_syscard_step(t->host,&cycles);
        } else if (startup_format_delay_pc(pc)) {
            hr=startup_format_delay_step(t->host,&cycles);
        } else if (startup_draw_delay_pc(t->host)) {
            hr=startup_draw_delay_step(t->host,&cycles);
        } else if (startup_draw_pc(t->host)) {
            hr=startup_draw_step(t->host,&cycles);
        } else if (startup_negative_pc(pc) || (pc>=0x479e && pc<=0x47c0 && startup_negative_pc((uint16_t)(pc-1u)))) {
            hr=startup_negative_step(t->host,&cycles);
        } else if (pc==0x4125 || pc==0x4128 || pc==0x41ab || pc==0x4142) {
            hr=startup_boundary_step(t->host,&cycles);
            if (hr==THERON_COLD_HOST_STEP && t->host->cpu.pc==0x4050)
                t->startup_call_active=false;
        } else {
            if (!theron_v1_scene_cold_host_cycles(t->host,&cycles)) {
                t->faulted=true; t->busy=false; return THERON_STAGE2_TIMED_FAILED;
            }
            hr=theron_v1_scene_cold_host_step(t->host);
        }
        if (hr==THERON_COLD_HOST_BOUNDARY) {
            t->busy=false;
            return THERON_STAGE2_TIMED_UNSUPPORTED;
        }
        r=hr==THERON_COLD_HOST_STEP && t->host->waiting ? THERON_STAGE2_DISPATCH_SERVICE :
            hr==THERON_COLD_HOST_STEP ? THERON_STAGE2_DISPATCH_STEP :
            hr==THERON_COLD_HOST_EXTERNAL ? THERON_STAGE2_DISPATCH_SERVICE :
            THERON_STAGE2_DISPATCH_INVALID;
    } else r=theron_v1_cold_stage2_dispatch_step(
        &t->host->bus,&t->host->cpu,&cycles);
    if (r==THERON_STAGE2_DISPATCH_INVALID || cycles>max) {
        t->faulted=true; t->busy=false; return THERON_STAGE2_TIMED_FAILED;
    }
    if (r==THERON_STAGE2_DISPATCH_SERVICE) {
        t->service_wait=true; t->colors_wait_active=t->host->cpu.pc==0xe07b;
    }
    t->pending_master=(uint64_t)cycles*ratio;
    if (t->pending_master) ready=advance(t,budget);
    t->busy=false;
    if (ready!=THERON_STAGE2_TIMED_READY) return ready;
    if (r==THERON_STAGE2_DISPATCH_SERVICE) return THERON_STAGE2_TIMED_SERVICE;
    if (r==THERON_STAGE2_DISPATCH_UNSUPPORTED) return THERON_STAGE2_TIMED_UNSUPPORTED;
    return THERON_STAGE2_TIMED_STEP;
}
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_drain(
    TheronV1ColdStage2Timed *t,uint64_t budget)
{
    if (!current(t)) return THERON_STAGE2_TIMED_INVALID;
    if (t->faulted || t->audio->faulted || t->audio->line->faulted) return THERON_STAGE2_TIMED_FAILED;
    if (t->busy || t->audio->busy) return THERON_STAGE2_TIMED_BLOCKED;
    if (t->audio->line->between_frames) return THERON_STAGE2_TIMED_FRAME;
    TheronV1ColdStage2TimedResult r=preflight(t,t->pending_master,budget);
    if (r!=THERON_STAGE2_TIMED_READY || !t->pending_master) return r;
    t->busy=true; r=advance(t,budget); t->busy=false; return r;
}
bool theron_v1_cold_stage2_timed_next_frame(TheronV1ColdStage2Timed *t)
{
    return current(t) && !t->busy && !t->faulted &&
        theron_v1_host_audio_clock_next_frame(t->audio);
}
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_service_advance(
    TheronV1ColdStage2Timed *t,uint64_t ticks,uint64_t budget,uint64_t *used)
{
    if (!used) return THERON_STAGE2_TIMED_INVALID;
    *used=0;
    if (!current(t) || !t->service_wait || (t->cd_exec_active && !t->cd_exec_read_wait)) return THERON_STAGE2_TIMED_INVALID;
    if (t->faulted || t->audio->faulted || t->audio->line->faulted) return THERON_STAGE2_TIMED_FAILED;
    if (t->busy || t->audio->busy || t->pending_master) return THERON_STAGE2_TIMED_BLOCKED;
    if (t->audio->line->between_frames) return THERON_STAGE2_TIMED_FRAME;
    TheronV1ColdStage2TimedResult ready=preflight(t,ticks,budget);
    if (ready!=THERON_STAGE2_TIMED_READY) return ready;
    t->busy=true;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(t->audio,ticks,budget,used);
    t->busy=false;
    if (r==THERON_V1_CLOCK_BRIDGE_ADVANCED) return THERON_STAGE2_TIMED_READY;
    if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_STAGE2_TIMED_FRAME;
    t->faulted=true;
    return THERON_STAGE2_TIMED_FAILED;
}
bool theron_v1_cold_stage2_timed_resume(TheronV1ColdStage2Timed *t,
    const TheronV1ColdCpu *returned)
{
    if (!current(t) || t->busy || t->faulted || t->bm_active || t->startup_call_active || t->cd_exec_active || t->cd_prefix_phase || t->pending_master || !t->service_wait ||
        t->audio->line->between_frames || (t->host->cpu.pc!=0xe04e && t->host->cpu.pc!=0xe054) ||
        !theron_v1_cold_stage2_entry_resume(&t->host->bus,&t->host->cpu,returned)) return false;
    t->service_wait=false; t->colors_wait_active=false; return true;
}

TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_startup_service_begin(
    TheronV1ColdStage2Timed *t,TheronColdServiceSpeed speed,void *context)
{
    if (!current(t) || !speed) return THERON_STAGE2_TIMED_INVALID;
    if (t->faulted || t->audio->faulted || t->audio->line->faulted)
        return THERON_STAGE2_TIMED_FAILED;
    if (t->busy || t->audio->busy || t->pending_master || !t->service_wait ||
        !t->startup_call_active || t->startup_service_active)
        return THERON_STAGE2_TIMED_BLOCKED;
    if (t->audio->line->between_frames) return THERON_STAGE2_TIMED_FRAME;
    t->busy=true;
    TheronColdServiceResult r=theron_v1_cold_service_begin(
        &t->startup_service,t->host,speed,context);
    t->busy=false;
    if (r==THERON_COLD_SERVICE_UNSUPPORTED) return THERON_STAGE2_TIMED_UNSUPPORTED;
    if (r!=THERON_COLD_SERVICE_HIGH) {
        t->faulted=true; return THERON_STAGE2_TIMED_FAILED;
    }
    t->startup_service_active=true;
    return THERON_STAGE2_TIMED_WAIT;
}
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_startup_service_poll(
    TheronV1ColdStage2Timed *t)
{
    if (!current(t) || !t->startup_service_active || !t->service_wait)
        return THERON_STAGE2_TIMED_INVALID;
    if (t->faulted || t->audio->faulted || t->audio->line->faulted)
        return THERON_STAGE2_TIMED_FAILED;
    if (t->busy || t->audio->busy || t->pending_master) return THERON_STAGE2_TIMED_BLOCKED;
    if (t->audio->line->between_frames) return THERON_STAGE2_TIMED_FRAME;
    t->busy=true;
    TheronColdServiceResult r=theron_v1_cold_service_poll(&t->startup_service);
    t->busy=false;
    if (r==THERON_COLD_SERVICE_RETURNED) {
        t->startup_service=(TheronV1ColdService){0};
        t->startup_service_active=false; t->service_wait=false;
        return THERON_STAGE2_TIMED_READY;
    }
    if (r==THERON_COLD_SERVICE_HIGH || r==THERON_COLD_SERVICE_LOW)
        return THERON_STAGE2_TIMED_WAIT;
    t->faulted=true; return THERON_STAGE2_TIMED_FAILED;
}

TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_startup_wait_step(
    TheronV1ColdStage2Timed *t,TheronV1CpuClockSpeed speed,uint64_t budget,uint8_t *previous_p)
{
    if (!current(t) || !previous_p || speed!=THERON_CPU_CLOCK_HIGH ||
        !t->startup_service_active || !t->service_wait) return THERON_STAGE2_TIMED_INVALID;
    if (t->faulted || t->audio->faulted || t->audio->line->faulted)
        return THERON_STAGE2_TIMED_FAILED;
    if (t->busy || t->audio->busy) return THERON_STAGE2_TIMED_BLOCKED;
    if (t->audio->line->between_frames) return THERON_STAGE2_TIMED_FRAME;
    if (t->pending_master) {
        TheronV1ColdStage2TimedResult r=theron_v1_cold_stage2_timed_drain(t,budget);
        if (r!=THERON_STAGE2_TIMED_READY) return r;
    }
    if (t->startup_service.phase==THERON_COLD_SERVICE_RETURNED) {
        t->startup_service=(TheronV1ColdService){0};
        t->startup_service_active=false; t->service_wait=false;
        return THERON_STAGE2_TIMED_READY;
    }
    TheronV1ColdStage2TimedResult ready=preflight(t,24u,budget);
    if (ready!=THERON_STAGE2_TIMED_READY) return ready;
    t->busy=true;
    uint8_t p=t->host->cpu.p;
    unsigned cycles=0;
    TheronColdServiceResult r=theron_v1_cold_service_wait_step(&t->startup_service,&cycles);
    if (r!=THERON_COLD_SERVICE_HIGH && r!=THERON_COLD_SERVICE_LOW &&
        r!=THERON_COLD_SERVICE_RETURNED) {
        t->faulted=true; t->busy=false; return THERON_STAGE2_TIMED_FAILED;
    }
    *previous_p=p;
    t->pending_master=(uint64_t)cycles*3u;
    ready=advance(t,budget); t->busy=false;
    if (ready!=THERON_STAGE2_TIMED_READY) return ready;
    if (r==THERON_COLD_SERVICE_RETURNED) {
        t->startup_service=(TheronV1ColdService){0};
        t->startup_service_active=false; t->service_wait=false;
        return THERON_STAGE2_TIMED_READY;
    }
    return THERON_STAGE2_TIMED_STEP;
}

static TheronV1ColdStage2TimedResult bm_begin(
    TheronV1ColdStage2Timed *t,TheronColdServiceSpeed speed,void *context,bool deleting)
{
    if (!current(t) || !speed) return THERON_STAGE2_TIMED_INVALID;
    if (t->faulted || t->audio->faulted || t->audio->line->faulted)
        return THERON_STAGE2_TIMED_FAILED;
    if (t->busy || t->audio->busy || t->pending_master || t->bm_active ||
        !t->service_wait) return THERON_STAGE2_TIMED_BLOCKED;
    if (t->audio->line->between_frames) return THERON_STAGE2_TIMED_FRAME;
    if (t->startup_call_active) return THERON_STAGE2_TIMED_UNSUPPORTED;
    if (t->host->cpu.pc!=(deleting ? 0xe054u : 0xe04eu)) return THERON_STAGE2_TIMED_UNSUPPORTED;
    TheronV1ColdCpu entry=t->host->cpu;
    t->busy=true;
    TheronV1BmReadResult r=deleting ?
        theron_v1_syscard_bm_delete_empty_begin(
            &t->bm_read,&t->host->bus,&t->host->cpu,speed,context) :
        theron_v1_syscard_bm_read_empty_begin(
            &t->bm_read,&t->host->bus,&t->host->cpu,speed,context);
    t->busy=false;
    if (r==THERON_BM_READ_UNSUPPORTED) return THERON_STAGE2_TIMED_UNSUPPORTED;
    if (r!=THERON_BM_READ_HIGH) {
        t->faulted=true; return THERON_STAGE2_TIMED_FAILED;
    }
    t->bm_entry=entry; t->bm_active=true;
    return THERON_STAGE2_TIMED_WAIT;
}
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_bm_read_begin(
    TheronV1ColdStage2Timed *t,TheronColdServiceSpeed speed,void *context)
{ return bm_begin(t,speed,context,false); }

TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_bm_delete_begin(
    TheronV1ColdStage2Timed *t,TheronColdServiceSpeed speed,void *context)
{ return bm_begin(t,speed,context,true); }

static TheronV1ColdStage2TimedResult bm_advance(
    TheronV1ColdStage2Timed *t,uint64_t ticks,uint64_t budget,uint64_t *used,bool deleting)
{
    if (!used) return THERON_STAGE2_TIMED_INVALID;
    *used=0;
    if (!current(t) || !t->bm_active || t->bm_entry.pc!=(deleting ? 0xe054u : 0xe04eu))
        return THERON_STAGE2_TIMED_INVALID;
    return theron_v1_cold_stage2_timed_service_advance(t,ticks,budget,used);
}
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_bm_read_advance(
    TheronV1ColdStage2Timed *t,uint64_t ticks,uint64_t budget,uint64_t *used)
{ return bm_advance(t,ticks,budget,used,false); }

TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_bm_delete_advance(
    TheronV1ColdStage2Timed *t,uint64_t ticks,uint64_t budget,uint64_t *used)
{ return bm_advance(t,ticks,budget,used,true); }

static TheronV1ColdStage2TimedResult bm_poll(
    TheronV1ColdStage2Timed *t,bool deleting)
{
    if (!current(t) || !t->bm_active || !t->service_wait ||
        t->bm_entry.pc!=(deleting ? 0xe054u : 0xe04eu))
        return THERON_STAGE2_TIMED_INVALID;
    if (t->faulted || t->audio->faulted || t->audio->line->faulted)
        return THERON_STAGE2_TIMED_FAILED;
    if (t->busy || t->audio->busy || t->pending_master)
        return THERON_STAGE2_TIMED_BLOCKED;
    if (t->audio->line->between_frames) return THERON_STAGE2_TIMED_FRAME;
    t->busy=true;
    TheronV1BmReadResult r=theron_v1_syscard_bm_read_empty_poll(
        &t->bm_read,&t->host->cpu);
    if (r==THERON_BM_READ_RETURNED) {
        TheronV1ColdCpu returned=t->host->cpu, entry=t->bm_entry;
        if (!theron_v1_cold_stage2_entry_resume(&t->host->bus,&entry,&returned)) {
            t->faulted=true; t->busy=false; return THERON_STAGE2_TIMED_FAILED;
        }
        t->host->cpu=entry;
        t->bm_read=(TheronV1BmReadEmpty){0};
        t->bm_active=false; t->service_wait=false; t->busy=false;
        return THERON_STAGE2_TIMED_READY;
    }
    t->busy=false;
    if (r==THERON_BM_READ_HIGH || r==THERON_BM_READ_LOW)
        return THERON_STAGE2_TIMED_WAIT;
    t->faulted=true; return THERON_STAGE2_TIMED_FAILED;
}

TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_bm_read_poll(
    TheronV1ColdStage2Timed *t)
{ return bm_poll(t,false); }

TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_bm_delete_poll(
    TheronV1ColdStage2Timed *t)
{ return bm_poll(t,true); }

bool theron_v1_cold_stage2_timed_cd_resume(TheronV1ColdStage2Timed *t,
    const TheronV1ColdCpu *returned)
{
    if (!current(t) || t->busy || t->faulted || t->bm_active || t->cd_exec_active || t->cd_prefix_phase || t->pending_master ||
        !t->service_wait || t->audio->line->between_frames ||
        !theron_v1_cold_stage2_cd_resume(&t->host->bus,&t->host->cpu,returned))
        return false;
    t->service_wait=false;
    return true;
}

static bool exec_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned off,uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&x) &&
        theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&y) &&
        x==lo && y==hi;
}

TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_cd_exec_step(
    TheronV1ColdStage2Timed *t,TheronV1CpuClockSpeed speed,uint64_t budget)
{
    if (!current(t)) return THERON_STAGE2_TIMED_INVALID;
    if (t->faulted || t->audio->faulted || t->audio->line->faulted) return THERON_STAGE2_TIMED_FAILED;
    if (t->busy || t->audio->busy || t->pending_master || !t->service_wait ||
        t->bm_active || t->cd_prefix_phase) return THERON_STAGE2_TIMED_BLOCKED;
    if (t->audio->line->between_frames) return THERON_STAGE2_TIMED_FRAME;
    if (!t->cd_exec_active && t->host->cpu.pc!=0xe00fu) return THERON_STAGE2_TIMED_UNSUPPORTED;
    if (t->cd_exec_read_wait) return THERON_STAGE2_TIMED_SERVICE;
    if (t->cd_exec_handoff) {
        t->cd_exec_active=false; t->cd_exec_handoff=false; t->service_wait=false;
        return THERON_STAGE2_TIMED_HANDOFF;
    }
    unsigned ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : speed==THERON_CPU_CLOCK_LOW ? 12u : 0u;
    if (!ratio) return THERON_STAGE2_TIMED_INVALID;
    TheronV1ColdStage2TimedResult ready=preflight(t,8u*ratio,budget);
    if (ready!=THERON_STAGE2_TIMED_READY) return ready;
    t->busy=true;
    unsigned cycles=0;
    TheronV1CdExecResult r=theron_v1_syscard_cd_exec_step(&t->host->bus,&t->host->cpu,&cycles);
    if (r==THERON_CD_EXEC_INVALID || cycles>8u) {
        t->faulted=true; t->busy=false; return THERON_STAGE2_TIMED_FAILED;
    }
    t->cd_exec_active=true;
    if (r==THERON_CD_EXEC_READ) {
        t->cd_exec_read_wait=true; t->busy=false; return THERON_STAGE2_TIMED_SERVICE;
    }
    if (r==THERON_CD_EXEC_ERROR) {
        t->busy=false; return THERON_STAGE2_TIMED_UNSUPPORTED;
    }
    if (r==THERON_CD_EXEC_JUMP) t->cd_exec_handoff=true;
    t->pending_master=(uint64_t)cycles*ratio;
    if (t->pending_master) ready=advance(t,budget);
    t->busy=false;
    if (ready!=THERON_STAGE2_TIMED_READY) return ready;
    if (t->cd_exec_handoff) {
        t->cd_exec_active=false; t->cd_exec_handoff=false; t->service_wait=false;
        return THERON_STAGE2_TIMED_HANDOFF;
    }
    return THERON_STAGE2_TIMED_STEP;
}

bool theron_v1_cold_stage2_timed_cd_exec_read_resume(
    TheronV1ColdStage2Timed *t,const TheronV1ColdCpu *returned)
{
    if (!current(t) || !returned || t->busy || t->faulted || t->pending_master ||
        !t->service_wait || !t->cd_exec_active || !t->cd_exec_read_wait || t->cd_prefix_phase ||
        t->audio->line->between_frames || t->host->cpu.pc!=0xec05u ||
        t->host->bus.mpr[0]!=0xff || t->host->bus.mpr[1]!=0xf8 ||
        t->host->bus.mpr[2]!=0x80 || t->host->bus.mpr[7]!=0 ||
        returned->pc!=0xebf8u || returned->sp!=(uint8_t)(t->host->cpu.sp+2u) ||
        (returned->p&0x28u) ||
        !exec_frame(&t->host->bus,t->host->cpu.sp,0,0xf7,0xeb) ||
        !(exec_frame(&t->host->bus,t->host->cpu.sp,2,0xa6,0x40) ||
          theron_v1_syscard_cd_save_exec_frame(&t->host->bus,t->host->cpu.sp,2))) return false;
    t->host->cpu=*returned;
    t->cd_exec_read_wait=false;
    return true;
}

TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_cd_prefix_step(
    TheronV1ColdStage2Timed *t,TheronV1CpuClockSpeed speed,uint64_t budget)
{
    if (!current(t)) return THERON_STAGE2_TIMED_INVALID;
    if (t->faulted || t->audio->faulted || t->audio->line->faulted)
        return THERON_STAGE2_TIMED_FAILED;
    if (t->busy || t->audio->busy || t->pending_master || !t->service_wait ||
        t->bm_active || (t->cd_exec_active && !t->cd_exec_read_wait))
        return THERON_STAGE2_TIMED_BLOCKED;
    if (t->audio->line->between_frames) return THERON_STAGE2_TIMED_FRAME;
    if (t->cd_prefix_phase==8u) {
        /* Both loaded $383E callers receive the CD result at $3843.
         * Verify the enclosing JSR frames before resuming the game. */
        uint8_t lo=0,hi=0,outer_lo=0,outer_hi=0;
        bool ram_return=!t->cd_exec_active && t->host->cpu.pc==0x3843u &&
            theron_v1_scene_cold_bus_read(&t->host->bus,
                (uint16_t)(0x2100u|(uint8_t)(t->host->cpu.sp+1u)),&lo) &&
            theron_v1_scene_cold_bus_read(&t->host->bus,
                (uint16_t)(0x2100u|(uint8_t)(t->host->cpu.sp+2u)),&hi) &&
            ((lo==0x40 && hi==0x48) ||
             (lo==0xf7 && hi==0x36 &&
              theron_v1_scene_cold_bus_read(&t->host->bus,
                (uint16_t)(0x2100u|(uint8_t)(t->host->cpu.sp+3u)),&outer_lo) &&
              theron_v1_scene_cold_bus_read(&t->host->bus,
                (uint16_t)(0x2100u|(uint8_t)(t->host->cpu.sp+4u)),&outer_hi) &&
              outer_lo==0x41 && outer_hi==0x31) ||
             (lo==0xfa && hi==0x32 &&
              theron_v1_syscard_cd_stage_bank(&t->host->bus) &&
              theron_v1_scene_cold_bus_read(&t->host->bus,
                (uint16_t)(0x2100u|(uint8_t)(t->host->cpu.sp+3u)),&outer_lo) &&
              theron_v1_scene_cold_bus_read(&t->host->bus,
                (uint16_t)(0x2100u|(uint8_t)(t->host->cpu.sp+4u)),&outer_hi) &&
              outer_lo==0x41 && outer_hi==0x31));
        bool inline_return=!t->cd_exec_active && t->host->cpu.pc==0x3a07u &&
            theron_v1_syscard_cd_inline_source(&t->host->bus);
        bool reset_return=!t->cd_exec_active && t->host->cpu.pc==0x4093u &&
            theron_v1_syscard_cd_reset_call(&t->host->bus);
        bool save_return=!t->cd_exec_active &&
            (t->host->cpu.pc==0xdf29u || t->host->cpu.pc==0xdd77u) &&
            theron_v1_native_save_manager_owns(&t->host->bus,t->host->cpu.pc);
        bool save_boot_return=!t->cd_exec_active &&
            theron_v1_syscard_cd_save_boot_return(&t->host->bus,t->host->cpu.sp,
                t->host->cpu.pc);
        if (!ram_return && !inline_return && !reset_return && !save_return &&
            !save_boot_return &&
            t->host->cpu.pc!=(t->cd_exec_active ? 0xebf8u : 0x40d0u)) {
            t->faulted=true; return THERON_STAGE2_TIMED_FAILED;
        }
        t->cd_prefix_phase=0;
        if (t->cd_exec_active) t->cd_exec_read_wait=false;
        else t->service_wait=false;
        return THERON_STAGE2_TIMED_READY;
    }
    if (!t->cd_prefix_phase && t->host->cpu.pc!=0xf104u &&
        t->host->cpu.pc!=0xe009u && t->host->cpu.pc!=0xec05u)
        return THERON_STAGE2_TIMED_UNSUPPORTED;
    unsigned ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : speed==THERON_CPU_CLOCK_LOW ? 12u : 0u;
    if (!ratio) return THERON_STAGE2_TIMED_INVALID;
    TheronV1ColdStage2TimedResult ready=preflight(t,8u*ratio,budget);
    if (ready!=THERON_STAGE2_TIMED_READY) return ready;
    t->busy=true;
    unsigned cycles=0;
    bool valid=false;
    for (;;) {
        if (!t->cd_prefix_phase && (t->host->cpu.pc==0xe009u || t->host->cpu.pc==0xec05u)) {
            t->cd_prefix_phase=10; continue;
        }
        if (t->cd_prefix_phase<=1u) {
            TheronV1CdCommandResult r=theron_v1_syscard_cd_command_step(&t->host->bus,&t->host->cpu,&cycles);
            if (r==THERON_CD_COMMAND_READY) { t->cd_prefix_phase=2; continue; }
            valid=r==THERON_CD_COMMAND_STEP;
            if (valid) t->cd_prefix_phase=1;
        } else if (t->cd_prefix_phase==2u) {
            TheronV1CdReadPrefixResult r=theron_v1_syscard_cd_read_prefix_step(&t->host->bus,&t->host->cpu,&cycles);
            if (r==THERON_CD_READ_PREFIX_HARDWARE) { t->cd_prefix_phase=3; continue; }
            valid=r==THERON_CD_READ_PREFIX_STEP;
        } else if (t->cd_prefix_phase==3u) {
            TheronV1CdHwPrefixResult r=theron_v1_syscard_cd_hw_prefix_step(&t->host->bus,&t->host->cpu,&cycles);
            if (r==THERON_CD_HW_PREFIX_BOUNDARY) { t->cd_prefix_phase=4; continue; }
            valid=r==THERON_CD_HW_PREFIX_STEP;
        } else if (t->cd_prefix_phase==4u) {
            TheronV1CdSelectResult r=theron_v1_syscard_cd_select_step(&t->host->bus,&t->host->cpu,&cycles);
            if (r==THERON_CD_SELECT_BOUNDARY) {
                if (t->host->cpu.pc==0xe908u) { t->cd_prefix_phase=3; continue; }
                t->cd_prefix_phase=5; continue;
            }
            valid=r==THERON_CD_SELECT_STEP;
        } else if (t->cd_prefix_phase==5u) {
            TheronV1CdHandshakeResult r=theron_v1_syscard_cd_handshake_step(&t->host->bus,&t->host->cpu,&cycles);
            if (r==THERON_CD_HANDSHAKE_BOUNDARY) {
                if (t->host->cpu.pc!=0xec51u && t->host->cpu.pc!=0xecc9u) {
                    t->cd_prefix_phase=4; continue;
                }
                t->cd_prefix_phase=6; continue;
            }
            valid=r==THERON_CD_HANDSHAKE_STEP;
        } else if (t->cd_prefix_phase==6u) {
            TheronV1CdInputResult r=theron_v1_syscard_cd_input_step(&t->host->bus,&t->host->cpu,&cycles);
            if (r==THERON_CD_INPUT_BOUNDARY) { t->cd_prefix_phase=7; continue; }
            valid=r==THERON_CD_INPUT_STEP;
        } else if (t->cd_prefix_phase==7u) {
            TheronV1CdFinishResult r=theron_v1_syscard_cd_finish_step(&t->host->bus,&t->host->cpu,&cycles);
            if (r==THERON_CD_FINISH_BOUNDARY) { t->cd_prefix_phase=9; continue; }
            if (r==THERON_CD_FINISH_RETURN) t->cd_prefix_phase=8;
            valid=r==THERON_CD_FINISH_STEP || r==THERON_CD_FINISH_RETURN;
        } else if (t->cd_prefix_phase==9u) {
            TheronV1CdRecoveryResult r=theron_v1_syscard_cd_recovery_step(&t->host->bus,&t->host->cpu,&cycles);
            if (r==THERON_CD_RECOVERY_RESUME) { t->cd_prefix_phase=7; continue; }
            if (r==THERON_CD_RECOVERY_BOUNDARY) {
                if (t->host->cpu.pc==0xec0bu) { t->cd_prefix_phase=10; continue; }
                t->busy=false; return THERON_STAGE2_TIMED_CD_HARDWARE;
            }
            valid=r==THERON_CD_RECOVERY_STEP;
        } else if (t->cd_prefix_phase==10u) {
            TheronV1CdInitResult r=theron_v1_syscard_cd_init_step(&t->host->bus,&t->host->cpu,&cycles);
            if (r==THERON_CD_INIT_READY) { t->cd_prefix_phase=1; continue; }
            valid=r==THERON_CD_INIT_STEP;
        }
        break;
    }
    if (!valid || cycles>8u) {
        t->faulted=true; t->busy=false; return THERON_STAGE2_TIMED_FAILED;
    }
    t->pending_master=(uint64_t)cycles*ratio;
    if (t->pending_master) ready=advance(t,budget);
    t->busy=false;
    if (ready!=THERON_STAGE2_TIMED_READY) return ready;
    return THERON_STAGE2_TIMED_STEP;
}

bool theron_v1_cold_stage2_timed_colors_resume(TheronV1ColdStage2Timed *t,
    const TheronV1ColdCpu *returned)
{
    if (!current(t) || t->busy || t->faulted || t->pending_master || !t->service_wait ||
        t->bm_active || t->cd_exec_active || t->cd_prefix_phase ||
        t->audio->line->between_frames || t->host->cpu.pc!=0xe07b) return false;
    if (!theron_v1_cold_startup_colors_resume(&t->host->bus,&t->host->cpu,returned)) return false;
    t->service_wait=false; t->colors_wait_active=false; return true;
}

TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_colors_wait_step(
    TheronV1ColdStage2Timed *t,TheronV1CpuClockSpeed speed,uint64_t budget)
{
    if (!current(t)) return THERON_STAGE2_TIMED_INVALID;
    if (t->faulted || t->audio->faulted || t->audio->line->faulted)
        return THERON_STAGE2_TIMED_FAILED;
    if (t->busy || t->audio->busy || t->pending_master || !t->service_wait ||
        !t->colors_wait_active) return THERON_STAGE2_TIMED_BLOCKED;
    if (t->audio->line->between_frames) return THERON_STAGE2_TIMED_FRAME;
    if (t->colors_wait_complete) {
        t->colors_wait_complete=false; t->colors_wait_active=false; t->service_wait=false;
        return THERON_STAGE2_TIMED_READY;
    }
    unsigned ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : speed==THERON_CPU_CLOCK_LOW ? 12u : 0u;
    if (!ratio) return THERON_STAGE2_TIMED_INVALID;
    TheronV1ColdStage2TimedResult ready=preflight(t,8u*ratio,budget);
    if (ready!=THERON_STAGE2_TIMED_READY) return ready;
    t->busy=true;
    TheronV1ColdCpu before=t->host->cpu, after=before;
    unsigned cycles=0;
    if (!theron_v1_syscard_vblank_wait_step(&t->host->bus,&after,&cycles) || cycles>8) {
        t->faulted=true; t->busy=false; return THERON_STAGE2_TIMED_FAILED;
    }
    bool done=after.pc==0x4b53 || after.pc==0x4bb8;
    if (done) {
        /* Validate the real RTS against the original call frame. */
        t->host->cpu=before; t->host->cpu.pc=0xe07b;
        if (!theron_v1_cold_startup_colors_resume(&t->host->bus,&t->host->cpu,&after)) {
            t->faulted=true; t->busy=false; return THERON_STAGE2_TIMED_FAILED;
        }
    } else t->host->cpu=after;
    t->pending_master=(uint64_t)cycles*ratio;
    ready=advance(t,budget); t->busy=false;
    if (done && ready==THERON_STAGE2_TIMED_FRAME) t->colors_wait_complete=true;
    if (ready!=THERON_STAGE2_TIMED_READY) return ready;
    if (done) { t->service_wait=false; t->colors_wait_active=false; }
    return done ? THERON_STAGE2_TIMED_READY : THERON_STAGE2_TIMED_STEP;
}
