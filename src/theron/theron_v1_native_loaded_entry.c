#include <string.h>
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_native_stage_display_setup.h"
#include "theron_v1_native_stage_display_apply.h"
#include "theron_v1_native_stage_display_wait.h"
#include "theron_v1_native_stage_display_toggle.h"
#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_startup_transfer.h"
#include "theron_v1_native_joy_call.h"
#include "theron_v1_native_irq_vdc.h"
#include "theron_v1_native_irq_scroll.h"
#include "theron_v1_native_irq_5111.h"
#include "theron_v1_native_irq_533d.h"
#include "theron_v1_native_irq_53a8.h"
#include "theron_v1_native_irq_dispatch.h"
#include "theron_v1_native_graphics_4875.h"
#include "theron_v1_native_idle_call.h"
#include "theron_v1_native_idle_alternate.h"
#include "theron_v1_native_transfer_37d8.h"
#include "theron_v1_cold_stage2_entry.h"
#include "theron_v1_native_loaded_vdc.h"
#include "theron_v1_native_loaded_video_init.h"
#include "theron_v1_syscard_vblank_wait.h"
#include "theron_v1_syscard_cd_init.h"
#include "theron_v1_syscard_cd_command.h"
#include "theron_v1_syscard_cd_read_prefix.h"
#include "theron_v1_syscard_cd_hw_prefix.h"
#include "theron_v1_syscard_cd_select.h"
#include "theron_v1_syscard_cd_handshake.h"
#include "theron_v1_syscard_cd_finish.h"

static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}

static void compare(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&~1u)|(c->a>=v ? 1u : 0u));
    nz(c,(uint8_t)(c->a-v));
}
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u);
    uint8_t result=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(c->a^v)&(c->a^result)&0x80u) ? 0x40u : 0u));
    c->a=result; nz(c,result);
}
/* $8024 calls the source's CD work-area initialization. The block
 * transfer is atomic for IRQ sampling and preserves Y/A/X on the stack. */
static TheronV1LoadedEntryResult loaded_cd_work_init(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t call[]={0x20,0xc1,0x82};
    static const uint8_t code[]={
        0xa9,0x7f,0x8d,0x7b,0x30,0x8d,0x7c,0x30,0x8d,0x7d,0x30,
        0x8d,0x7e,0x30,0x8d,0x7f,0x30,0xa9,0xff,0x8d,0x8f,0x30,
        0x73,0x8f,0x30,0x90,0x30,0x13,0x00,0x62,0x82,0x9d,0xa3,0x30,
        0x1a,0xe8,0xe0,0x14,0xd0,0xf7,0x9c,0x7a,0x30,0xad,0x08,0x30,
        0x8d,0x09,0x30,0x8d,0x0a,0x30,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x84 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x8024u+i),&v) || v!=call[i])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x82c1u+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (c.pc!=0x8024) {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            lo!=0x26 || hi!=0x80) return THERON_LOADED_ENTRY_INVALID;
    }
    switch (c.pc) {
    case 0x8024:
        if (!push(b,&c,0x80) || !push(b,&c,0x26)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x82c1; n=7; break;
    case 0x82c1: case 0x82d2:
        c.a=c.pc==0x82c1 ? 0x7f : 0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x82c3: case 0x82c6: case 0x82c9: case 0x82cc: case 0x82cf:
    case 0x82d4: case 0x82ec: case 0x82ef: case 0x82f2: case 0x82e9: {
        uint16_t address=c.pc==0x82c3 ? 0x307b : c.pc==0x82c6 ? 0x307c :
            c.pc==0x82c9 ? 0x307d : c.pc==0x82cc ? 0x307e :
            c.pc==0x82cf ? 0x307f : c.pc==0x82d4 ? 0x308f :
            c.pc==0x82ec ? 0x3008 : c.pc==0x82ef ? 0x3009 :
            c.pc==0x82f2 ? 0x300a : 0x307a;
        if (c.pc==0x82ec) {
            if (!theron_v1_scene_cold_bus_read(b,address,&c.a)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a);
        } else if (!theron_v1_scene_cold_bus_write(b,address,c.pc==0x82e9 ? 0 : c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    }
    case 0x82d7:
        if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x))
            return THERON_LOADED_ENTRY_INVALID;
        for (unsigned i=0;i<0x13u;i++) {
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x308fu+i),&v) ||
                !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x3090u+i),v))
                return THERON_LOADED_ENTRY_INVALID;
        }
        for (unsigned i=0;i<3;i++) {
            ++c.sp;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c.sp),&v))
                return THERON_LOADED_ENTRY_INVALID;
            if (i==0) c.x=v; else if (i==1) c.a=v; else c.y=v;
        }
        c.pc+=7; n=17+6*0x13; break;
    case 0x82de: c.a=0; ++c.pc; n=2; break;
    case 0x82df: c.x=0; ++c.pc; n=2; break;
    case 0x82e0:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x30a3u+c.x),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0x82e3: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x82e4: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x82e5:
        c.p=(uint8_t)((c.p&~1u)|(c.x>=0x14u ? 1u : 0u));
        nz(&c,(uint8_t)(c.x-0x14u)); c.pc+=2; n=2; break;
    case 0x82e7:
        c.pc=(c.p&2u) ? 0x82e9 : 0x82e0; n=(c.p&2u) ? 2 : 4; break;
    case 0x82f5:
        ++c.sp;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c.sp),&lo))
            return THERON_LOADED_ENTRY_INVALID;
        ++c.sp;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c.sp),&hi))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

static bool pull_frame(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
    uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&x) ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&y) ||
        x!=lo || y!=hi) return false;
    c->sp=(uint8_t)(c->sp+2u); return true;
}
/* System Card 3 $E06F -> $E29D, restricted to the source caller's
 * 32-column, 30-row, mode-zero setup. Other geometry branches stop.
 * PCE Fast iowrite.inc charges a cycle for absolute VDC/VCE stores.
 * Direct ST0/ST1/ST2 instructions retain their four-cycle timing. */
static TheronV1LoadedEntryResult geometry(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    TheronV1ColdCpu c=*cpu;
    uint8_t v;
    unsigned n=0;
#define READ(a) theron_v1_scene_cold_bus_read(b,(a),&v)
#define WRITE(a,x) theron_v1_scene_cold_bus_write(b,(a),(x))
#define REQUIRE(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    static const uint8_t caller[]={0xa9,0x00,0xa2,0x20,0xa0,0x1e,0x20,0x6f,0xe0};
    REQUIRE(b->mpr[3]==0x81 && b->mpr[4]==0x84);
    for (unsigned i=0;i<sizeof caller;i++) {
        REQUIRE(READ((uint16_t)(0x8030u+i)));
        REQUIRE(v==caller[i]);
    }
    if (c.pc>=0xe06f) {
        uint8_t lo,hi;
        REQUIRE(theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo));
        REQUIRE(theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi));
        REQUIRE((c.pc>=0xe341 && c.pc<=0xe381) ? lo==0xc8 && hi==0xe2 :
            lo==0x38 && hi==0x80);
    }
    switch (c.pc) {
    case 0x8030: c.a=0; nz(&c,c.a); c.pc=0x8032; n=2; break;
    case 0x8032: c.x=0x20; nz(&c,c.x); c.pc=0x8034; n=2; break;
    case 0x8034: c.y=0x1e; nz(&c,c.y); c.pc=0x8036; n=2; break;
    case 0x8036:
        REQUIRE(c.a==0 && c.x==0x20 && c.y==0x1e);
        REQUIRE(push(b,&c,0x80) && push(b,&c,0x38));
        c.pc=0xe06f; n=7; break;
    case 0xe06f: c.pc=0xe29d; n=4; break;
    case 0xe29d: REQUIRE(WRITE(0x2244,c.a)); c.pc=0xe2a0; n=5; break;
    case 0xe2a0: c.a&=5; nz(&c,c.a); c.pc=0xe2a2; n=2; break;
    case 0xe2a2: REQUIRE(WRITE(0x2244,c.a)); c.pc=0xe2a5; n=5; break;
    case 0xe2a5: REQUIRE(WRITE(0x2245,c.x)); c.pc=0xe2a8; n=5; break;
    case 0xe2a8: REQUIRE(WRITE(0x2246,c.y)); c.pc=0xe2ab; n=5; break;
    case 0xe2ab: REQUIRE(READ(0x2246)); c.a=v; nz(&c,c.a); c.pc=0xe2ae; n=5; break;
    case 0xe2ae: compare(&c,0x0a); c.pc=0xe2b0; n=2; break;
    case 0xe2b0: REQUIRE(c.p&1); c.pc=0xe2b2; n=2; break;
    case 0xe2b2: compare(&c,0x1f); c.pc=0xe2b4; n=2; break;
    case 0xe2b4: REQUIRE(!(c.p&1)); c.pc=0xe2b6; n=2; break;
    case 0xe2b6:
        REQUIRE(READ(0x2244));
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v&1u) ? 0 : 2u));
        c.pc=0xe2ba; n=8; break;
    case 0xe2ba: REQUIRE(c.p&2u); c.pc=0xe2bc; n=2; break;
    case 0xe2bc: REQUIRE(READ(0x2245)); c.a=v; nz(&c,c.a); c.pc=0xe2bf; n=5; break;
    case 0xe2bf: compare(&c,0x0a); c.pc=0xe2c1; n=2; break;
    case 0xe2c1: REQUIRE(c.p&1); c.pc=0xe2c3; n=2; break;
    case 0xe2c3: compare(&c,0x23); c.pc=0xe2c5; n=2; break;
    case 0xe2c5: REQUIRE(!(c.p&1)); c.pc=0xe2c7; n=2; break;
    case 0xe2c7:
        REQUIRE(push(b,&c,0xe2) && push(b,&c,0xc8));
        c.pc=0xe341; n=8; break;
    case 0xe341: c.a=0x0c; nz(&c,c.a); c.pc=0xe343; n=2; break;
    case 0xe343: REQUIRE(WRITE(0x20f7,c.a)); c.pc=0xe345; n=4; break;
    case 0xe345: REQUIRE(WRITE(0,c.a)); c.pc=0xe348; n=6; break;
    case 0xe348: REQUIRE(WRITE(2,2)); c.pc=0xe34a; n=4; break;
    case 0xe34a: REQUIRE(READ(0x2246)); c.a=v; nz(&c,c.a); c.pc=0xe34d; n=5; break;
    case 0xe34d: case 0xe34e: case 0xe34f:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xe350: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xe351: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xe352: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xe353: c.a^=0xff; nz(&c,c.a); c.pc=0xe355; n=2; break;
    case 0xe355: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xe356: adc(&c,0x88); c.pc=0xe358; n=2; break;
    case 0xe358: REQUIRE(WRITE(3,c.a)); c.pc=0xe35b; n=6; break;
    case 0xe35b: c.a=0x0d; nz(&c,c.a); c.pc=0xe35d; n=2; break;
    case 0xe35d: REQUIRE(WRITE(0x20f7,c.a)); c.pc=0xe35f; n=4; break;
    case 0xe35f: REQUIRE(WRITE(0,c.a)); c.pc=0xe362; n=6; break;
    case 0xe362: REQUIRE(WRITE(2,c.x)); c.pc=0xe365; n=6; break;
    case 0xe365: REQUIRE(WRITE(3,0)); c.pc=0xe367; n=4; break;
    case 0xe367: c.a=0x0e; nz(&c,c.a); c.pc=0xe369; n=2; break;
    case 0xe369: REQUIRE(WRITE(0x20f7,c.a)); c.pc=0xe36b; n=4; break;
    case 0xe36b: REQUIRE(WRITE(0,c.a)); c.pc=0xe36e; n=6; break;
    case 0xe36e: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xe36f: case 0xe370: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xe371: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xe372: adc(&c,0x7d); c.pc=0xe374; n=2; break;
    case 0xe374: REQUIRE(WRITE(2,c.a)); c.pc=0xe377; n=6; break;
    case 0xe377: REQUIRE(WRITE(3,0)); c.pc=0xe379; n=4; break;
    case 0xe379: REQUIRE(READ(0x2244)); c.a=v; nz(&c,c.a); c.pc=0xe37c; n=5; break;
    case 0xe37c: c.a^=4; nz(&c,c.a); c.pc=0xe37e; n=2; break;
    case 0xe37e: REQUIRE(WRITE(0x0400,c.a)); c.pc=0xe381; n=6; break;
    case 0xe381: REQUIRE(pull_frame(b,&c,0xc8,0xe2)); c.pc=0xe2c9; n=7; break;
    case 0xe2c9: c.a=0x0a; nz(&c,c.a); c.pc=0xe2cb; n=2; break;
    case 0xe2cb: REQUIRE(WRITE(0x20f7,c.a)); c.pc=0xe2cd; n=4; break;
    case 0xe2cd: REQUIRE(WRITE(0,c.a)); c.pc=0xe2d0; n=6; break;
    case 0xe2d0: REQUIRE(WRITE(2,2)); c.pc=0xe2d2; n=4; break;
    case 0xe2d2: REQUIRE(READ(0x2245)); c.a=v; nz(&c,c.a); c.pc=0xe2d5; n=5; break;
    case 0xe2d5: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xe2d6: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xe2d7: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xe2d8: c.a^=0xff; nz(&c,c.a); c.pc=0xe2da; n=2; break;
    case 0xe2da: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xe2db: adc(&c,0x13); c.pc=0xe2dd; n=2; break;
    case 0xe2dd: REQUIRE(WRITE(3,c.a)); c.pc=0xe2e0; n=6; break;
    case 0xe2e0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xe2e1: REQUIRE(READ(0x2245)); adc(&c,v); c.pc=0xe2e4; n=5; break;
    case 0xe2e4: c.a^=0xff; nz(&c,c.a); c.pc=0xe2e6; n=2; break;
    case 0xe2e6: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xe2e7: c.a=0x0b; nz(&c,c.a); c.pc=0xe2e9; n=2; break;
    case 0xe2e9: REQUIRE(WRITE(0x20f7,c.a)); c.pc=0xe2eb; n=4; break;
    case 0xe2eb: REQUIRE(WRITE(0,c.a)); c.pc=0xe2ee; n=6; break;
    case 0xe2ee: REQUIRE(WRITE(2,c.x)); c.pc=0xe2f1; n=6; break;
    case 0xe2f1: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xe2f2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xe2f3: adc(&c,0x27); c.pc=0xe2f5; n=2; break;
    case 0xe2f5: REQUIRE(WRITE(3,c.a)); c.pc=0xe2f8; n=6; break;
    case 0xe2f8: c.a=0; ++c.pc; n=2; break; /* CLA */
    case 0xe2f9:
        REQUIRE(push(b,&c,0xe2) && push(b,&c,0xfb)); c.pc=0xe272; n=7; break;
    case 0xe2fc: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xe2fd: REQUIRE(pull_frame(b,&c,0x38,0x80)); c.pc=0x8039; n=7;
        *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef READ
#undef WRITE
#undef REQUIRE
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Startup video calls $8039-$8044. The first two program VDC control,
 * $E3F3 clears bits 6/7 of $F3, and $E3F8 writes VDC register 15.
 * Keep each IO write and return frame live across drains. */
static TheronV1LoadedEntryResult video_control_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    TheronV1ColdCpu c=*cpu;
    static const uint8_t call[]={0x20,0x78,0xe0,0x20,0x81,0xe0,0x20,0x99,0xe0,
        0xa9,0x10,0x20,0x9c,0xe0,0x20,0x7b,0xe0};
    uint8_t v,lo,hi;
    unsigned n=0;
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x8039u+i),&v) || v!=call[i])
            return THERON_LOADED_ENTRY_INVALID;
    if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    bool second=c.pc==0x803c || c.pc==0xe081 ||
        (c.pc>=0xe3cb && c.pc<=0xe3e1);
    bool third=c.pc==0x803f || c.pc==0xe099 ||
        (c.pc>=0xe3f3 && c.pc<=0xe3f7);
    bool fourth=c.pc==0x8042 || c.pc==0x8044 || c.pc==0xe09c ||
        (c.pc>=0xe3f8 && c.pc<=0xe40a);
    if (c.pc!=0x8039 && c.pc!=0x803c && c.pc!=0x803f &&
        c.pc!=0x8042 && c.pc!=0x8044) {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            lo!=(fourth ? 0x46 : third ? 0x41 : second ? 0x3e : 0x3b) || hi!=0x80) return THERON_LOADED_ENTRY_INVALID;
    }
    switch (c.pc) {
    case 0x8042: c.a=0x10; nz(&c,c.a); c.pc=0x8044; n=2; break;
    case 0x8039: case 0x803c: case 0x803f: case 0x8044:
        if (!push(b,&c,0x80) || !push(b,&c,fourth ? 0x46 : third ? 0x41 : second ? 0x3e : 0x3b))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=fourth ? 0xe09c : third ? 0xe099 : second ? 0xe081 : 0xe078; n=7; break;
    case 0xe09c: c.pc=0xe3f8; n=4; break;
    case 0xe3f8: c.a&=0x1f; nz(&c,c.a); c.pc=0xe3fa; n=2; break;
    case 0xe3fa:
        if (!theron_v1_scene_cold_bus_write(b,0x2243,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0xe3fd; n=5; break;
    case 0xe3fd: c.a=0x0f; nz(&c,c.a); c.pc=0xe3ff; n=2; break;
    case 0xe3ff:
        if (!theron_v1_scene_cold_bus_write(b,0x20f7,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0xe401; n=4; break;
    case 0xe401:
        if (!theron_v1_scene_cold_bus_write(b,0,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0xe404; n=5; break;
    case 0xe404:
        if (!theron_v1_scene_cold_bus_read(b,0x2243,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc=0xe407; n=5; break;
    case 0xe407:
        if (!theron_v1_scene_cold_bus_write(b,2,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0xe40a; n=5; break;
    case 0xe40a:
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x8047; n=7;
        *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
    case 0xe099: c.pc=0xe3f3; n=4; break;
    case 0xe3f3: case 0xe3f5:
        if (!theron_v1_scene_cold_bus_read(b,0x20f3,&v) ||
            !theron_v1_scene_cold_bus_write(b,0x20f3,(uint8_t)(v &
                (c.pc==0xe3f3 ? ~0x40u : ~0x80u)))) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=7; break;
    case 0xe3f7:
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x8042; n=7;
        *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
    case 0xe078: c.pc=0xe3a4; n=4; break;
    case 0xe081: c.pc=0xe3cb; n=4; break;
    case 0xe3a4: case 0xe3a6: case 0xe3cb:
        if (!theron_v1_scene_cold_bus_read(b,second ? 0x20f3 : 0x20f4,&v) ||
            !theron_v1_scene_cold_bus_write(b,second ? 0x20f3 : 0x20f4,
                (uint8_t)(v & (second ? ~4u : c.pc==0xe3a4 ? ~8u : ~16u))))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=7; break;
    case 0xe3cd: c.pc=0xe3d5; n=4; break; /* BRA */
    case 0xe3a8: case 0xe3d5:
        c.a=5; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xe3aa: case 0xe3d7:
        if (!theron_v1_scene_cold_bus_write(b,0x20f7,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 0xe3ac: case 0xe3d9:
        if (!theron_v1_scene_cold_bus_write(b,0,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0xe3af: case 0xe3dc:
        if (!theron_v1_scene_cold_bus_read(b,second ? 0x20f3 : 0x20f4,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xe3b1: case 0xe3de:
        if (!theron_v1_scene_cold_bus_write(b,second ? 2 : 3,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0xe3b4: case 0xe3e1:
        c.sp=(uint8_t)(c.sp+2u); c.pc=second ? 0x803f : 0x803c; n=7;
        *cpu=c; *cycles=n;
        return THERON_LOADED_ENTRY_STEP;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* $8047 calls the source VBlank wait. Its nested $E3CF path shares
 * $E3D5-$E3E1 with the earlier video call, so the actual return frame
 * distinguishes the owners. The caller clocks and samples IRQs per step. */
static TheronV1LoadedEntryResult startup_wait_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    static const uint8_t call[]={0x20,0x7b,0xe0};
    if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    if (c.pc==0x8047 || c.pc==0x801e) {
        uint16_t at=c.pc;
        for (unsigned i=0;i<sizeof call;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(at+i),&v) || v!=call[i])
                return THERON_LOADED_ENTRY_INVALID;
        uint16_t ret=(uint16_t)(at+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0xe07b; *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
    }
    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
        return THERON_LOADED_ENTRY_INVALID;
    bool nested=c.pc>=0xe3cf && c.pc<=0xe3e1;
    if (nested) {
        if (lo!=0xbd || hi!=0xe3 ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+4u)),&hi))
            return THERON_LOADED_ENTRY_INVALID;
    }
    if (hi!=0x80 || (lo!=0x49 && lo!=0x20) ||
        !theron_v1_syscard_vblank_wait_step(b,&c,cycles)) return THERON_LOADED_ENTRY_INVALID;
    *cpu=c;
    return THERON_LOADED_ENTRY_STEP;
}
/* System Card 3 CD_GET_DIR ($E006 -> $EB8F) for the loaded
 * track-address caller. The $EB93 bit-6 branch is clear on this path.
 * $EFF1 shares the source shadow-save and command-clear helpers with
 * CD_READ. The caller owns clock and interrupt arbitration. */
static TheronV1LoadedEntryResult directory_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    unsigned n;
    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
        return THERON_LOADED_ENTRY_INVALID;
    bool helper=c.pc>=0xeff1u;
    if (helper ? (lo!=0xa8 || hi!=0xeb) : (lo!=0xe2 || hi!=0x81))
        return THERON_LOADED_ENTRY_INVALID;
    unsigned off=helper ? 2u : 0u;
    static const uint8_t frames[]={0xe2,0x81,0x11,0x80,0x13,0x40};
    for (unsigned i=0;i<sizeof frames;i++) {
        if (!theron_v1_scene_cold_bus_read(b,
            (uint16_t)(0x2100u|(uint8_t)(c.sp+off+1u+i)),&v) || v!=frames[i])
            return THERON_LOADED_ENTRY_INVALID;
    }
#define RD(a) theron_v1_scene_cold_bus_read(b,(a),&v)
#define WR(a,x) theron_v1_scene_cold_bus_write(b,(a),(x))
#define FAIL_IF(x) do { if (x) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch (c.pc) {
    case 0xe006: c.pc=0xeb8f; n=4; break;
    case 0xeb8f: FAIL_IF(!RD(0x20fb) || !v || (v&0x40u));
        c.a=v; nz(&c,v); c.pc=0xeb91; n=4; break;
    case 0xeb91: c.pc=0xeb93; n=2; break;
    case 0xeb93: FAIL_IF(!RD(0x20fb) || (v&0x40u)); c.pc=0xeb96; n=6; break;
    case 0xeb96: case 0xeffc: case 0xf001:
        FAIL_IF(!RD(c.pc==0xeb96 ? 0x20f8 : c.pc==0xeffc ? 0x20f8 : 0x20f9));
        c.a=v; nz(&c,v); c.pc+=2; n=4; break;
    case 0xeb98: case 0xeb9c: case 0xeba0: case 0xeba4:
        FAIL_IF(!WR(c.pc==0xeb98 ? 0x20f9 : c.pc==0xeb9c ? 0x20f8 :
            c.pc==0xeba0 ? 0x20fa : 0x20fb,c.a));
        c.pc+=2; n=4; break;
    case 0xeb9a: case 0xeb9e: case 0xeba2: case 0xeff7:
        c.a=c.pc==0xeb9a ? 2u : c.pc==0xeb9e ? 0x56u :
            c.pc==0xeba2 ? 0x22u : 0xdeu;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xeba6: case 0xeff1: case 0xeff4: case 0xf006: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        uint16_t dest=c.pc==0xeba6 ? 0xeff1 : c.pc==0xeff1 ? 0xf309 :
            c.pc==0xeff4 ? 0xf0ee : 0xe900;
        FAIL_IF(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret));
        c.pc=dest; n=7; *cpu=c; *cycles=n;
        return THERON_LOADED_ENTRY_STEP;
    }
    case 0xeff9: case 0xeffe: case 0xf003:
        FAIL_IF(!WR(c.pc==0xeff9 ? 0x224c : c.pc==0xeffe ? 0x224d : 0x224e,c.a));
        c.pc+=3; n=5; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef RD
#undef WR
#undef FAIL_IF
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
static bool dir_stack(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    static const uint8_t bytes[]={0xa8,0xeb,0xe2,0x81,0x11,0x80,0x13,0x40};
    uint8_t v;
    for (unsigned i=0;i<sizeof bytes;i++)
        if (!theron_v1_scene_cold_bus_read(b,
            (uint16_t)(0x2100u|(uint8_t)(sp+off+1u+i)),&v) || v!=bytes[i]) return false;
    return true;
}
static bool dir_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t ret)
{
    uint8_t lo,hi;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        lo==(uint8_t)ret && hi==(uint8_t)(ret>>8);
}
/* These two return words belong to one stage caller. */
static bool stage_record_parent(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    return (dir_frame(b,sp,off,0x4c10) && dir_frame(b,sp,off+2u,0x49b8)) ||
        (dir_frame(b,sp,off,0x4c29) && dir_frame(b,sp,off+2u,0x4a18));
}

/* The next row pass uses a second caller for the same VDC tile tail.
 * Its return address is live on the stack throughout the nested service. */
static bool dir_tail_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,bool jp)
{
    return dir_frame(b,sp,off,jp ? 0x560a : 0x5590) ||
        dir_frame(b,sp,off,jp ? 0x5622 : 0x55a8) ||
        dir_frame(b,sp,off,jp ? 0x5617 : 0x559d);
}
static unsigned dir_tail_extra(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,bool jp)
{
    unsigned saved=dir_frame(b,sp,off,jp ? 0x5617 : 0x559d) ? 1u : 0u;
    if (dir_frame(b,sp,off+2u+saved,jp ? 0x5605 : 0x558b)) return saved-4u;
    return saved;
}
static bool dir_callback_parent_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned off,bool jp)
{
    unsigned saved=dir_frame(b,sp,off,jp ? 0x5617 : 0x559d) ? 1u : 0u;
    return dir_frame(b,sp,off+2u+saved,jp ? 0x5605 : 0x558b) ||
        dir_frame(b,sp,off+2u+saved,jp ? 0x55d1 : 0x5557);
}
static bool dir_any_tail_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    return dir_tail_frame(b,sp,off,true) || dir_tail_frame(b,sp,off,false);
}
static bool dir_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    ++c->sp;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c->sp),v);
}
/* $F009 handles the directory response, $EA3B reads the live data
 * phase and $F318 restores the saved zero-page shadows. */
static TheronV1LoadedEntryResult directory_response(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    unsigned n,off=0;
    if (c.pc>=0xea3bu && c.pc<=0xea78u) {
        if (!dir_frame(b,c.sp,0,0xf015)) return THERON_LOADED_ENTRY_INVALID;
        off=2;
    } else if (c.pc>=0xf318u && c.pc<=0xf326u) {
        off=c.pc==0xf318u || c.pc==0xf326u ? 3u :
            c.pc==0xf319u || c.pc==0xf325u ? 4u : 5u;
        if (!dir_frame(b,c.sp,off-3u,0xf01c)) return THERON_LOADED_ENTRY_INVALID;
    } else if (c.pc==0xf01au || c.pc==0xf01du) off=1;
    if (!dir_stack(b,c.sp,off)) return THERON_LOADED_ENTRY_INVALID;
#define DREAD(a) theron_v1_scene_cold_bus_read(b,(a),&v)
#define DWRITE(a,x) theron_v1_scene_cold_bus_write(b,(a),(x))
#define DCHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define DCALL(dest) do { uint16_t ret=(uint16_t)(c.pc+2u); \
    DCHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); \
    c.pc=(dest); n=7; } while (0)
    switch (c.pc) {
    case 0xf009: compare(&c,0xc8); c.pc=0xf00b; n=2; break;
    case 0xf00b: DCHECK(c.p&2u); c.pc=0xf00d; n=2; break;
    case 0xf00d: c.a=4; nz(&c,c.a); c.pc=0xf00f; n=2; break;
    case 0xf00f: DCHECK(DWRITE(0x20f8,c.a)); c.pc=0xf011; n=4; break;
    case 0xf011: DCHECK(DWRITE(0x20f9,0)); c.pc=0xf013; n=4; break;
    case 0xf013: DCALL(0xea3b); break;
    case 0xf016: DCALL(0xe9c5); break;
    case 0xf019: DCHECK(push(b,&c,c.a)); c.pc=0xf01a; n=3; break;
    case 0xf01a: DCALL(0xf318); break;
    case 0xf01d: DCHECK(dir_pop(b,&c,&c.a)); nz(&c,c.a); c.pc=0xf01e; n=4; break;
    case 0xf01e: compare(&c,0); c.pc=0xf020; n=2; break;
    case 0xf020: DCHECK(c.p&2u); c.pc=0xf02c; n=4; break;
    case 0xf02c:
        DCHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0xea3b: case 0xea67:
        DCHECK(DREAD(0x1800)); c.a=v; nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xea3e: case 0xea6a: c.a&=0xf8; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xea40: case 0xea6c:
        DCHECK(DWRITE(0x227a,c.a)); c.pc+=3; n=5; break;
    case 0xea43: compare(&c,0xc8); c.pc=0xea45; n=2; break;
    case 0xea45: c.pc=(c.p&2u) ? 0xea4d : 0xea47; n=(c.p&2u) ? 4 : 2; break;
    case 0xea47: compare(&c,0xd8); c.pc=0xea49; n=2; break;
    case 0xea49: c.pc=(c.p&2u) ? 0xea67 : 0xea4b; n=(c.p&2u) ? 4 : 2; break;
    case 0xea4b: c.pc=0xea3b; n=4; break;
    case 0xea4d: DCHECK(DREAD(0x1801)); c.a=v; nz(&c,c.a); c.pc=0xea50; n=5; break;
    case 0xea50:
        DCHECK(DREAD(0x20fa)); lo=v; DCHECK(DREAD(0x20fb)); hi=v;
        DCHECK(DWRITE((uint16_t)(lo|((uint16_t)hi<<8)),c.a));
        c.pc=0xea52; n=7; break;
    case 0xea52:
        DCHECK(push(b,&c,0xea) && push(b,&c,0x53)); c.pc=0xea27; n=8; break;
    case 0xea54:
        DCHECK(DREAD(0x20fa)); ++v; DCHECK(DWRITE(0x20fa,v)); nz(&c,v); c.pc=0xea56; n=6; break;
    case 0xea56: c.pc=(c.p&2u) ? 0xea58 : 0xea5a; n=(c.p&2u) ? 2 : 4; break;
    case 0xea58:
        DCHECK(DREAD(0x20fb)); ++v; DCHECK(DWRITE(0x20fb,v)); nz(&c,v); c.pc=0xea5a; n=6; break;
    case 0xea5a: DCHECK(DREAD(0x20f8)); c.a=v; nz(&c,v); c.pc=0xea5c; n=4; break;
    case 0xea5c: c.pc=(c.p&2u) ? 0xea5e : 0xea60; n=(c.p&2u) ? 2 : 4; break;
    case 0xea5e:
        DCHECK(DREAD(0x20f9)); --v; DCHECK(DWRITE(0x20f9,v)); nz(&c,v); c.pc=0xea60; n=6; break;
    case 0xea60: --c.a; nz(&c,c.a); c.pc=0xea61; n=2; break;
    case 0xea61: DCHECK(DWRITE(0x20f8,c.a)); c.pc=0xea63; n=4; break;
    case 0xea63: DCHECK(DREAD(0x20f9)); c.a|=v; nz(&c,c.a); c.pc=0xea65; n=4; break;
    case 0xea65: c.pc=(c.p&2u) ? 0xea67 : 0xea3b; n=(c.p&2u) ? 2 : 4; break;
    case 0xea6f: c.a&=0xb8; nz(&c,c.a); c.pc=0xea71; n=2; break;
    case 0xea71: compare(&c,0x88); c.pc=0xea73; n=2; break;
    case 0xea73: DCHECK(!(c.p&2u)); c.pc=0xea78; n=4; break;
    case 0xea78:
        DCHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0xf318: DCHECK(push(b,&c,c.x)); c.pc=0xf319; n=3; break;
    case 0xf319: DCHECK(push(b,&c,c.a)); c.pc=0xf31a; n=3; break;
    case 0xf31a: c.x=7; nz(&c,c.x); c.pc=0xf31c; n=2; break;
    case 0xf31c: DCHECK(DREAD((uint16_t)(0x2260u+c.x))); c.a=v; nz(&c,v); c.pc=0xf31f; n=5; break;
    case 0xf31f: DCHECK(DWRITE((uint16_t)(0x20f8u+c.x),c.a)); c.pc=0xf321; n=4; break;
    case 0xf321: --c.x; nz(&c,c.x); c.pc=0xf322; n=2; break;
    case 0xf322: c.pc=(c.p&0x80u) ? 0xf324 : 0xf31c; n=(c.p&0x80u) ? 2 : 4; break;
    case 0xf324: DCHECK(dir_pop(b,&c,&c.a)); nz(&c,c.a); c.pc=0xf325; n=4; break;
    case 0xf325: DCHECK(dir_pop(b,&c,&c.x)); nz(&c,c.x); c.pc=0xf326; n=4; break;
    case 0xf326:
        DCHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef DREAD
#undef DWRITE
#undef DCHECK
#undef DCALL
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* $EBA9 resumes after GET_DIR. The source banked helper converts the
 * returned MSF address; this boundary leaves its JSR frame and MPR6 live. */
static TheronV1LoadedEntryResult directory_epilogue(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    TheronV1ColdCpu c=*cpu;
    unsigned off=(c.pc>=0xebbdu && c.pc<=0xebc4u) ? 1u : 0u;
    if (!dir_frame(b,c.sp,off,0x81e2) || !dir_frame(b,c.sp,off+2u,0x8011) ||
        !dir_frame(b,c.sp,off+4u,0x4013)) return THERON_LOADED_ENTRY_INVALID;
    unsigned n;
    uint8_t v,lo,hi;
#define EREAD(a) theron_v1_scene_cold_bus_read(b,(a),&v)
#define EWRITE(a,x) theron_v1_scene_cold_bus_write(b,(a),(x))
#define ECHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch (c.pc) {
    case 0xeba9: c.pc=0xebba; n=4; break;
    case 0xebba: c.a=b->mpr[6]; c.pc=0xebbc; n=4; break;
    case 0xebbc: ECHECK(push(b,&c,c.a)); c.pc=0xebbd; n=3; break;
    case 0xebbd: c.a=1; nz(&c,c.a); c.pc=0xebbf; n=2; break;
    case 0xebbf: ECHECK(theron_v1_scene_cold_bus_set_mpr(b,6,c.a));
        c.pc=0xebc1; n=5; break;
    case 0xebc1: ECHECK(push(b,&c,0xeb) && push(b,&c,0xc3));
        c.pc=0xcc17; n=7; break;
    case 0xebc4: ECHECK(dir_pop(b,&c,&c.a)); nz(&c,c.a); c.pc=0xebc5; n=4; break;
    case 0xebc5: ECHECK(theron_v1_scene_cold_bus_set_mpr(b,6,c.a));
        c.pc=0xebc7; n=5; break;
    case 0xebc7: ECHECK(EREAD(0x20fc) && (v&2u)); c.pc=0xebd9; n=8; break;
    case 0xebd9: ECHECK(EREAD(0x20fc) && !(v&1u)); c.pc=0xebdc; n=6; break;
    case 0xebdc: case 0xebe1: case 0xebe6:
        ECHECK(EREAD(c.pc==0xebdc ? 0x20f8 : c.pc==0xebe1 ? 0x20f9 : 0x20fa));
        c.a=v; nz(&c,v); c.pc+=2; n=4; break;
    case 0xebde: case 0xebe3: case 0xebe8:
        ECHECK(EWRITE(c.pc==0xebde ? 0x2277 : c.pc==0xebe3 ? 0x2278 : 0x2279,c.a));
        c.pc+=3; n=5; break;
    case 0xebeb:
        ECHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef EREAD
#undef EWRITE
#undef ECHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* System Card 3 bank 1 $CC17 and bank 0 $E600. Each case is a
 * source instruction from the directory MSF conversion. Live RAM,
 * flags and stack are retained; the caller clocks each instruction. */
static TheronV1LoadedEntryResult directory_banked(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool cold)
{
    if (b->mpr[6]!=1 || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    if (cold && cpu->pc==0xcc17u && !dir_frame(b,cpu->sp,0,0xe17b))
        return THERON_LOADED_ENTRY_INVALID;
    if (!cold && cpu->pc==0xcc17u && (!dir_frame(b,cpu->sp,0,0xebc3) ||
        !dir_frame(b,cpu->sp,3,0x81e2) || !dir_frame(b,cpu->sp,5,0x8011) ||
        !dir_frame(b,cpu->sp,7,0x4013))) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    unsigned n;
#define BRD(a) theron_v1_scene_cold_bus_read(b,(a),&v)
#define BWR(a,x) theron_v1_scene_cold_bus_write(b,(a),(x))
#define BOK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch (c.pc) {
    case 0xcc17: BOK(BRD(0x2256)); c.a=v; nz(&c,v); c.pc=0xcc1a; n=5; break;
    case 0xcc1a: BOK(push(b,&c,0xcc) && push(b,&c,0x1c)); c.pc=0xe600; n=7; break;
    case 0xe600: BOK(push(b,&c,c.x)); c.pc=0xe601; n=3; break;
    case 0xe601: c.x=c.a; nz(&c,c.x); c.pc=0xe602; n=2; break;
    case 0xe602: c.a&=0xf0; nz(&c,c.a); c.pc=0xe604; n=2; break;
    case 0xe604: compare(&c,0xa0); c.pc=0xe606; n=2; break;
    case 0xe606: c.pc=(c.p&1u) ? 0xe61e : 0xe608; n=(c.p&1u) ? 4 : 2; break;
    case 0xe608: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); c.pc=0xe609; n=2; break;
    case 0xe609: BOK(BWR(0x20ec,c.a)); c.pc=0xe60b; n=4; break;
    case 0xe60b: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); c.pc=0xe60c; n=2; break;
    case 0xe60c: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); c.pc=0xe60d; n=2; break;
    case 0xe60d: c.p&=(uint8_t)~1u; c.pc=0xe60e; n=2; break;
    case 0xe60e: BOK(BRD(0x20ec)); adc(&c,v); c.pc=0xe610; n=4; break;
    case 0xe610: BOK(BWR(0x20ec,c.a)); c.pc=0xe612; n=4; break;
    case 0xe612: c.a=c.x; nz(&c,c.a); c.pc=0xe613; n=2; break;
    case 0xe613: c.a&=0xf; nz(&c,c.a); c.pc=0xe615; n=2; break;
    case 0xe615: compare(&c,0xa); c.pc=0xe617; n=2; break;
    case 0xe617: c.pc=(c.p&1u) ? 0xe61e : 0xe619; n=(c.p&1u) ? 4 : 2; break;
    case 0xe619: c.p&=(uint8_t)~1u; c.pc=0xe61a; n=2; break;
    case 0xe61a: BOK(BRD(0x20ec)); adc(&c,v); c.pc=0xe61c; n=4; break;
    case 0xe61c: c.x=c.a; nz(&c,c.x); c.pc=0xe61d; n=2; break;
    case 0xe61d: c.p&=(uint8_t)~1u; c.pc=0xe61e; n=2; break;
    case 0xe61e: c.a=c.x; nz(&c,c.a); c.pc=0xe61f; n=2; break;
    case 0xe61f: BOK(dir_pop(b,&c,&c.x)); nz(&c,c.x); c.pc=0xe620; n=4; break;
    case 0xe620: BOK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi)); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0xcc1d: BOK(BWR(0x2256,c.a)); c.pc=0xcc20; n=5; break;
    case 0xcc20: BOK(BRD(0x2257)); c.a=v; nz(&c,v); c.pc=0xcc23; n=5; break;
    case 0xcc23: BOK(push(b,&c,0xcc) && push(b,&c,0x25)); c.pc=0xe600; n=7; break;
    case 0xcc26: BOK(BWR(0x2257,c.a)); c.pc=0xcc29; n=5; break;
    case 0xcc29: BOK(BRD(0x2258)); c.a=v; nz(&c,v); c.pc=0xcc2c; n=5; break;
    case 0xcc2c: BOK(push(b,&c,0xcc) && push(b,&c,0x2e)); c.pc=0xe600; n=7; break;
    case 0xcc2f: BOK(BWR(0x2258,c.a)); c.pc=0xcc32; n=5; break;
    case 0xcc32: BOK(BWR(0x20f8,0)); c.pc=0xcc34; n=4; break;
    case 0xcc34: BOK(BWR(0x20f9,0)); c.pc=0xcc36; n=4; break;
    case 0xcc36: BOK(BWR(0x20fa,0)); c.pc=0xcc38; n=4; break;
    case 0xcc38: BOK(BRD(0x2256)); c.a=v; nz(&c,v); c.pc=0xcc3b; n=5; break;
    case 0xcc3b: BOK(push(b,&c,0xcc) && push(b,&c,0x3c)); c.pc=0xcc97; n=8; break;
    case 0xcc97: BOK(BWR(0x20ee,c.a)); c.pc=0xcc99; n=4; break;
    case 0xcc99: BOK(BWR(0x20ed,0)); c.pc=0xcc9b; n=4; break;
    case 0xcc9b: BOK(BWR(0x20ec,0)); c.pc=0xcc9d; n=4; break;
    case 0xcc9d: BOK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi)); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0xcc3d: BOK(push(b,&c,0xcc) && push(b,&c,0x3e)); c.pc=0xcc7a; n=8; break;
    case 0xcc7a: BOK(BRD(0x20ee)); { uint8_t old=v; v=(uint8_t)((v<<1)); c.p=(uint8_t)((c.p&~1u)|(old>>7)); nz(&c,v); } BOK(BWR(0x20ee,v)); c.pc=0xcc7c; n=6; break;
    case 0xcc7c: BOK(BRD(0x20ed)); { uint8_t old=v; v=(uint8_t)((v<<1)|(c.p&1u)); c.p=(uint8_t)((c.p&~1u)|(old>>7)); nz(&c,v); } BOK(BWR(0x20ed,v)); c.pc=0xcc7e; n=6; break;
    case 0xcc7e: BOK(BRD(0x20ec)); { uint8_t old=v; v=(uint8_t)((v<<1)|(c.p&1u)); c.p=(uint8_t)((c.p&~1u)|(old>>7)); nz(&c,v); } BOK(BWR(0x20ec,v)); c.pc=0xcc80; n=6; break;
    case 0xcc80: BOK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi)); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0xcc3f: BOK(push(b,&c,0xcc) && push(b,&c,0x40)); c.pc=0xcc81; n=8; break;
    case 0xcc81: BOK(push(b,&c,0xcc) && push(b,&c,0x82)); c.pc=0xcc7a; n=8; break;
    case 0xcc83: BOK(BRD(0x20fa)); c.a=v; nz(&c,v); c.pc=0xcc85; n=4; break;
    case 0xcc85: c.p&=(uint8_t)~1u; c.pc=0xcc86; n=2; break;
    case 0xcc86: BOK(BRD(0x20ee)); adc(&c,v); c.pc=0xcc88; n=4; break;
    case 0xcc88: BOK(BWR(0x20fa,c.a)); c.pc=0xcc8a; n=4; break;
    case 0xcc8a: BOK(BRD(0x20f9)); c.a=v; nz(&c,v); c.pc=0xcc8c; n=4; break;
    case 0xcc8c: BOK(BRD(0x20ed)); adc(&c,v); c.pc=0xcc8e; n=4; break;
    case 0xcc8e: BOK(BWR(0x20f9,c.a)); c.pc=0xcc90; n=4; break;
    case 0xcc90: BOK(BRD(0x20f8)); c.a=v; nz(&c,v); c.pc=0xcc92; n=4; break;
    case 0xcc92: BOK(BRD(0x20ec)); adc(&c,v); c.pc=0xcc94; n=4; break;
    case 0xcc94: BOK(BWR(0x20f8,c.a)); c.pc=0xcc96; n=4; break;
    case 0xcc96: BOK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi)); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0xcc41: BOK(push(b,&c,0xcc) && push(b,&c,0x42)); c.pc=0xcc81; n=8; break;
    case 0xcc43: BOK(push(b,&c,0xcc) && push(b,&c,0x44)); c.pc=0xcc81; n=8; break;
    case 0xcc45: BOK(push(b,&c,0xcc) && push(b,&c,0x46)); c.pc=0xcc81; n=8; break;
    case 0xcc47: BOK(BRD(0x2257)); c.a=v; nz(&c,v); c.pc=0xcc4a; n=5; break;
    case 0xcc4a: BOK(push(b,&c,0xcc) && push(b,&c,0x4b)); c.pc=0xcc97; n=8; break;
    case 0xcc4c: BOK(push(b,&c,0xcc) && push(b,&c,0x4d)); c.pc=0xcc83; n=8; break;
    case 0xcc4e: BOK(BRD(0x20f8)); c.a=v; nz(&c,v); c.pc=0xcc50; n=4; break;
    case 0xcc50: BOK(BWR(0x20ec,c.a)); c.pc=0xcc52; n=4; break;
    case 0xcc52: BOK(BRD(0x20f9)); c.a=v; nz(&c,v); c.pc=0xcc54; n=4; break;
    case 0xcc54: BOK(BWR(0x20ed,c.a)); c.pc=0xcc56; n=4; break;
    case 0xcc56: BOK(BRD(0x20fa)); c.a=v; nz(&c,v); c.pc=0xcc58; n=4; break;
    case 0xcc58: BOK(BWR(0x20ee,c.a)); c.pc=0xcc5a; n=4; break;
    case 0xcc5a: BOK(push(b,&c,0xcc) && push(b,&c,0x5b)); c.pc=0xcc81; n=8; break;
    case 0xcc5c: BOK(push(b,&c,0xcc) && push(b,&c,0x5d)); c.pc=0xcc7a; n=8; break;
    case 0xcc5e: BOK(push(b,&c,0xcc) && push(b,&c,0x5f)); c.pc=0xcc81; n=8; break;
    case 0xcc60: BOK(push(b,&c,0xcc) && push(b,&c,0x61)); c.pc=0xcc7a; n=8; break;
    case 0xcc62: BOK(push(b,&c,0xcc) && push(b,&c,0x63)); c.pc=0xcc7a; n=8; break;
    case 0xcc64: BOK(push(b,&c,0xcc) && push(b,&c,0x65)); c.pc=0xcc81; n=8; break;
    case 0xcc66: BOK(BRD(0x2258)); c.a=v; nz(&c,v); c.pc=0xcc69; n=5; break;
    case 0xcc69: c.p|=1u; c.pc=0xcc6a; n=2; break;
    case 0xcc6a: adc(&c,0x69); c.pc=0xcc6c; n=2; break;
    case 0xcc6c: BOK(BWR(0x20ee,c.a)); c.pc=0xcc6e; n=4; break;
    case 0xcc6e: c.a=0; c.pc=0xcc6f; n=2; break;
    case 0xcc6f: adc(&c,0xff); c.pc=0xcc71; n=2; break;
    case 0xcc71: BOK(BWR(0x20ed,c.a)); c.pc=0xcc73; n=4; break;
    case 0xcc73: c.a=0; c.pc=0xcc74; n=2; break;
    case 0xcc74: adc(&c,0xff); c.pc=0xcc76; n=2; break;
    case 0xcc76: BOK(BWR(0x20ec,c.a)); c.pc=0xcc78; n=4; break;
    case 0xcc78: c.pc=0xcc83; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef BRD
#undef BWR
#undef BOK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* The boot track selector calls the same bank-one MSF conversion as
 * CD_GET_DIR. Its caller frame is $E17B rather than the loaded entry. */
TheronV1LoadedEntryResult theron_v1_native_syscard_msf_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles) return THERON_LOADED_ENTRY_INVALID;
    return directory_banked(b,cpu,cycles,true);
}
/* $8018 calls the RAM code loaded by the earlier $40CD CD_READ.
 * The two BSR frames and the outer game frame remain on the live stack.
 * The block transfers execute atomically at instruction boundaries. */
static TheronV1LoadedEntryResult loaded_ram_init(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t call[]={0x20,0x72,0x31};
    static const uint8_t body[]={0x44,0x03,0x44,0x0b,0x60,
        0x9c,0x0b,0x30,0x9c,0x0c,0x30,0x9c,0x0d,0x30,0x60,
        0x9c,0x7a,0x30,0x73,0x7a,0x30,0x7b,0x30,0x28,0x00,
        0xa9,0xff,0x8d,0xa3,0x30,0x73,0xa3,0x30,0xa4,0x30,
        0x4f,0x00,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x84 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof call;i++) CHECK(READ((uint16_t)(0x8018u+i),&v) && v==call[i]);
    for (unsigned i=0;i<sizeof body;i++) CHECK(READ((uint16_t)(0x3172u+i),&v) && v==body[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    bool inner=c.pc==0x3181 || c.pc==0x3184 || c.pc==0x318b ||
        c.pc==0x318d || c.pc==0x3190 || c.pc==0x3197;
    bool first=c.pc==0x3177 || c.pc==0x317a || c.pc==0x317d || c.pc==0x3180;
    unsigned off=(inner || first) ? 2u : 0u;
    CHECK(dir_frame(b,c.sp,off,0x801a) || c.pc==0x8018);
    CHECK(dir_frame(b,c.sp,off+(c.pc==0x8018 ? 0u : 2u),0x4013));
    if (inner || first) CHECK(dir_frame(b,c.sp,0,inner ? 0x3175 : 0x3173));
    switch (c.pc) {
    case 0x8018:
        CHECK(push(b,&c,0x80) && push(b,&c,0x1a)); c.pc=0x3172; n=7; break;
    case 0x3172:
        CHECK(push(b,&c,0x31) && push(b,&c,0x73)); c.pc=0x3177; n=8; break;
    case 0x3174:
        CHECK(push(b,&c,0x31) && push(b,&c,0x75)); c.pc=0x3181; n=8; break;
    case 0x3177: case 0x317a: case 0x317d:
        CHECK(WRITE((uint16_t)(0x300bu+(c.pc-0x3177u)/3u),0)); c.pc+=3; n=5; break;
    case 0x3181: CHECK(WRITE(0x307a,0)); c.pc=0x3184; n=5; break;
    case 0x318b: c.a=0xff; nz(&c,c.a); c.pc=0x318d; n=2; break;
    case 0x318d: CHECK(WRITE(0x30a3,c.a)); c.pc=0x3190; n=5; break;
    case 0x3184: case 0x3190: {
        uint16_t src=c.pc==0x3184 ? 0x307a : 0x30a3;
        unsigned length=c.pc==0x3184 ? 40u : 79u;
        CHECK(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
        for (unsigned i=0;i<length;i++)
            CHECK(READ((uint16_t)(src+i),&v) && WRITE((uint16_t)(src+i+1u),v));
        CHECK(dir_pop(b,&c,&c.x) && dir_pop(b,&c,&c.a) && dir_pop(b,&c,&c.y));
        c.pc=c.pc==0x3184 ? 0x318b : 0x3197; n=17u+6u*length; break;
    }
    case 0x3176: case 0x3180: case 0x3197:
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* $8021 calls the source expansion probe. Only the absent-card branch
 * is owned here. Register reads go to the live mapped I/O owner. */
static TheronV1LoadedEntryResult loaded_expansion_probe(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t call[]={0x20,0xf6,0x82};
    static const uint8_t body[]={0x20,0x5a,0xe0,0xe0,0x03,0x90,0x05,
        0x20,0xde,0xe0,0x90,0x27};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x84 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v;
    for (unsigned i=0;i<sizeof call;i++) CHECK(READ((uint16_t)(0x8021u+i),&v) && v==call[i]);
    for (unsigned i=0;i<sizeof body;i++) CHECK(READ((uint16_t)(0x82f6u+i),&v) && v==body[i]);
    TheronV1ColdCpu c=*cpu;
    bool sub=c.pc==0xe05a || c.pc==0xf02d || c.pc==0xf030 || c.pc==0xf033 ||
        c.pc==0xe0de || (c.pc>=0xfe92 && c.pc<=0xfec1);
    if (sub) {
        uint16_t ret=(c.pc==0xe05a || c.pc==0xf02d || c.pc==0xf030 ||
            c.pc==0xf033) ? 0x82f8 :
            dir_frame(b,c.sp,0,0x832b) ? 0x832b : 0x82ff;
        CHECK(dir_frame(b,c.sp,0,ret) && dir_frame(b,c.sp,2,0x8023) &&
            dir_frame(b,c.sp,4,0x4013));
    } else if (c.pc==0x8021) CHECK(dir_frame(b,c.sp,0,0x4013));
    else CHECK(dir_frame(b,c.sp,0,0x8023) && dir_frame(b,c.sp,2,0x4013));
    unsigned n;
    switch (c.pc) {
    case 0x8021: CHECK(push(b,&c,0x80) && push(b,&c,0x23)); c.pc=0x82f6; n=7; break;
    case 0x82f6: CHECK(push(b,&c,0x82) && push(b,&c,0xf8)); c.pc=0xe05a; n=7; break;
    case 0xe05a: c.pc=0xf02d; n=4; break;
    /* System Card source constants at $FEC2/$FEC3, as in the cold video owner. */
    case 0xf02d: c.x=3; nz(&c,c.x); c.pc=0xf030; n=5; break;
    case 0xf030: c.y=0; nz(&c,c.y); c.pc=0xf033; n=5; break;
    case 0xf033: c.sp=(uint8_t)(c.sp+2u); c.pc=0x82f9; n=7; break;
    case 0x82f9:
        c.p=(uint8_t)((c.p&~1u)|(c.x>=3 ? 1u : 0u));
        nz(&c,(uint8_t)(c.x-3u)); c.pc=0x82fb; n=2; break;
    case 0x82fb: c.pc=(c.p&1u) ? 0x82fd : 0x8302; n=(c.p&1u) ? 2 : 4; break;
    case 0x82fd: CHECK(push(b,&c,0x82) && push(b,&c,0xff)); c.pc=0xe0de; n=7; break;
    case 0xe0de: c.pc=0xfe92; n=4; break;
    case 0xfe92: case 0xfea5:
        CHECK(READ(c.pc==0xfe92 ? 0x18c5 : 0x18c1,&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xfe95: case 0xfea8: compare(&c,0xaa); c.pc+=2; n=2; break;
    case 0xfe99:
        CHECK(READ(0x18c6,&c.a)); nz(&c,c.a); c.pc=0xfe9c; n=5; break;
    case 0xfe9c: compare(&c,0x55); c.pc=0xfe9e; n=2; break;
    case 0xfe9e: c.pc=(c.p&2u) ? 0xfea0 : 0xfea5; n=(c.p&2u) ? 2 : 4; break;
    case 0xfea0:
        CHECK(READ(0x18c7,&c.x)); nz(&c,c.x); c.pc=0xfea3; n=5; break;
    case 0xfea3: c.pc=0xfeba; n=4; break;
    /* System Card 3 reads its identity byte at $FFF4 on this path.
     * The native machine exposes the pinned card identity without a ROM. */
    case 0xfeba: c.a=0x68; nz(&c,c.a); c.pc=0xfebd; n=5; break;
    case 0xfebd: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xfe97: case 0xfeaa:
        c.pc=(c.p&2u) ? (c.pc==0xfe97 ? 0xfe99 : 0xfeac) :
            (c.pc==0xfe97 ? 0xfea5 : 0xfebf);
        n=(c.p&2u) ? 2 : 4; break;
    case 0xfebf: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags */
    case 0xfec0: c.p|=1u; ++c.pc; n=2; break;
    case 0xfebe: case 0xfec1: {
        uint8_t lo,hi;
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    case 0x8300: c.pc=(c.p&1u) ? 0x8302 : 0x8329; n=(c.p&1u) ? 2 : 4; break;
    case 0x8329:
        CHECK(push(b,&c,0x83) && push(b,&c,0x2b)); c.pc=0xe0de; n=7; break;
    case 0x832c:
        CHECK(WRITE(0x3008,c.a)); c.pc=0x832f; n=5; break;
    case 0x832f: {
        uint8_t lo,hi;
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* $8302 prepares the live parameters for the bank-$80 helper at $5E57.
 * The helper remains a separate call boundary with its real JSR frame. */
static TheronV1LoadedEntryResult loaded_setup_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa9,0x30,0x85,0x0c,0xa9,0x83,0x85,0x0d,
        0xa9,0,0x8d,0xdb,0x4f,0xa9,0xa0,0x8d,0xdc,0x4f,
        0xa9,0,0x8d,0xd7,0x4f,0xa9,0x60,0x8d,0xd8,0x4f,0x20,0x57,0x5e};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x84 || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x8023) || !dir_frame(b,cpu->sp,2,0x4013))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    uint8_t v;
    uint8_t target=0;
    for (unsigned i=0;i<sizeof code;i++) {
        CHECK(theron_v1_scene_cold_bus_read(b,(uint16_t)(0x8302u+i),&v));
        if (i==sizeof code-2u) { CHECK(v==0x57 || v==0x27); target=v; }
        else CHECK(v==code[i]);
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x8302: case 0x8306: case 0x830a: case 0x830f: case 0x8314: case 0x8319:
        c.a=code[c.pc-0x8302u+1u]; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x8304: case 0x8308: case 0x830c: case 0x8311: case 0x8316: case 0x831b: {
        unsigned off=c.pc-0x8302u;
        uint16_t a=code[off]==0x85 ? (uint16_t)(0x2000u|code[off+1u]) :
            (uint16_t)(code[off+1u]|((uint16_t)code[off+2u]<<8));
        CHECK(theron_v1_scene_cold_bus_write(b,a,c.a));
        n=code[off]==0x85 ? 4 : 5; c.pc+=code[off]==0x85 ? 2 : 3; break;
    }
    case 0x831e:
        CHECK(push(b,&c,0x83) && push(b,&c,0x20));
        c.pc=(uint16_t)(0x5e00u|target); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Bank-$80 helper called at $831E. Its nested BSRs initialize the
 * parameter block and transfer the source palette to the live VCE. */
static TheronV1LoadedEntryResult loaded_bank_helper(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x84 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    CHECK(READ(0x831f,&v) && (v==0x57 || v==0x27));
    uint16_t base=(uint16_t)(0x5e00u|v), palette=(uint16_t)(base+0x38u);
    uint8_t code[]={0x9c,0x9c,0x4f,0x73,0x9c,0x4f,0x9d,0x4f,0x37,0,
        0x44,0x1a,0x44,0x0b,0xa5,0x0c,0x8d,0xd9,0x4f,0xa5,0x0d,0x8d,0xda,0x4f,0x60,
        0xad,0xdb,0x4f,0x8d,0xd5,0x4f,0xad,0xdc,0x4f,0x8d,0xd6,0x4f,0x60,
        0xa9,0xe0,0x8d,0x02,0x04,0xa9,0,0x8d,0x03,0x04,
        0xe3,(uint8_t)palette,(uint8_t)(palette>>8),0x04,0x04,0x40,0,0x60};
    for (unsigned i=0;i<sizeof code;i++) CHECK(READ((uint16_t)(base+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base),n=0;
    bool sub1=off>=0x26u && off<=0x37u, sub2=off>=0x19u && off<=0x25u;
    unsigned depth=sub1 || sub2 ? 2u : 0u;
    if (depth) CHECK(dir_frame(b,c.sp,0,(uint16_t)(base+(sub1 ? 0x0bu : 0x0du))));
    CHECK(dir_frame(b,c.sp,depth,0x8320) && dir_frame(b,c.sp,depth+2u,0x8023) &&
        dir_frame(b,c.sp,depth+4u,0x4013));
    switch (off) {
    case 0: CHECK(WRITE(0x4f9c,0)); c.pc+=3; n=5; break;
    case 3: case 0x30: {
        uint16_t src=off==3 ? 0x4f9c : palette;
        unsigned length=off==3 ? 55u : 64u;
        CHECK(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
        for (unsigned i=0;i<length;i++) {
            CHECK(READ((uint16_t)(src+i),&v));
            CHECK(WRITE(off==3 ? (uint16_t)(0x4f9du+i) : (uint16_t)(0x0404u+(i&1u)),v));
        }
        CHECK(dir_pop(b,&c,&c.x) && dir_pop(b,&c,&c.a) && dir_pop(b,&c,&c.y));
        /* TIA to VCE incurs one extra I/O cycle per byte. */
        c.pc+=7; n=17u+6u*length+(off==0x30 ? length : 0u); break;
    }
    case 0x0a: case 0x0c: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+(off==0x0a ? 0x26u : 0x19u)); n=8; break;
    }
    case 0x0e: case 0x13:
        CHECK(READ(off==0x0e ? 0x200c : 0x200d,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x10: case 0x15:
        CHECK(WRITE(off==0x10 ? 0x4fd9 : 0x4fda,c.a)); c.pc+=3; n=5; break;
    case 0x19: case 0x1f:
        CHECK(READ(off==0x19 ? 0x4fdb : 0x4fdc,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x1c: case 0x22:
        CHECK(WRITE(off==0x1c ? 0x4fd5 : 0x4fd6,c.a)); c.pc+=3; n=5; break;
    case 0x26: case 0x2b:
        c.a=off==0x26 ? 0xe0 : 0; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x28: case 0x2d:
        CHECK(WRITE(off==0x28 ? 0x0402 : 0x0403,c.a)); c.pc+=3; n=6; break;
    case 0x18: case 0x25: case 0x37:
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* $4313 calls the same regional helper from a different live stack.
 * The banked caller retains the $42BC/$429C/$4D60 frames. */
static bool loaded_loop_regional_root(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned depth,uint16_t *base)
{
    uint8_t lo,hi,op,tail[3];
    if (b && b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x80 &&
        b->mpr[3]==0x68 && b->mpr[4]==0x69 && b->mpr[5]==0x6a &&
        b->mpr[6]==0x6b && b->mpr[7]==0 && dir_frame(b,sp,depth,0x4670) &&
        dir_frame(b,sp,depth+2u,0x42bc) && dir_frame(b,sp,depth+4u,0x429c) &&
        theron_v1_native_stage_root_frame(b,sp,depth+2u) &&
        theron_v1_scene_cold_bus_read(b,0x466e,&op) && op==0x20 &&
        theron_v1_scene_cold_bus_read(b,0x466f,&lo) &&
        theron_v1_scene_cold_bus_read(b,0x4670,&hi) &&
        theron_v1_scene_cold_bus_read(b,0x4671,&tail[0]) && tail[0]==0x4c &&
        theron_v1_scene_cold_bus_read(b,0x4672,&tail[1]) && tail[1]==0xf9 &&
        theron_v1_scene_cold_bus_read(b,0x4673,&tail[2]) && tail[2]==0x40) {
        uint16_t target=(uint16_t)(lo|((uint16_t)hi<<8));
        if (target!=0x5729 && target!=0x56af) return false;
        if (base) *base=target;
        return true;
    }
    if (!b || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x68 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
        !dir_frame(b,sp,depth,0x4315) || !dir_frame(b,sp,depth+2u,0x42bc) ||
        !dir_frame(b,sp,depth+4u,0x429c) || !dir_frame(b,sp,depth+6u,0x4d60) ||
        !theron_v1_scene_cold_bus_read(b,0x4313,&op) || op!=0x20 ||
        !theron_v1_scene_cold_bus_read(b,0x4314,&lo) ||
        !theron_v1_scene_cold_bus_read(b,0x4315,&hi) ||
        !theron_v1_scene_cold_bus_read(b,0x4316,&tail[0]) || tail[0]!=0x4c ||
        !theron_v1_scene_cold_bus_read(b,0x4317,&tail[1]) || tail[1]!=0xf5 ||
        !theron_v1_scene_cold_bus_read(b,0x4318,&tail[2]) || tail[2]!=0x40)
        return false;
    uint16_t target=(uint16_t)(lo|((uint16_t)hi<<8));
    if (target!=0x5729 && target!=0x56af) return false;
    if (base) *base=target;
    return true;
}
/* Match a source span within one live CD RAM page. Preserve the bus's
 * byte-validity checks while avoiding a bus call for each instruction byte. */
static bool loaded_cd_code_matches(const TheronV1SceneColdMappedBus *b,
    uint16_t address,const uint8_t *expected,size_t size)
{
    if (!b || !b->bound || !expected) return false;
    unsigned bank=b->mpr[address>>13],offset=address&0x1fffu;
    if (bank<0x68u || bank>0x87u || size>8192u-offset) return false;
    unsigned index=(bank-0x68u)*8192u+offset;
    if (b->validity) {
        unsigned pos=index,end=index+(unsigned)size;
        const uint8_t *known=b->validity->cd_known;
        while (pos<end && (pos&7u)) {
            if (!(known[pos>>3]&(1u<<(pos&7u)))) return false;
            ++pos;
        }
        while (end-pos>=8u) {
            if (known[pos>>3]!=0xffu) return false;
            pos+=8u;
        }
        while (pos<end) {
            if (!(known[pos>>3]&(1u<<(pos&7u)))) return false;
            ++pos;
        }
    }
    return !memcmp(b->storage.cd_ram+index,expected,size);
}
/* The mapped foreground uses $831F as mutable data. Identify its regional
 * source by the selector's original instructions in the loaded code. */
static bool loaded_item_region(TheronV1SceneColdMappedBus *b,uint8_t *region)
{
    static const uint8_t selector[]={0x44,0xd9,0x44,0x3a,0x80,0xcd,0x80,0x91};
    if (!b || !region) return false;
    if (b->mpr[3]==0x68) {
        bool jp=loaded_cd_code_matches(b,0x5946,selector,sizeof selector);
        bool us=loaded_cd_code_matches(b,0x58cc,selector,sizeof selector);
        if (jp==us) return false;
        *region=jp ? 0x57 : 0x27;
        return true;
    }
    return theron_v1_scene_cold_bus_read(b,0x831f,region) &&
        (*region==0x57 || *region==0x27);
}
static bool loaded_loop_mapping(TheronV1SceneColdMappedBus *b)
{
    return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x80 && b->mpr[7]==0 &&
        ((b->mpr[3]==0x81 && b->mpr[4]==0x84) ||
         (b->mpr[3]==0x68 && b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b));
}
static bool loaded_loop_outer(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,uint16_t base)
{
    uint16_t direct=0;
    if (loaded_loop_regional_root(b,sp,depth,&direct)) return direct==base;
    uint8_t v;
    return b && b->mpr[3]==0x81 && b->mpr[4]==0x84 &&
        dir_frame(b,sp,depth,0x8326) && dir_frame(b,sp,depth+2u,0x8023) &&
        dir_frame(b,sp,depth+4u,0x4013) &&
        theron_v1_scene_cold_bus_read(b,0x831f,&v) &&
        ((v==0x57 && base==0x5729) || (v==0x27 && base==0x56af));
}
/* The source loop clears A/X and masks IRQs before calling $5729.
 * The caller resumes at $8327 with its actual return frame. */
static TheronV1LoadedEntryResult loaded_loop_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x62,0x82,0x78,0x20,0,0,0x80,0xf8};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x84 || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x8023) || !dir_frame(b,cpu->sp,2,0x4013))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    uint8_t target[2]={0};
    for (unsigned i=0;i<sizeof code;i++) {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x8321u+i),&v))
            return THERON_LOADED_ENTRY_INVALID;
        if (i==4 || i==5) target[i-4u]=v;
        else if (v!=code[i]) return THERON_LOADED_ENTRY_INVALID;
    }
    if (!((target[0]==0x29 && target[1]==0x57) ||
          (target[0]==0xaf && target[1]==0x56))) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x8321: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
    case 0x8322: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags */
    case 0x8323: c.p|=4u; ++c.pc; n=2; break;
    case 0x8324:
        if (!push(b,&c,0x83) || !push(b,&c,0x26)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)(target[0]|((uint16_t)target[1]<<8)); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* The loop helper forms a live pointer and reads its indexed word before
 * calling the parameter-copy subroutine. */
static TheronV1LoadedEntryResult loaded_loop_prefix(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t lo,hi,v;
    uint16_t base=0;
    if (!loaded_loop_regional_root(b,cpu->sp,0,&base)) {
        CHECK(READ(0x8325,&lo) && READ(0x8326,&hi));
        base=(uint16_t)(lo|((uint16_t)hi<<8));
        CHECK(loaded_loop_outer(b,cpu->sp,0,base));
    }
    CHECK(base==0x5729 || base==0x56af);
    CHECK((uint16_t)(cpu->pc-base)<=0x1fu);
    uint8_t code[]={0x8e,0x91,0x4f,0x0a,0xa8,0xad,0xd9,0x4f,0x85,0,
        0xad,0xda,0x4f,0x85,1,0x18,0xb1,0,0x6d,0xd9,0x4f,0x85,0x0c,
        0xc8,0xb1,0,0x6d,0xda,0x4f,0x85,0x0d,0x20,0,0x5e};
    uint16_t dest=base==0x5729 ? 0x5e70 : 0x5e40;
    code[32]=(uint8_t)dest;
    for (unsigned i=0;i<sizeof code;i++) CHECK(READ((uint16_t)(base+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: CHECK(WRITE(0x4f91,c.x)); c.pc+=3; n=5; break;
    case 3: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 4: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 5: case 10:
        CHECK(READ(c.pc==base+5u ? 0x4fd9 : 0x4fda,&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 8: case 13:
        CHECK(WRITE(c.pc==base+8u ? 0x2000 : 0x2001,c.a));
        c.pc+=2; n=4; break;
    case 15: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 16: case 24:
        CHECK(READ(0x2000,&lo) && READ(0x2001,&hi) &&
            READ((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 18: case 26:
        CHECK(READ(c.pc==base+18u ? 0x4fd9 : 0x4fda,&v));
        adc(&c,v); c.pc+=3; n=5; break;
    case 21: case 29:
        CHECK(WRITE(c.pc==base+21u ? 0x200c : 0x200d,c.a));
        c.pc+=2; n=4; break;
    case 23: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 31: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=dest; n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* The loop's parameter copy shares code with the setup helper, but has
 * a distinct live return frame. */
static TheronV1LoadedEntryResult loaded_loop_copy(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0xdb,0x4f,0x8d,0xd5,0x4f,
        0xad,0xdc,0x4f,0x8d,0xd6,0x4f,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    uint8_t v,lo,hi;
    uint16_t root=0,base,ret;
    if (loaded_loop_regional_root(b,cpu->sp,2,&root)) {
        base=root==0x5729 ? 0x5e70 : 0x5e40;
        ret=root==0x5729 ? 0x574a : 0x56d0;
    } else {
        CHECK(theron_v1_scene_cold_bus_read(b,0x831f,&v) && (v==0x57 || v==0x27));
        root=v==0x57 ? 0x5729 : 0x56af;
        base=v==0x57 ? 0x5e70 : 0x5e40;
        ret=v==0x57 ? 0x574a : 0x56d0;
    }
    CHECK(dir_frame(b,cpu->sp,0,ret) && loaded_loop_outer(b,cpu->sp,2,root));
    for (unsigned i=0;i<sizeof code;i++)
        CHECK(theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: case 6:
        CHECK(theron_v1_scene_cold_bus_read(b,c.pc==base ? 0x4fdb : 0x4fdc,&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 3: case 9:
        CHECK(theron_v1_scene_cold_bus_write(b,c.pc==base+3u ? 0x4fd5 : 0x4fd6,c.a));
        c.pc+=3; n=5; break;
    case 12:
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* The loop calls a source word test. Its BSR is a separate boundary. */
static TheronV1LoadedEntryResult loaded_loop_word_test(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t call[]={0x20,0xb9,0x57,0xf0,0x11};
    static const uint8_t body[]={0xc2,0xb2,0x0c,0xc8,0x11,0x0c,0xd0,0x01,
        0x60,0x44,0x17,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    uint8_t v,lo,hi;
    uint16_t root=0;
    bool direct=false;
    for (unsigned d=0;d<=4;d+=2)
        if (loaded_loop_regional_root(b,cpu->sp,d,&root)) { direct=true; break; }
    if (!direct) {
        CHECK(READ(0x831f,&v) && (v==0x57 || v==0x27));
        root=v==0x57 ? 0x5729 : 0x56af;
    }
    uint16_t caller=(uint16_t)(root+0x22u);
    uint16_t target=root==0x5729 ? 0x57b9 : 0x573f;
    if (cpu->pc==caller) {
        CHECK(loaded_loop_outer(b,cpu->sp,0,root));
        for (unsigned j=0;j<sizeof call;j++) {
            uint8_t expected=j==1 ? (uint8_t)target : j==2 ? (uint8_t)(target>>8) : call[j];
            CHECK(READ((uint16_t)(caller+j),&v) && v==expected);
        }
        TheronV1ColdCpu c=*cpu;
        CHECK(push(b,&c,(uint8_t)((caller+2u)>>8)) && push(b,&c,(uint8_t)(caller+2u)));
        c.pc=target; *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
    }
    bool nested=cpu->pc>=target+0x22u && cpu->pc<=target+0x3eu;
    unsigned depth=nested ? 2u : 0u;
    static const uint8_t nested_code[]={0xc2,0x18,0xb1,0x0c,0x6d,0xd9,0x4f,
        0x85,0x0a,0xc8,0xb1,0x0c,0x6d,0xda,0x4f,0x85,0x0b,0x18,0xa5,
        0x0c,0x69,0x02,0x85,0x0c,0x90,0x02,0xe6,0x0d,0x60};
    if (nested) {
        CHECK(dir_frame(b,cpu->sp,0,(uint16_t)(target+10u)));
        for (unsigned j=0;j<sizeof nested_code;j++)
            CHECK(READ((uint16_t)(target+0x22u+j),&v) && v==nested_code[j]);
    }
    CHECK(dir_frame(b,cpu->sp,depth,(uint16_t)(caller+2u)) &&
        loaded_loop_outer(b,cpu->sp,depth+2u,root));
    for (unsigned j=0;j<sizeof body;j++) CHECK(READ((uint16_t)(target+j),&v) && v==body[j]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (nested) {
        uint16_t base=(uint16_t)(target+0x22u);
        switch ((uint16_t)(c.pc-base)) {
        case 0: c.y=0; ++c.pc; n=2; break;
        case 1: case 0x11: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 2: case 0x0a:
            CHECK(READ(0x200c,&lo) && READ(0x200d,&hi) &&
                READ((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 4: case 0x0c:
            CHECK(READ(c.pc==base+4u ? 0x4fd9 : 0x4fda,&v));
            adc(&c,v); c.pc+=3; n=5; break;
        case 7: case 0x0f: case 0x16:
            CHECK(theron_v1_scene_cold_bus_write(b,c.pc==base+7u ? 0x200a :
                c.pc==base+0x0fu ? 0x200b : 0x200c,c.a));
            c.pc+=2; n=4; break;
        case 9: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x12:
            CHECK(READ(0x200c,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x14: adc(&c,2); c.pc+=2; n=2; break;
        case 0x18: c.pc=(uint16_t)(base+((c.p&1u) ? 0x1au : 0x1cu));
            n=(c.p&1u) ? 2 : 4; break;
        case 0x1a:
            CHECK(READ(0x200d,&v)); ++v;
            CHECK(theron_v1_scene_cold_bus_write(b,0x200d,v));
            nz(&c,v); c.pc+=2; n=6; break;
        case 0x1c:
            CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
        *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
    }
    switch ((uint16_t)(c.pc-target)) {
    case 0: c.y=0; ++c.pc; n=2; break; /* CLY preserves flags */
    case 1:
        CHECK(READ(0x200c,&lo) && READ(0x200d,&hi) &&
            READ((uint16_t)(lo|((uint16_t)hi<<8)),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 3: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 4:
        CHECK(READ(0x200c,&lo) && READ(0x200d,&hi) &&
            READ((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&v));
        c.a|=v; nz(&c,c.a); c.pc+=2; n=7; break;
    case 6: c.pc=(uint16_t)(target+((c.p&2u) ? 8u : 9u)); n=(c.p&2u) ? 2 : 4; break;
    case 9: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(target+0x22u); n=8; break;
    }
    case 8: case 11:
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Preserve the current list pointer around the next source BSR. */
static TheronV1LoadedEntryResult loaded_loop_save(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    uint8_t v;
    bool jp=cpu->pc>=0x574eu && cpu->pc<=0x5756u;
    uint16_t base=jp ? 0x574e : 0x56d4;
    uint16_t dest=jp ? 0x57a6 : 0x572c;
    uint16_t root=jp ? 0x5729 : 0x56af;
    uint8_t code[]={0xf0,0x11,0xa5,0x0c,0x48,0xa5,0x0d,0x48,0x44,0x4e};
    for (unsigned j=0;j<sizeof code;j++)
        CHECK(theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) && v==code[j]);
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned depth=off>=8u ? 2u : off>=5u ? 1u : 0u;
    CHECK(loaded_loop_outer(b,cpu->sp,depth,root));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: c.pc=(uint16_t)(base+((c.p&2u) ? 0x13u : 2u)); n=(c.p&2u) ? 4 : 2; break;
    case 2: case 5:
        CHECK(theron_v1_scene_cold_bus_read(b,off==2 ? 0x200c : 0x200d,&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 4: case 7: CHECK(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 8: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=dest; n=8; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Dispatch the live list item through the source's indexed jump table. */
/* Exchange the decoded word with the list pointer before dispatch. */
static TheronV1LoadedEntryResult loaded_loop_exchange(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x0a,0xa6,0x0c,0x22,0x85,0x0a,0x86,0x0c,
        0xa5,0x0b,0xa6,0x0d,0x22,0x85,0x0b,0x86,0x0d,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    uint8_t v;
    bool jp=cpu->pc>=0x57a6u && cpu->pc<=0x57b8u;
    uint16_t base=jp ? 0x57a6 : 0x572c;
    CHECK(dir_frame(b,cpu->sp,0,jp ? 0x5757 : 0x56dd) &&
        loaded_loop_outer(b,cpu->sp,4,jp ? 0x5729 : 0x56af));
    for (unsigned j=0;j<sizeof code;j++)
        CHECK(theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) && v==code[j]);
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base),n;
    switch (off) {
    case 0: case 9:
        CHECK(theron_v1_scene_cold_bus_read(b,off==0 ? 0x200a : 0x200b,&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: case 11:
        CHECK(theron_v1_scene_cold_bus_read(b,off==2 ? 0x200c : 0x200d,&c.x));
        nz(&c,c.x); c.pc+=2; n=4; break;
    case 4: case 13: v=c.a; c.a=c.x; c.x=v; ++c.pc; n=3; break;
    case 5: case 14:
        CHECK(theron_v1_scene_cold_bus_write(b,off==5 ? 0x200a : 0x200b,c.a));
        c.pc+=2; n=4; break;
    case 7: case 16:
        CHECK(theron_v1_scene_cold_bus_write(b,off==7 ? 0x200c : 0x200d,c.x));
        c.pc+=2; n=4; break;
    case 18: {
        uint8_t lo,hi;
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Call the item dispatcher after the pointer exchange has returned. */
static TheronV1LoadedEntryResult loaded_loop_item_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    bool jp=cpu->pc==0x5758u;
    uint16_t root=jp ? 0x5729 : 0x56af;
    if (!loaded_loop_outer(b,cpu->sp,2,root)) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x5758 : 0x56de, dest=jp ? 0x57f8 : 0x577e;
    if (!theron_v1_scene_cold_bus_read(b,base,&v) || v!=0x20 ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(base+1u),&lo) ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(base+2u),&hi) ||
        (uint16_t)(lo|((uint16_t)hi<<8))!=dest) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint16_t ret=(uint16_t)(base+2u);
    if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
        return THERON_LOADED_ENTRY_INVALID;
    c.pc=dest; *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
}
static TheronV1LoadedEntryResult loaded_loop_dispatch(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x0c,0x85,0x18,0xa5,0x0d,0x85,0x19,
        0xb2,0x18,0xd0,0x01,0x60,0x0a,0xaa,0xa5,0x18,0x48,0xa5,0x19,
        0x48,0x7c,0,0};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool jp=cpu->pc>=0x57f8u;
    uint16_t root=jp ? 0x5729 : 0x56af;
    uint16_t base=jp ? 0x57f8 : 0x577e, table=jp ? 0x5810 : 0x5796;
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned depth=off>=0x15u ? 2u : off>=0x12u ? 1u : 0u;
    bool nested=dir_frame(b,cpu->sp,depth,jp ? 0x585d : 0x57e3);
    if (nested) {
        CHECK(off>=8u && dir_frame(b,cpu->sp,depth+6u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+10u,root));
    } else {
        CHECK((dir_frame(b,cpu->sp,depth,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+4u,root)) ||
            (dir_frame(b,cpu->sp,depth,jp ? 0x579c : 0x5722) &&
            loaded_loop_outer(b,cpu->sp,depth+5u,root)));
    }
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t expected=j==22 ? (uint8_t)table : j==23 ? (uint8_t)(table>>8) : code[j];
        CHECK(READ((uint16_t)(base+j),&v) && v==expected);
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: case 4: case 0x0f: case 0x12:
        CHECK(READ(off==0 ? 0x200c : off==4 ? 0x200d : off==0x0f ? 0x2018 : 0x2019,&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: case 6:
        CHECK(WRITE(off==2 ? 0x2018 : 0x2019,c.a)); c.pc+=2; n=4; break;
    case 8:
        CHECK(READ(0x2018,&lo) && READ(0x2019,&hi) &&
            READ((uint16_t)(lo|((uint16_t)hi<<8)),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x0a: c.pc=(uint16_t)(base+((c.p&2u) ? 0x0cu : 0x0du)); n=(c.p&2u) ? 2 : 4; break;
    case 0x0c:
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0x0d:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a);
        ++c.pc; n=2; break;
    case 0x0e: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x11: case 0x14: CHECK(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 0x15:
        CHECK(READ((uint16_t)(table+c.x),&lo) && READ((uint16_t)(table+c.x+1u),&hi));
        c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Form the nested item pointer while preserving the previous pointer on
 * the live stack. The indexed table selects this source handler. */
static TheronV1LoadedEntryResult loaded_loop_nested_pointer(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x18,0x48,0xa5,0x19,0x48,0xa0,1,
        0xb1,0x18,0xaa,0xc8,0xb1,0x18,0xa8,0x8a,0x18,0x6d,0xd9,0x4f,
        0x85,0x18,0x98,0x6d,0xda,0x4f,0x85,0x19,0x20,0,0x58};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    bool jp=cpu->pc>=0x583fu && cpu->pc<=0x585bu;
    uint16_t base=jp ? 0x583f : 0x57c5, root=jp ? 0x5729 : 0x56af;
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned depth=off>=6u ? 2u : off>=3u ? 1u : 0u;
    G(dir_frame(b,cpu->sp,depth+2u,jp ? 0x575a : 0x56e0) &&
      loaded_loop_outer(b,cpu->sp,depth+6u,root));
    uint8_t v,lo,hi;
    uint16_t table=jp ? 0x5810 : 0x5796;
    G(R((uint16_t)(table+0x18u),&lo) && R((uint16_t)(table+0x19u),&hi) &&
      (uint16_t)(lo|((uint16_t)hi<<8))==base);
    for(unsigned i=0;i<sizeof code;i++) {
        uint8_t expected=i==0x1du ? (jp ? 0x00 : 0x86) :
            i==0x1eu ? (jp ? 0x58 : 0x57) : code[i];
        G(R((uint16_t)(base+i),&v) && v==expected);
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(off) {
    case 0: case 3: G(R(off==0 ? 0x2018 : 0x2019,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: case 5: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 6: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 8: case 12:
        G(R(0x2018,&lo) && R(0x2019,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 10: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 11: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 14: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 15: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 16: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 17: case 23:
        G(R(off==17 ? 0x4fd9 : 0x4fda,&v)); adc(&c,v); c.pc+=3; n=5; break;
    case 20: case 26: G(W(off==20 ? 0x2018 : 0x2019,c.a)); c.pc+=2; n=4; break;
    case 22: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 28: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=jp ? 0x5800 : 0x5786; n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}
/* Copy the nested item's fields before entering its next service. */
static TheronV1LoadedEntryResult loaded_loop_nested_fields(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,bool fields)
{
    static const uint8_t copy[]={0xa0,1,0xb1,0x18,0x8d,0x8b,0x4f,0xc8,
        0xb1,0x18,0x8d,0x8c,0x4f,0xc8,0xb1,0x18,0x8d,0x8d,0x4f,0xc8,
        0xb1,0x18,0x8d,0x8e,0x4f,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint16_t handler=jp ? 0x58eb : 0x5871, base=jp ? 0x586e : 0x57f4;
    uint16_t root=jp ? 0x5729 : 0x56af;
    unsigned depth=fields ? 2u : 0u;
    if(fields) G(dir_frame(b,cpu->sp,0,(uint16_t)(handler+1u)));
    G(dir_frame(b,cpu->sp,depth+2u,jp ? 0x585d : 0x57e3) &&
      dir_frame(b,cpu->sp,depth+8u,jp ? 0x575a : 0x56e0) &&
      loaded_loop_outer(b,cpu->sp,depth+12u,root));
    uint8_t v,lo,hi;
    for(unsigned i=0;i<sizeof copy;i++) G(R((uint16_t)(base+i),&v) && v==copy[i]);
    uint8_t code[]={0x44,0x81,0x44,0x99,0x20,0x55,0x55};
    if(!jp) { code[5]=0xdb; code[6]=0x54; }
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(handler+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if(!fields) {
        unsigned off=(uint16_t)(c.pc-handler);
        if(off==0 || off==2) {
            uint16_t ret=(uint16_t)(c.pc+1u);
            G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=off==0 ? base : (jp ? 0x5888 : 0x580e); n=8;
        } else if(off==4) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=jp ? 0x5555 : 0x54db; n=7;
        } else return THERON_LOADED_ENTRY_INVALID;
    } else {
        unsigned off=(uint16_t)(c.pc-base);
        switch(off) {
        case 0: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
        case 2: case 8: case 14: case 20:
            G(R(0x2018,&lo) && R(0x2019,&hi) &&
              R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 4: case 10: case 16: case 22:
            G(W((uint16_t)(0x4f8bu+(off-4u)/6u),c.a)); c.pc+=3; n=5; break;
        case 7: case 13: case 19: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 25:
            G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}
/* Copy the two trailing fields using the live index from the first copy. */
static TheronV1LoadedEntryResult loaded_loop_nested_tail(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xc8,0xb1,0x18,0x8d,0x92,0x4f,
        0xc8,0xb1,0x18,0x8d,0x8a,0x4f,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint16_t handler=jp ? 0x58eb : 0x5871, base=jp ? 0x5888 : 0x580e;
    G(dir_frame(b,cpu->sp,0,(uint16_t)(handler+3u)) &&
      dir_frame(b,cpu->sp,4,jp ? 0x585d : 0x57e3) &&
      dir_frame(b,cpu->sp,10,jp ? 0x575a : 0x56e0) &&
      loaded_loop_outer(b,cpu->sp,14,jp ? 0x5729 : 0x56af));
    uint8_t v,lo,hi;
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(base+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch((uint16_t)(c.pc-base)) {
    case 0: case 6: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 1: case 7:
        G(R(0x2018,&lo) && R(0x2019,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 3: case 9:
        G(W(c.pc==base+3u ? 0x4f92 : 0x4f8a,c.a)); c.pc+=3; n=5; break;
    case 12:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}
static bool loaded_item_post11_frame(TheronV1SceneColdMappedBus *,uint8_t,unsigned,bool);
/* The foreground selector retains the saved stream pointer below its return. */
static bool loaded_loop_record_parent(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    if (dir_frame(b,sp,depth,jp ? 0x5971 : 0x58f7))
        return dir_frame(b,sp,depth+2u,jp ? 0x5949 : 0x58cf) &&
            dir_frame(b,sp,depth+6u,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,sp,depth+8u,0x3a79) &&
            loaded_loop_outer(b,sp,depth+10u,jp ? 0x5729 : 0x56af);
    return dir_frame(b,sp,depth,jp ? 0x58d4 : 0x585a) &&
        dir_frame(b,sp,depth+4u,jp ? 0x575a : 0x56e0) &&
        loaded_loop_outer(b,sp,depth+8u,jp ? 0x5729 : 0x56af);
}
/* Finish the last regional pointer test before the work service. */
static TheronV1LoadedEntryResult loaded_loop_record_test_last(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jp_code[]={0xa5,0xf8,0xc9,0x50,0xd0,0xe5,
        0xa5,0xf9,0xc9,0x81,0xd0,0xdf,0xa9,0xff,0x8d,0xf4,0x50,0x44,0x99,0x18,0x60};
    static const uint8_t us_code[]={0xa5,0xf8,0xc9,0x03,0xd0,0xeb,
        0xa9,0xff,0x8d,0xc2,0x50,0x44,0xbe,0x18,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x50df : 0x50b3, caller=jp ? 0x503a : 0x5033;
    bool returning=cpu->pc>=caller && cpu->pc<=caller+3u;
    unsigned depth=returning ? 0u : 2u;
    if ((!returning && !dir_frame(b,cpu->sp,0,(uint16_t)(caller+2u))) ||
        !loaded_loop_record_parent(b,cpu->sp,depth,jp))
        return THERON_LOADED_ENTRY_INVALID;
    const uint8_t *code=jp ? jp_code : us_code;
    unsigned len=jp ? sizeof jp_code : sizeof us_code;
    uint8_t v;
    for (unsigned i=0;i<len;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    uint8_t call[]={0x20,(uint8_t)base,(uint8_t)(base>>8),0x90,0xe4,0xad,
        jp ? 0xf4 : 0xc2,0x50};
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(caller+i),&v) || v!=call[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n,off=(uint16_t)(c.pc-(returning ? caller : base));
    if (returning) {
        if (off==0u) {
            uint16_t ret=(uint16_t)(caller+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=base; n=7;
        } else if (off==3u) {
            c.pc=(c.p&1u) ? (uint16_t)(caller+5u) : (uint16_t)(caller-23u);
            n=(c.p&1u) ? 2 : 4;
        } else return THERON_LOADED_ENTRY_INVALID;
    } else if (c.pc==(jp ? 0x50cau : 0x50a4u)) { c.p|=1u; ++c.pc; n=2; }
    else if (c.pc==(jp ? 0x50cbu : 0x50a5u) || off==(jp ? 20u : 14u)) {
        uint8_t lo,hi;
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else if (off==0u || (jp && off==6u)) {
        if (!theron_v1_scene_cold_bus_read(b,off==0 ? 0x20f8 : 0x20f9,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4;
    } else if (off==2u || (jp && off==8u)) {
        compare(&c,off==2 ? (jp ? 0x50 : 0x03) : 0x81); c.pc+=2; n=2;
    } else if (off==4u || (jp && off==10u)) {
        c.pc=(c.p&2u) ? (uint16_t)(c.pc+2u) : (jp ? 0x50cau : 0x50a4u);
        n=(c.p&2u) ? 2 : 4;
    } else if (off==(jp ? 12u : 6u)) { c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; }
    else if (off==(jp ? 14u : 8u)) {
        if (!theron_v1_scene_cold_bus_write(b,jp ? 0x50f4 : 0x50c2,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5;
    } else if (off==(jp ? 17u : 11u)) {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=jp ? 0x508b : 0x507e; n=8;
    } else if (off==(jp ? 19u : 13u)) { c.p&=(uint8_t)~1u; ++c.pc; n=2; }
    else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Advance the source work pointer using the regional helper. */
static TheronV1LoadedEntryResult loaded_loop_record_increment(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jp_code[]={0x18,0xa5,0x00,0x69,0x02,0x85,0x00,0x90,0x02,0xe6,0x01,0x60};
    static const uint8_t us_code[]={0xe6,0x00,0xd0,0x02,0xe6,0x01,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x508b : 0x507e;
    bool last=dir_frame(b,cpu->sp,0,jp ? 0x50f1 : 0x50bf);
    bool record=dir_frame(b,cpu->sp,0,jp ? 0x505e : 0x5054);
    bool selected=dir_frame(b,cpu->sp,0,jp ? 0x50b2 : 0x5092);
    if (selected) {
        if ((!dir_frame(b,cpu->sp,2,jp ? 0x5032 : 0x502b) &&
             !dir_frame(b,cpu->sp,2,jp ? 0x5075 : 0x5068)) ||
            !loaded_loop_record_parent(b,cpu->sp,4,jp))
            return THERON_LOADED_ENTRY_INVALID;
    } else if (record) {
        if (!loaded_loop_record_parent(b,cpu->sp,2,jp))
            return THERON_LOADED_ENTRY_INVALID;
    } else if ((!last && !dir_frame(b,cpu->sp,0,jp ? 0x50dc : 0x50b0)) ||
        !dir_frame(b,cpu->sp,2,last ? (jp ? 0x503c : 0x5035) : (jp ? 0x5037 : 0x5030)) ||
        !loaded_loop_record_parent(b,cpu->sp,4,jp))
        return THERON_LOADED_ENTRY_INVALID;
    const uint8_t *code=jp ? jp_code : us_code;
    unsigned len=jp ? sizeof jp_code : sizeof us_code;
    uint8_t v;
    for (unsigned i=0;i<len;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base),n;
    if (jp && off==0) { c.p&=(uint8_t)~1u; ++c.pc; n=2; }
    else if (jp && off==1) {
        if (!theron_v1_scene_cold_bus_read(b,0x2000,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4;
    } else if (jp && off==3) { adc(&c,2); c.pc+=2; n=2; }
    else if (jp && off==5) {
        if (!theron_v1_scene_cold_bus_write(b,0x2000,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4;
    } else if (off==(jp ? 7u : 2u)) {
        bool take=jp ? !(c.p&1u) : !(c.p&2u);
        c.pc=(uint16_t)(base+off+(take ? 4u : 2u)); n=take ? 4 : 2;
    } else if ((!jp && off==0) || off==(jp ? 9u : 4u)) {
        uint16_t addr=(!jp && off==0) ? 0x2000 : 0x2001;
        if (!theron_v1_scene_cold_bus_read(b,addr,&v)) return THERON_LOADED_ENTRY_INVALID;
        ++v;
        if (!theron_v1_scene_cold_bus_write(b,addr,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=2; n=6;
    } else if (off==len-1u) {
        uint8_t lo,hi;
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Check the next source pointer and preserve the live retry branch. */
static TheronV1LoadedEntryResult loaded_loop_record_test_final(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jp_code[]={0x38,0x60,0xa5,0xf8,0xc9,0x4e,0xd0,0xf8,
        0xa5,0xf9,0xc9,0x81,0xd0,0xf2,0x9c,0xf4,0x50,0x44,0xae,0x18,0x60};
    static const uint8_t us_code[]={0x38,0x60,0xa5,0xf8,0xc9,0x02,0xd0,0xf8,
        0x9c,0xc2,0x50,0x44,0xcd,0x18,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x50cc : 0x50a6, caller=jp ? 0x5035 : 0x502e;
    bool returning=cpu->pc>=caller && cpu->pc<=caller+5u;
    unsigned depth=returning ? 0u : 2u;
    if ((!returning && !dir_frame(b,cpu->sp,0,(uint16_t)(caller+2u))) ||
        !loaded_loop_record_parent(b,cpu->sp,depth,jp))
        return THERON_LOADED_ENTRY_INVALID;
    const uint8_t *code=jp ? jp_code : us_code;
    unsigned len=jp ? sizeof jp_code : sizeof us_code;
    uint8_t v;
    for (unsigned i=0;i<len;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base-2u+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    uint16_t next=jp ? 0x50df : 0x50b3;
    uint8_t call[]={0x20,(uint8_t)base,(uint8_t)(base>>8),0x90,0xe9,0x20,
        (uint8_t)next,(uint8_t)(next>>8)};
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(caller+i),&v) || v!=call[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n,off=(uint16_t)(c.pc-(returning ? caller : base));
    if (returning) {
        if (off==0u || off==5u) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=off==0 ? base : next; n=7;
        } else if (off==3u) {
            c.pc=(uint16_t)(caller+((c.p&1u) ? 5 : -18)); n=(c.p&1u) ? 2 : 4;
        } else return THERON_LOADED_ENTRY_INVALID;
    } else if (c.pc==base-2u) { c.p|=1u; ++c.pc; n=2; }
    else if (c.pc==base-1u || off==(jp ? 18u : 12u)) {
        uint8_t lo,hi;
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else if (off==0u || (jp && off==6u)) {
        if (!theron_v1_scene_cold_bus_read(b,off==0 ? 0x20f8 : 0x20f9,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4;
    } else if (off==2u || (jp && off==8u)) {
        compare(&c,off==2 ? (jp ? 0x4e : 0x02) : 0x81); c.pc+=2; n=2;
    } else if (off==4u || (jp && off==10u)) {
        c.pc=(c.p&2u) ? (uint16_t)(c.pc+2u) : (uint16_t)(base-2u);
        n=(c.p&2u) ? 2 : 4;
    } else if (off==(jp ? 12u : 6u)) {
        if (!theron_v1_scene_cold_bus_write(b,jp ? 0x50f4 : 0x50c2,0))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5;
    } else if (off==(jp ? 15u : 9u)) {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=jp ? 0x508b : 0x507e; n=8;
    } else if (off==(jp ? 17u : 11u)) { c.p&=(uint8_t)~1u; ++c.pc; n=2; }
    else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Read the source's packed small glyph through its live mapped address.
 * The bitmap asset contains only the authenticated font region. */
static bool loaded_record_small_byte(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,uint8_t *out)
{
    uint8_t lo,hi,ol,oh;
    if (!theron_v1_scene_cold_bus_read(b,0x20ec,&lo) ||
        !theron_v1_scene_cold_bus_read(b,0x20ed,&hi) ||
        !theron_v1_scene_cold_bus_read(b,0x20f8,&ol) ||
        !theron_v1_scene_cold_bus_read(b,0x20f9,&oh) || c->y>=18u) return false;
    uint16_t ordinal=(uint16_t)(ol|((uint16_t)oh<<8));
    uint16_t addr=(uint16_t)((lo|((uint16_t)hi<<8))+c->y);
    unsigned physical=(unsigned)b->mpr[addr>>13]*8192u+(addr&8191u);
    return physical==0x30000u+(unsigned)ordinal*18u+c->y &&
        theron_v1_jp_font_asset_small_byte(b->jp_font,ordinal,c->y,out);
}
/* SysCard $F2CC expands six groups of three packed bitmap bytes into
 * four output bytes each, then clears the remaining eight bytes. */
static TheronV1LoadedEntryResult loaded_record_jp_small(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    bool service=cpu->pc>=0xf300u && cpu->pc<=0xf308u;
    unsigned depth=0;
    if (service) {
        uint8_t lo,hi;
        CHECK(READ((uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) &&
            READ((uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi));
        uint16_t ret=(uint16_t)(lo|((uint16_t)hi<<8));
        CHECK(ret==0xf2d1 || ret==0xf2d9 || ret==0xf2eb || ret==0xf2f2);
        depth=ret==0xf2d9 ? 3u : 2u;
    } else if (cpu->pc>=0xf2d6u && cpu->pc<=0xf2e0u) depth=1u;
    CHECK(dir_frame(b,cpu->sp,depth,0xf1c7) &&
        dir_frame(b,cpu->sp,depth+2u,0x52fe) &&
        dir_frame(b,cpu->sp,depth+4u,0x527c) &&
        dir_frame(b,cpu->sp,depth+8u,0x5103) &&
        dir_frame(b,cpu->sp,depth+14u,0x505c));
    TheronV1SceneColdMappedBus view=*b;
    view.mpr[3]=0x68; view.mpr[4]=0x69; view.mpr[5]=0x6a; view.mpr[6]=0x6b;
    CHECK(loaded_loop_record_parent(&view,cpu->sp,depth+16u,true));
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    unsigned n;
    switch (c.pc) {
    case 0xf2cc: c.y=0; ++c.pc; n=2; break;
    case 0xf2cd: case 0xf2d2: case 0xf2da:
        CHECK(loaded_record_small_byte(b,&c,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xf2cf: case 0xf2d4: case 0xf2dc: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xf2d0: case 0xf2d8: case 0xf2ea: case 0xf2f1: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=0xf300; n=8; break;
    }
    case 0xf2d5: CHECK(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 0xf2d6: case 0xf2ef: c.a&=0xf0u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xf2dd: CHECK(WRITE(0x22bd,c.a)); c.pc+=3; n=5; break;
    case 0xf2e0: CHECK(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0xf2e1: c.x=4; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0xf2e3:
        CHECK(READ(0x22bd,&v)); c.p=(uint8_t)((c.p&~1u)|(v>>7));
        v=(uint8_t)(v<<1); CHECK(WRITE(0x22bd,v)); nz(&c,v); c.pc+=3; n=7; break;
    case 0xf2e6: {
        uint8_t carry=c.a>>7; c.a=(uint8_t)((c.a<<1)|(c.p&1u));
        c.p=(uint8_t)((c.p&~1u)|carry); nz(&c,c.a); ++c.pc; n=2; break;
    }
    case 0xf2e7: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xf2e8: c.pc=(c.p&2u) ? 0xf2ea : 0xf2e3; n=(c.p&2u) ? 2 : 4; break;
    case 0xf2ec: CHECK(READ(0x22bd,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xf2f3: c.p=(uint8_t)((c.p&~1u)|(c.y>=0x12u ? 1u : 0u));
        nz(&c,(uint8_t)(c.y-0x12u)); c.pc+=2; n=2; break;
    case 0xf2f5: c.pc=(c.p&1u) ? 0xf2f7 : 0xf2cd; n=(c.p&1u) ? 2 : 4; break;
    case 0xf2f7: c.a=0; ++c.pc; n=2; break;
    case 0xf2f8: c.y=7; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0xf2fa:
        CHECK(READ(0x20fa,&lo) && READ(0x20fb,&hi) &&
            WRITE((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a));
        c.pc+=2; n=7; break;
    case 0xf2fc: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xf2fd: c.pc=(c.p&0x80u) ? 0xf2ff : 0xf2fa; n=(c.p&0x80u) ? 2 : 4; break;
    case 0xf2ff: case 0xf308:
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0xf300:
        CHECK(READ(0x20fa,&lo) && READ(0x20fb,&hi) &&
            WRITE((uint16_t)(lo|((uint16_t)hi<<8)),c.a));
        c.pc+=2; n=7; break;
    case 0xf302: CHECK(READ(0x20fa,&v)); ++v; CHECK(WRITE(0x20fa,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 0xf304: c.pc=(c.p&2u) ? 0xf306 : 0xf308; n=(c.p&2u) ? 2 : 4; break;
    case 0xf306: CHECK(READ(0x20fb,&v)); ++v; CHECK(WRITE(0x20fb,v)); nz(&c,v); c.pc+=2; n=6; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef WRITE
#undef READ
#undef CHECK
    return THERON_LOADED_ENTRY_STEP;
}
/* Timed font transfer. The source selects and restores its MPR windows.
 * Glyph reads use the caller's authenticated bitmap-only assets. */
static TheronV1LoadedEntryResult loaded_record_jp_font(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    if (cpu->pc==0xf12c && (b->mpr[3]!=0x68 || b->mpr[4]!=0x69 ||
        b->mpr[5]!=0x6a || b->mpr[6]!=0x6b)) return THERON_LOADED_ENTRY_INVALID;
    TheronV1SceneColdMappedBus caller_view=*b;
    caller_view.mpr[3]=0x68; caller_view.mpr[4]=0x69;
    caller_view.mpr[5]=0x6a; caller_view.mpr[6]=0x6b;
    if (!dir_frame(b,cpu->sp,0,0x52fe) || !dir_frame(b,cpu->sp,2,0x527c) ||
        !dir_frame(b,cpu->sp,6,0x5103) || !dir_frame(b,cpu->sp,12,0x505c) ||
        !loaded_loop_record_parent(&caller_view,cpu->sp,14,true))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
#define READ(a,out) do { if (!theron_v1_scene_cold_bus_read(b,(a),&(out))) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define WRITE(a,val) do { if (!theron_v1_scene_cold_bus_write(b,(a),(val))) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch (c.pc) {
    case 0xf12c: c.a=0xa0; nz(&c,c.a); n=2; c.pc=0xf12e; break;
    case 0xf12e: WRITE(0x20fc,c.a); n=4; c.pc=0xf130; break;
    case 0xf130: READ(0x20fb,c.a); nz(&c,c.a); n=4; c.pc=0xf132; break;
    case 0xf132: c.p|=1u; n=2; c.pc=0xf133; break;
    case 0xf133: adc(&c,(uint8_t)~0xa0u); n=2; c.pc=0xf135; break;
    case 0xf135: if (!(c.p&0x80u)) { c.pc=0xf143; n=4; } else { c.pc=0xf137; n=2; } break;
    case 0xf137: c.a=b->mpr[5]; n=4; c.pc=0xf139; break;
    case 0xf139: WRITE(0x22ba,c.a); n=5; c.pc=0xf13c; break;
    case 0xf13c: c.a=b->mpr[6]; n=4; c.pc=0xf13e; break;
    case 0xf13e: WRITE(0x22bb,c.a); n=5; c.pc=0xf141; break;
    case 0xf141: c.pc=0xf151; n=4; break;
    case 0xf143: c.a=0x60; nz(&c,c.a); n=2; c.pc=0xf145; break;
    case 0xf145: WRITE(0x20fc,c.a); n=4; c.pc=0xf147; break;
    case 0xf147: c.a=b->mpr[3]; n=4; c.pc=0xf149; break;
    case 0xf149: WRITE(0x22b8,c.a); n=5; c.pc=0xf14c; break;
    case 0xf14c: c.a=b->mpr[4]; n=4; c.pc=0xf14e; break;
    case 0xf14e: WRITE(0x22b9,c.a); n=5; c.pc=0xf151; break;
    case 0xf151: READ(0x20f8,c.a); nz(&c,c.a); n=4; c.pc=0xf153; break;
    case 0xf153: WRITE(0x20ec,c.a); n=4; c.pc=0xf155; break;
    case 0xf155: READ(0x20f9,c.a); nz(&c,c.a); n=4; c.pc=0xf157; break;
    case 0xf157: WRITE(0x20ed,c.a); n=4; c.pc=0xf159; break;
    case 0xf159: WRITE(0x20ee,0); n=4; c.pc=0xf15b; break;
    case 0xf15b: READ(0x20ff,v); c.pc=(v&1u) ? 0xf15e : 0xf17d; n=(v&1u) ? 6 : 8; break;
    case 0xf15e: c.x=0x08; nz(&c,c.x); n=2; c.pc=0xf160; break;
    case 0xf160: c.p&=(uint8_t)~1u; n=2; c.pc=0xf161; break;
    case 0xf161: READ(0x20ec,c.a); nz(&c,c.a); n=4; c.pc=0xf163; break;
    case 0xf163: READ(0x20f8,v); adc(&c,v); n=4; c.pc=0xf165; break;
    case 0xf165: WRITE(0x20ec,c.a); n=4; c.pc=0xf167; break;
    case 0xf167: READ(0x20ed,c.a); nz(&c,c.a); n=4; c.pc=0xf169; break;
    case 0xf169: READ(0x20f9,v); adc(&c,v); n=4; c.pc=0xf16b; break;
    case 0xf16b: WRITE(0x20ed,c.a); n=4; c.pc=0xf16d; break;
    case 0xf16d: c.a=0; n=2; c.pc=0xf16e; break;
    case 0xf16e: READ(0x20ee,v); adc(&c,v); n=4; c.pc=0xf170; break;
    case 0xf170: WRITE(0x20ee,c.a); n=4; c.pc=0xf172; break;
    case 0xf172: --c.x; nz(&c,c.x); n=2; c.pc=0xf173; break;
    case 0xf173: if (!(c.p&2u)) { c.pc=0xf160; n=4; } else { c.pc=0xf175; n=2; } break;
    case 0xf175: READ(0x20ec,v); c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)(v<<1); WRITE(0x20ec,v); nz(&c,v); n=6; c.pc=0xf177; break;
    case 0xf177: READ(0x20ed,v); { uint8_t carry=v>>7; v=(uint8_t)((v<<1)|(c.p&1u)); c.p=(uint8_t)((c.p&~1u)|carry); } WRITE(0x20ed,v); nz(&c,v); n=6; c.pc=0xf179; break;
    case 0xf179: READ(0x20ee,v); { uint8_t carry=v>>7; v=(uint8_t)((v<<1)|(c.p&1u)); c.p=(uint8_t)((c.p&~1u)|carry); } WRITE(0x20ee,v); nz(&c,v); n=6; c.pc=0xf17b; break;
    case 0xf17b: c.pc=0xf188; n=4; break;
    case 0xf17d: c.x=0x05; nz(&c,c.x); n=2; c.pc=0xf17f; break;
    case 0xf17f: READ(0x20ec,v); c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)(v<<1); WRITE(0x20ec,v); nz(&c,v); n=6; c.pc=0xf181; break;
    case 0xf181: READ(0x20ed,v); { uint8_t carry=v>>7; v=(uint8_t)((v<<1)|(c.p&1u)); c.p=(uint8_t)((c.p&~1u)|carry); } WRITE(0x20ed,v); nz(&c,v); n=6; c.pc=0xf183; break;
    case 0xf183: READ(0x20ee,v); { uint8_t carry=v>>7; v=(uint8_t)((v<<1)|(c.p&1u)); c.p=(uint8_t)((c.p&~1u)|carry); } WRITE(0x20ee,v); nz(&c,v); n=6; c.pc=0xf185; break;
    case 0xf185: --c.x; nz(&c,c.x); n=2; c.pc=0xf186; break;
    case 0xf186: if (!(c.p&2u)) { c.pc=0xf17f; n=4; } else { c.pc=0xf188; n=2; } break;
    case 0xf188: READ(0x20ff,c.a); nz(&c,c.a); n=4; c.pc=0xf18a; break;
    case 0xf18a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1); nz(&c,c.a); n=2; c.pc=0xf18b; break;
    case 0xf18b: ++c.a; nz(&c,c.a); n=2; c.pc=0xf18c; break;
    case 0xf18c: READ(0x20ee,v); adc(&c,v); n=4; c.pc=0xf18e; break;
    case 0xf18e: WRITE(0x20ee,c.a); n=4; c.pc=0xf190; break;
    case 0xf190: READ(0x20ed,c.a); nz(&c,c.a); n=4; c.pc=0xf192; break;
    case 0xf192: c.x=0x05; nz(&c,c.x); n=2; c.pc=0xf194; break;
    case 0xf194: READ(0x20ee,v); c.p=(uint8_t)((c.p&~1u)|(v&1u)); v>>=1; WRITE(0x20ee,v); nz(&c,v); n=6; c.pc=0xf196; break;
    case 0xf196: { uint8_t carry=c.a&1u; c.a=(uint8_t)((c.a>>1)|((c.p&1u)<<7)); c.p=(uint8_t)((c.p&~1u)|carry); nz(&c,c.a); } n=2; c.pc=0xf197; break;
    case 0xf197: --c.x; nz(&c,c.x); n=2; c.pc=0xf198; break;
    case 0xf198: if (!(c.p&2u)) { c.pc=0xf194; n=4; } else { c.pc=0xf19a; n=2; } break;
    case 0xf19a: WRITE(0x20ee,c.a); n=4; c.pc=0xf19c; break;
    case 0xf19c: READ(0x20ed,c.a); nz(&c,c.a); n=4; c.pc=0xf19e; break;
    case 0xf19e: c.a&=0x1f; nz(&c,c.a); n=2; c.pc=0xf1a0; break;
    case 0xf1a0: c.p&=(uint8_t)~1u; n=2; c.pc=0xf1a1; break;
    case 0xf1a1: READ(0x20fc,v); adc(&c,v); n=4; c.pc=0xf1a3; break;
    case 0xf1a3: WRITE(0x20ed,c.a); n=4; c.pc=0xf1a5; break;
    case 0xf1a5: READ(0x20ee,c.a); nz(&c,c.a); n=4; c.pc=0xf1a7; break;
    case 0xf1a7: READ(0x20fc,v); if ((v&0x80u)!=0) { c.pc=0xf1b1; n=8; } else { c.pc=0xf1aa; n=6; } break;
    case 0xf1aa: if (!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return THERON_LOADED_ENTRY_INVALID; n=5; c.pc=0xf1ac; break;
    case 0xf1ac: ++c.a; nz(&c,c.a); n=2; c.pc=0xf1ad; break;
    case 0xf1ad: if (!theron_v1_scene_cold_bus_set_mpr(b,4,c.a)) return THERON_LOADED_ENTRY_INVALID; n=5; c.pc=0xf1af; break;
    case 0xf1af: if (true) { c.pc=0xf1b6; n=4; } else { c.pc=0xf1b1; n=2; } break;
    case 0xf1b1: if (!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return THERON_LOADED_ENTRY_INVALID; n=5; c.pc=0xf1b3; break;
    case 0xf1b3: ++c.a; nz(&c,c.a); n=2; c.pc=0xf1b4; break;
    case 0xf1b4: if (!theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return THERON_LOADED_ENTRY_INVALID; n=5; c.pc=0xf1b6; break;
    case 0xf1b6: READ(0x20ff,v); c.pc=(v&1u) ? 0xf1c5 : 0xf1b9; n=(v&1u) ? 8 : 6; break;
    case 0xf1b9: c.y=0; n=2; c.pc=0xf1ba; break;
    case 0xf1ba: { uint8_t lo,hi,rows[THERON_V1_JP_FONT_GLYPH_BYTES]; READ(0x20f8,lo); READ(0x20f9,hi);
        if (!theron_v1_jp_font_asset_glyph(b->jp_font,(uint16_t)(lo|((uint16_t)hi<<8)),rows) || c.y>=sizeof rows)
            return THERON_LOADED_ENTRY_INVALID;
        c.a=rows[c.y]; nz(&c,c.a); n=7; } c.pc=0xf1bc; break;
    case 0xf1bc: { uint8_t lo,hi; READ(0x20fa,lo); READ(0x20fb,hi);
        WRITE((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a); n=7; } c.pc=0xf1be; break;
    case 0xf1be: ++c.y; nz(&c,c.y); n=2; c.pc=0xf1bf; break;
    case 0xf1bf: c.p=(uint8_t)((c.p&~1u)|(c.y>=0x20 ? 1u : 0u)); nz(&c,(uint8_t)(c.y-0x20)); n=2; c.pc=0xf1c1; break;
    case 0xf1c1: if (!(c.p&2u)) { c.pc=0xf1ba; n=4; } else { c.pc=0xf1c3; n=2; } break;
    case 0xf1c3: c.pc=0xf1c8; n=4; break;
    case 0xf1c5:
        if (!push(b,&c,0xf1) || !push(b,&c,0xc7)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0xf2cc; n=7; break;
    case 0xf1c8: READ(0x20fc,v); if ((v&0x80u)!=0) { c.pc=0xf1d7; n=8; } else { c.pc=0xf1cb; n=6; } break;
    case 0xf1cb: READ(0x22b8,c.a); nz(&c,c.a); n=5; c.pc=0xf1ce; break;
    case 0xf1ce: if (!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return THERON_LOADED_ENTRY_INVALID; n=5; c.pc=0xf1d0; break;
    case 0xf1d0: READ(0x22b9,c.a); nz(&c,c.a); n=5; c.pc=0xf1d3; break;
    case 0xf1d3: if (!theron_v1_scene_cold_bus_set_mpr(b,4,c.a)) return THERON_LOADED_ENTRY_INVALID; n=5; c.pc=0xf1d5; break;
    case 0xf1d5: c.pc=0xf1e1; n=4; break;
    case 0xf1d7: READ(0x22ba,c.a); nz(&c,c.a); n=5; c.pc=0xf1da; break;
    case 0xf1da: if (!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return THERON_LOADED_ENTRY_INVALID; n=5; c.pc=0xf1dc; break;
    case 0xf1dc: READ(0x22bb,c.a); nz(&c,c.a); n=5; c.pc=0xf1df; break;
    case 0xf1df: if (!theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return THERON_LOADED_ENTRY_INVALID; n=5; c.pc=0xf1e1; break;
    case 0xf1e1: c.a=0; n=2; c.pc=0xf1e2; break;
    case 0xf1e2: if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID; c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef READ
#undef WRITE
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* System Card coordinate conversion through the font ordinal. The compact
 * glyph repertoire has 94, 14, 62, 83, 86, 48, 66 entries in its first
 * seven rows. Subsequent rows reserve 94 positions. No font pixels or
 * firmware image are included. */
static bool loaded_font_row_ordinal(uint8_t index,uint16_t *ordinal)
{
    static const uint8_t widths[]={94,14,62,83,86,48,66};
    if (!ordinal || (index&1u)) return false;
    unsigned row=index/2u, n=0;
    if (row>0x47u-0x21u) return false;
    for (unsigned i=0;i<row;i++) n+=i<sizeof widths ? widths[i] : 94u;
    *ordinal=(uint16_t)n;
    return true;
}
static TheronV1LoadedEntryResult loaded_record_jp_coordinates(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68 || b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
    bool inner=cpu->pc>=0xf1e3 && cpu->pc<=0xf27d;
    unsigned depth=inner ? 2u : 0u;
    if ((inner && !dir_frame(b,cpu->sp,0,0xf126)) ||
        !dir_frame(b,cpu->sp,depth,0x52fe) ||
        !dir_frame(b,cpu->sp,depth+2u,0x527c) ||
        !dir_frame(b,cpu->sp,depth+6u,0x5103) ||
        !dir_frame(b,cpu->sp,depth+12u,0x505c) ||
        !loaded_loop_record_parent(b,cpu->sp,depth+14u,true))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
    switch (c.pc) {
    case 0xe060: c.pc=0xf124; n=4; break;
    case 0xf124:
        if (!push(b,&c,0xf1) || !push(b,&c,0x26)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0xf1e3; n=7; break;
#define READ(addr,out) do { if (!theron_v1_scene_cold_bus_read(b,(addr),&(out))) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define WRITE(addr,val) do { if (!theron_v1_scene_cold_bus_write(b,(addr),(val))) return THERON_LOADED_ENTRY_INVALID; } while (0)
    {
        uint8_t v;
    case 0xf1e3: READ(0x20f9,c.a); nz(&c,c.a); n=4; c.pc=0xf1e5; break;
    case 0xf1e5: c.p|=1u; n=2; c.pc=0xf1e6; break;
    case 0xf1e6: adc(&c,(uint8_t)~0x81u); n=2; c.pc=0xf1e8; break;
    case 0xf1e8: compare(&c,0x6f); n=2; c.pc=0xf1ea; break;
    case 0xf1ea: if ((c.p&1u)!=0) { c.pc=0xf214; n=4; } else { c.pc=0xf1ec; n=2; } break;
    case 0xf1ec: compare(&c,0x1f); n=2; c.pc=0xf1ee; break;
    case 0xf1ee: if ((c.p&1u)==0) { c.pc=0xf1f6; n=4; } else { c.pc=0xf1f0; n=2; } break;
    case 0xf1f0: compare(&c,0x3f); n=2; c.pc=0xf1f2; break;
    case 0xf1f2: if ((c.p&1u)==0) { c.pc=0xf214; n=4; } else { c.pc=0xf1f4; n=2; } break;
    case 0xf1f4: adc(&c,(uint8_t)~0x40u); n=2; c.pc=0xf1f6; break;
    case 0xf1f6: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1); nz(&c,c.a); n=2; c.pc=0xf1f7; break;
    case 0xf1f7: adc(&c,0x21); n=2; c.pc=0xf1f9; break;
    case 0xf1f9: WRITE(0x20f9,c.a); n=4; c.pc=0xf1fb; break;
    case 0xf1fb: READ(0x20f8,c.a); nz(&c,c.a); n=4; c.pc=0xf1fd; break;
    case 0xf1fd: c.p|=1u; n=2; c.pc=0xf1fe; break;
    case 0xf1fe: adc(&c,(uint8_t)~0x40u); n=2; c.pc=0xf200; break;
    case 0xf200: compare(&c,0xbd); n=2; c.pc=0xf202; break;
    case 0xf202: if ((c.p&1u)!=0) { c.pc=0xf214; n=4; } else { c.pc=0xf204; n=2; } break;
    case 0xf204: compare(&c,0x3f); n=2; c.pc=0xf206; break;
    case 0xf206: if ((c.p&2u)!=0) { c.pc=0xf214; n=4; } else { c.pc=0xf208; n=2; } break;
    case 0xf208: if ((c.p&1u)!=0) { c.pc=0xf20b; n=4; } else { c.pc=0xf20a; n=2; } break;
    case 0xf20a: ++c.a; nz(&c,c.a); n=2; c.pc=0xf20b; break;
    case 0xf20b: compare(&c,0x5f); n=2; c.pc=0xf20d; break;
    case 0xf20d: if ((c.p&1u)!=0) { c.pc=0xf216; n=4; } else { c.pc=0xf20f; n=2; } break;
    case 0xf20f: c.p&=(uint8_t)~1u; n=2; c.pc=0xf210; break;
    case 0xf210: adc(&c,0x20); n=2; c.pc=0xf212; break;
    case 0xf212: c.pc=0xf21b; n=4; break;
    case 0xf214: c.p|=1u; n=2; c.pc=0xf215; break;
    case 0xf215: if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID; c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0xf216: READ(0x20f9,v); ++v; WRITE(0x20f9,v); nz(&c,v); n=6; c.pc=0xf218; break;
    case 0xf218: c.p|=1u; n=2; c.pc=0xf219; break;
    case 0xf219: adc(&c,(uint8_t)~0x3eu); n=2; c.pc=0xf21b; break;
    case 0xf21b: WRITE(0x20f8,c.a); n=4; c.pc=0xf21d; break;
    case 0xf21d: READ(0x20f9,c.a); nz(&c,c.a); n=4; c.pc=0xf21f; break;
    case 0xf21f: compare(&c,0x23); n=2; c.pc=0xf221; break;
    case 0xf221: if ((c.p&2u)!=0) { c.pc=0xf23c; n=4; } else { c.pc=0xf223; n=2; } break;
    case 0xf223: compare(&c,0x26); n=2; c.pc=0xf225; break;
    case 0xf225: if ((c.p&2u)!=0) { c.pc=0xf24f; n=4; } else { c.pc=0xf227; n=2; } break;
    case 0xf227: compare(&c,0x27); n=2; c.pc=0xf229; break;
    case 0xf229: if ((c.p&2u)!=0) { c.pc=0xf259; n=4; } else { c.pc=0xf22b; n=2; } break;
    case 0xf22b: compare(&c,0x28); n=2; c.pc=0xf22d; break;
    case 0xf22d: if ((c.p&1u)==0) { c.pc=0xf265; n=4; } else { c.pc=0xf22f; n=2; } break;
    case 0xf22f: compare(&c,0x30); n=2; c.pc=0xf231; break;
    case 0xf231: if ((c.p&1u)==0) { c.pc=0xf214; n=4; } else { c.pc=0xf233; n=2; } break;
    case 0xf233: compare(&c,0x50); n=2; c.pc=0xf235; break;
    case 0xf235: if ((c.p&1u)!=0) { c.pc=0xf214; n=4; } else { c.pc=0xf237; n=2; } break;
    case 0xf237: c.p|=1u; n=2; c.pc=0xf238; break;
    case 0xf238: adc(&c,(uint8_t)~0x08u); n=2; c.pc=0xf23a; break;
    case 0xf23a: c.pc=0xf265; n=4; break;
    case 0xf23c: READ(0x20f8,c.a); nz(&c,c.a); n=4; c.pc=0xf23e; break;
    case 0xf23e: compare(&c,0x61); n=2; c.pc=0xf240; break;
    case 0xf240: if ((c.p&1u)==0) { c.pc=0xf244; n=4; } else { c.pc=0xf242; n=2; } break;
    case 0xf242: adc(&c,(uint8_t)~0x06u); n=2; c.pc=0xf244; break;
    case 0xf244: compare(&c,0x41); n=2; c.pc=0xf246; break;
    case 0xf246: if ((c.p&1u)==0) { c.pc=0xf24a; n=4; } else { c.pc=0xf248; n=2; } break;
    case 0xf248: adc(&c,(uint8_t)~0x07u); n=2; c.pc=0xf24a; break;
    case 0xf24a: c.p|=1u; n=2; c.pc=0xf24b; break;
    case 0xf24b: adc(&c,(uint8_t)~0x0fu); n=2; c.pc=0xf24d; break;
    case 0xf24d: c.pc=0xf261; n=4; break;
    case 0xf24f: READ(0x20f8,c.a); nz(&c,c.a); n=4; c.pc=0xf251; break;
    case 0xf251: compare(&c,0x41); n=2; c.pc=0xf253; break;
    case 0xf253: if ((c.p&1u)==0) { c.pc=0xf261; n=4; } else { c.pc=0xf255; n=2; } break;
    case 0xf255: adc(&c,(uint8_t)~0x08u); n=2; c.pc=0xf257; break;
    case 0xf257: c.pc=0xf261; n=4; break;
    case 0xf259: READ(0x20f8,c.a); nz(&c,c.a); n=4; c.pc=0xf25b; break;
    case 0xf25b: compare(&c,0x51); n=2; c.pc=0xf25d; break;
    case 0xf25d: if ((c.p&1u)==0) { c.pc=0xf261; n=4; } else { c.pc=0xf25f; n=2; } break;
    case 0xf25f: adc(&c,(uint8_t)~0x0fu); n=2; c.pc=0xf261; break;
    case 0xf261: WRITE(0x20f8,c.a); n=4; c.pc=0xf263; break;
    case 0xf263: READ(0x20f9,c.a); nz(&c,c.a); n=4; c.pc=0xf265; break;
    case 0xf265: c.p|=1u; n=2; c.pc=0xf266; break;
    case 0xf266: adc(&c,(uint8_t)~0x21u); n=2; c.pc=0xf268; break;
    case 0xf268: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1); nz(&c,c.a); n=2; c.pc=0xf269; break;
    case 0xf269: c.y=c.a; nz(&c,c.y); n=2; c.pc=0xf26a; break;
    case 0xf26a: READ(0x20f8,c.a); nz(&c,c.a); n=4; c.pc=0xf26c; break;
    case 0xf26c: c.p|=1u; n=2; c.pc=0xf26d; break;
    case 0xf26d: adc(&c,(uint8_t)~0x21u); n=2; c.pc=0xf26f; break;
    case 0xf26f: c.p&=(uint8_t)~1u; n=2; c.pc=0xf270; break;
    }
    case 0xf270: case 0xf275: {
        uint16_t ordinal;
        if (!loaded_font_row_ordinal(c.y,&ordinal)) return THERON_LOADED_ENTRY_INVALID;
        if (c.pc==0xf270) { adc(&c,(uint8_t)ordinal); c.pc=0xf273; }
        else { c.a=(uint8_t)(ordinal>>8); nz(&c,c.a); c.pc=0xf278; }
        n=5; break;
    }
    case 0xf273: case 0xf27a:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0xf273 ? 0x20f8 : 0x20f9,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 0xf278: adc(&c,0); c.pc=0xf27a; n=2; break;
    case 0xf27c: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xf27d:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0xf127:
        c.pc=(c.p&1u) ? 0xf129 : 0xf12c; n=(c.p&1u) ? 2 : 4; break;
    case 0xf129: c.a=1; nz(&c,c.a); c.pc=0xf12b; n=2; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef READ
#undef WRITE
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* The US renderer converts the live character and reads its glyph from
 * CD RAM. System Card 3's $FFF5 selects the first CD RAM bank ($80);
 * the source increments it to select the glyph window. The glyph bytes
 * themselves come from the mapped game data. */
static TheronV1LoadedEntryResult loaded_record_us_coordinates(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xda,0x5a,0xa5,0xf8,0x64,0xf8,0x64,0xf9,0x38,
        0xe9,0x20,0x0a,0x26,0xf9,0x0a,0x26,0xf9,0x0a,0x26,0xf9,0x18,
        0x69,0xc7,0x85,0xf8,0xa5,0xf9,0x69,0x61,0x85,0xf9,0xa0,0x07,
        0x43,0x08,0x48,0x18,0xad,0xf5,0xff,0x69,0x01,0x53,0x08,0xb1,0xf8,
        0x99,0x1f,0x5e,0x88,0x10,0xf8,0x68,0x53,0x08,0xa0,0x07,0xa2,0x0e,
        0xb9,0x1f,0x5e,0x02,0x91,0xfa,0x02,0xca,0xca,0x88,0x10,0xf4,0x7a,0xfa,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[4]!=0x69 || b->mpr[5]!=0x6a || b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
        (b->mpr[3]!=0x68 && b->mpr[3]!=0x81)) return THERON_LOADED_ENTRY_INVALID;
    unsigned off=(uint16_t)(cpu->pc-0x5dd5u);
    unsigned saved=off==0 ? 0u : off==1 ? 1u : off<=35u ? 2u :
        off<=52u ? 3u : off<=71u ? 2u : off==72u ? 1u : 0u;
    if ((off>=44u && off<=53u) ? b->mpr[3]!=0x81 : b->mpr[3]!=0x68)
        return THERON_LOADED_ENTRY_INVALID;
    /* Validate the caller in its original mapping without altering the live bus. */
    TheronV1SceneColdMappedBus caller_view=*b;
    caller_view.mpr[3]=0x68;
    if (!dir_frame(b,cpu->sp,saved,0x528c) ||
        !dir_frame(b,cpu->sp,saved+2u,0x523e) ||
        !dir_frame(b,cpu->sp,saved+6u,0x50d1) ||
        !dir_frame(b,cpu->sp,saved+12u,0x5052) ||
        !loaded_loop_record_parent(&caller_view,cpu->sp,saved+14u,false))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x5dd5u+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu; unsigned n;
    switch (off) {
    case 0: case 1:
        if (!push(b,&c,off==0 ? c.x : c.y)) return THERON_LOADED_ENTRY_INVALID;
        ++c.pc; n=3; break;
    case 2: case 25:
        if (!theron_v1_scene_cold_bus_read(b,off==2 ? 0x20f8 : 0x20f9,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 4: case 6: case 23: case 29:
        if (!theron_v1_scene_cold_bus_write(b,off==4 || off==23 ? 0x20f8 : 0x20f9,
                off==4 || off==6 ? 0 : c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 8: c.p|=1u; ++c.pc; n=2; break;
    case 9: adc(&c,(uint8_t)~0x20u); c.pc+=2; n=2; break;
    case 11: case 14: case 17:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1);
        nz(&c,c.a); ++c.pc; n=2; break;
    case 12: case 15: case 18: {
        if (!theron_v1_scene_cold_bus_read(b,0x20f9,&v)) return THERON_LOADED_ENTRY_INVALID;
        uint8_t carry=v>>7; v=(uint8_t)((v<<1)|(c.p&1u));
        c.p=(uint8_t)((c.p&~1u)|carry);
        if (!theron_v1_scene_cold_bus_write(b,0x20f9,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=2; n=6; break;
    }
    case 20: case 36: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 21: case 27: adc(&c,off==21 ? 0xc7 : 0x61); c.pc+=2; n=2; break;
    case 31: c.y=7; nz(&c,c.y); c.pc+=2; n=2; break;
    case 33: c.a=b->mpr[3]; c.pc+=2; n=4; break;
    case 35:
        if (!push(b,&c,c.a)) return THERON_LOADED_ENTRY_INVALID;
        ++c.pc; n=3; break;
    case 37: /* System Card 3's CD RAM window selector. */
        c.a=0x80; nz(&c,c.a); c.pc+=3; n=5; break;
    case 40: adc(&c,1); c.pc+=2; n=2; break;
    case 42:
        if (!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=5; break;
    case 44: {
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(b,0x20f8,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x20f9,&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 46:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x5e1fu+c.y),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 49: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 50: c.pc=(c.p&0x80u) ? 0x5e09 : 0x5e01; n=(c.p&0x80u) ? 2 : 4; break;
    case 52:
        if (!dir_pop(b,&c,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 53:
        if (!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=5; break;
    case 55: c.y=7; nz(&c,c.y); c.pc+=2; n=2; break;
    case 57: c.x=14; nz(&c,c.x); c.pc+=2; n=2; break;
    case 59:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x5e1fu+c.y),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 62: case 65: {
        uint8_t t=c.x; c.x=c.y; c.y=t; ++c.pc; n=3; break;
    }
    case 63: {
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(b,0x20fa,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x20fb,&hi) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=7; break;
    }
    case 66: case 67: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 68: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 69: c.pc=(c.p&0x80u) ? 0x5e1c : 0x5e10; n=(c.p&0x80u) ? 2 : 4; break;
    case 71: case 72: {
        uint8_t t;
        if (!dir_pop(b,&c,&t)) return THERON_LOADED_ENTRY_INVALID;
        if (off==71) c.y=t; else c.x=t;
        nz(&c,t); ++c.pc; n=4; break;
    }
    case 73: {
        uint8_t lo,hi;
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Copy the prepared record to the live destination and enter the display service. */
static TheronV1LoadedEntryResult loaded_loop_record_output(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jp_code[]={0xad,0xd5,0x4f,0x85,0xfa,0xad,0xd6,0x4f,0x85,0xfb,
        0xa5,0xff,0xf0,0x15,0xa2,0x04,0xc2,0x62,0x91,0xfa,0xc8,0xca,0xd0,0xfa,
        0x18,0xa5,0xfa,0x69,0x04,0x85,0xfa,0x90,0x02,0xe6,0xfb,0x20,0x60,0xe0};
    static const uint8_t us_code[]={0xad,0xd5,0x4f,0x85,0xfa,0xad,0xd6,0x4f,0x85,0xfb,
        0x20,0xd5,0x5d};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x52d9 : 0x5280;
    unsigned off=(uint16_t)(cpu->pc-base);
    if (!dir_frame(b,cpu->sp,0,jp ? 0x527c : 0x523e) ||
        !dir_frame(b,cpu->sp,4,jp ? 0x5103 : 0x50d1) ||
        !dir_frame(b,cpu->sp,10,jp ? 0x505c : 0x5052) ||
        !loaded_loop_record_parent(b,cpu->sp,12,jp))
        return THERON_LOADED_ENTRY_INVALID;
    const uint8_t *code=jp ? jp_code : us_code;
    unsigned len=jp ? sizeof jp_code : sizeof us_code;
    uint8_t v,lo,hi;
    for (unsigned j=0;j<len;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu; unsigned n;
    if (off==0u || off==5u) {
        if (!theron_v1_scene_cold_bus_read(b,off==0 ? 0x4fd5 : 0x4fd6,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5;
    } else if (off==3u || off==8u || (jp && off==29u)) {
        uint16_t addr=off==3u ? 0x20fa : off==8u ? 0x20fb : 0x20fa;
        if (!theron_v1_scene_cold_bus_write(b,addr,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4;
    } else if (jp && (off==10u || off==25u)) {
        if (!theron_v1_scene_cold_bus_read(b,off==10u ? 0x20ff : 0x20fa,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4;
    } else if (jp && off==12u) {
        bool take=(c.p&2u)!=0; c.pc=(uint16_t)(c.pc+2u+(take ? 0x15u : 0u)); n=take ? 4 : 2;
    } else if (jp && off==14u) { c.x=4; nz(&c,c.x); c.pc+=2; n=2; }
    else if (jp && off==16u) { c.y=0; ++c.pc; n=2; }
    else if (jp && off==17u) { c.a=0; ++c.pc; n=2; }
    else if (jp && off==18u) {
        if (!theron_v1_scene_cold_bus_read(b,0x20fa,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x20fb,&hi) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=7;
    } else if (jp && (off==20u || off==21u)) {
        if (off==20u) ++c.y; else --c.x;
        nz(&c,off==20u ? c.y : c.x); ++c.pc; n=2;
    } else if (jp && (off==22u || off==31u)) {
        bool take=off==22u ? !(c.p&2u) : (c.p&1u)!=0;
        c.pc=(uint16_t)(c.pc+2u+(take ? (off==22u ? -6 : 2) : 0)); n=take ? 4 : 2;
    } else if (jp && off==24u) { c.p&=(uint8_t)~1u; ++c.pc; n=2; }
    else if (jp && off==27u) { adc(&c,4); c.pc+=2; n=2; }
    else if (jp && off==33u) {
        if (!theron_v1_scene_cold_bus_read(b,0x20fb,&v)) return THERON_LOADED_ENTRY_INVALID;
        ++v; if (!theron_v1_scene_cold_bus_write(b,0x20fb,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=2; n=6;
    } else if ((jp && off==35u) || (!jp && off==10u)) {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=jp ? 0xe060 : 0x5dd5; n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Prepare the source work pointer, preserving the caller's saved registers. */
static TheronV1LoadedEntryResult loaded_loop_record_work(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t prefix[]={0xad,0xd8,0x4f,0xc9,0x7f,0x90,0x07,0xd0,0x05,
        0xad,0xd7,0x4f,0xc9,0xc1,0xb0,0x00,0xad,0xd7,0x4f,0x48,0xad,0xd8,
        0x4f,0x48,0xad,0x8f,0x4f,0x85,0xff,0x44,0x00};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x525e : 0x5220;
    unsigned off=(uint16_t)(cpu->pc-base),saved;
    switch (off) {
    case 0: case 3: case 5: case 7: case 9: case 12: case 14: case 16: case 19:
        saved=0; break;
    case 20: case 23: saved=1; break;
    case 24: case 27: case 29: saved=2; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    if (!dir_frame(b,cpu->sp,saved,jp ? 0x5103 : 0x50d1) ||
        !dir_frame(b,cpu->sp,saved+6u,jp ? 0x505c : 0x5052) ||
        !loaded_loop_record_parent(b,cpu->sp,saved+8u,jp))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    for (unsigned i=0;i<sizeof prefix;i++) {
        uint8_t expected=i==15 ? (jp ? 0x2c : 0x1e) :
            i==30 ? (jp ? 0x5c : 0x41) : prefix[i];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=expected)
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu; unsigned n;
    if (off==0u || off==9u || off==16u || off==20u || off==24u) {
        uint16_t addr=off==0u || off==20u ? 0x4fd8 :
            off==24u ? 0x4f8f : 0x4fd7;
        if (!theron_v1_scene_cold_bus_read(b,addr,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5;
    } else if (off==3u || off==12u) {
        compare(&c,off==3u ? 0x7f : 0xc1); c.pc+=2; n=2;
    } else if (off==5u || off==7u || off==14u) {
        bool take=off==5u ? !(c.p&1u) : off==7u ? !(c.p&2u) : (c.p&1u)!=0;
        int8_t delta=off==5u ? 7 : off==7u ? 5 : jp ? 0x2c : 0x1e;
        c.pc=(uint16_t)(c.pc+2u+(take ? delta : 0)); n=take ? 4 : 2;
    } else if (off==19u || off==23u) {
        if (!push(b,&c,c.a)) return THERON_LOADED_ENTRY_INVALID;
        ++c.pc; n=3;
    } else if (off==27u) {
        if (!theron_v1_scene_cold_bus_write(b,0x20ff,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4;
    } else if (off==29u) {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)(c.pc+2u+(jp ? 0x5c : 0x41)); n=8;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Resume the JP record output after the font service. */
static TheronV1LoadedEntryResult loaded_record_jp_post(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xc9,0x00,0xd0,0x50,0x44,0x13,0xa2,0x03,
        0x44,0x35,0x18,0xad,0xd7,0x4f,0x69,0x40,0x8d,0xd7,0x4f,0x90,0x03,
        0xee,0xd8,0x4f,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68 || !dir_frame(b,cpu->sp,0,0x527c) ||
        !dir_frame(b,cpu->sp,4,0x5103) || !dir_frame(b,cpu->sp,10,0x505c) ||
        !loaded_loop_record_parent(b,cpu->sp,12,true) ||
        !loaded_cd_code_matches(b,0x52ff,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
    switch (c.pc) {
    case 0x52ff: compare(&c,0); c.pc=0x5301; n=2; break;
    case 0x5301: c.pc=(c.p&2u) ? 0x5303 : 0x5353; n=(c.p&2u) ? 2 : 4; break;
    case 0x5303: case 0x5307: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=c.pc==0x5303 ? 0x5318 : 0x533e; n=8; break;
    }
    case 0x5305: c.x=3; nz(&c,c.x); c.pc=0x5307; n=2; break;
    case 0x5309: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x530a:
        if (!theron_v1_scene_cold_bus_read(b,0x4fd7,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x530d: adc(&c,0x40); c.pc+=2; n=2; break;
    case 0x530f:
        if (!theron_v1_scene_cold_bus_write(b,0x4fd7,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0x5312: c.pc=(c.p&1u) ? 0x5317 : 0x5314; n=(c.p&1u) ? 4 : 2; break;
    case 0x5314:
        if (!theron_v1_scene_cold_bus_read(b,0x4fd8,&v)) return THERON_LOADED_ENTRY_INVALID;
        ++v; if (!theron_v1_scene_cold_bus_write(b,0x4fd8,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=3; n=6; break;
    case 0x5317:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Resume the US record output after the glyph transfer. */
static TheronV1LoadedEntryResult loaded_record_us_post(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x44,0x13,0xa2,0x03,0x44,0x35,0x18,
        0xad,0xd7,0x4f,0x69,0x10,0x8d,0xd7,0x4f,0x90,0x03,0xee,0xd8,0x4f,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68 || !dir_frame(b,cpu->sp,0,0x523e) ||
        !dir_frame(b,cpu->sp,4,0x50d1) || !dir_frame(b,cpu->sp,10,0x5052) ||
        !loaded_loop_record_parent(b,cpu->sp,12,false) ||
        !loaded_cd_code_matches(b,0x528d,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
    switch (c.pc) {
    case 0x528d: case 0x5291: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=c.pc==0x528d ? 0x52a2 : 0x52c8; n=8; break;
    }
    case 0x528f: c.x=3; nz(&c,c.x); c.pc=0x5291; n=2; break;
    case 0x5293: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5294:
        if (!theron_v1_scene_cold_bus_read(b,0x4fd7,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x5297: adc(&c,0x10); c.pc+=2; n=2; break;
    case 0x5299:
        if (!theron_v1_scene_cold_bus_write(b,0x4fd7,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0x529c: c.pc=(c.p&1u) ? 0x52a1 : 0x529e; n=(c.p&1u) ? 4 : 2; break;
    case 0x529e:
        if (!theron_v1_scene_cold_bus_read(b,0x4fd8,&v)) return THERON_LOADED_ENTRY_INVALID;
        ++v; if (!theron_v1_scene_cold_bus_write(b,0x4fd8,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=3; n=6; break;
    case 0x52a1:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Save the live work registers around the regional record preparation. */
static TheronV1LoadedEntryResult loaded_loop_record_prepare(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t call_jp[]={0x20,0xf5,0x50,0x44,0x2c};
    static const uint8_t call_us[]={0x20,0xc3,0x50,0x44,0x29};
    static const uint8_t prep_jp[]={0xa5,0x00,0x48,0xa5,0x01,0x48,0xa5,0x04,0x48,
        0xa5,0x05,0x48,0x20,0x5e,0x52,0x68,0x85,0x05,0x68,0x85,0x04,0x68,
        0x85,0x01,0x68,0x85,0x00,0x60};
    static const uint8_t prep_us[]={0xa5,0x00,0x48,0xa5,0x01,0x48,0xa5,0x04,0x48,
        0xa5,0x05,0x48,0x20,0x20,0x52,0x68,0x85,0x05,0x68,0x85,0x04,0x68,
        0x85,0x01,0x68,0x85,0x00,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t caller=jp ? 0x505a : 0x5050, base=jp ? 0x50f5 : 0x50c3;
    bool entry=cpu->pc==caller;
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned saved=0;
    if (!entry) {
        if (off==0u || off==2u) saved=0;
        else if (off==3u || off==5u) saved=1;
        else if (off==6u || off==8u) saved=2;
        else if (off==9u || off==11u) saved=3;
        else if (off==12u) saved=4;
        else return THERON_LOADED_ENTRY_INVALID;
    }
    unsigned depth=entry ? 0u : 2u+saved;
    if ((!entry && !dir_frame(b,cpu->sp,saved, (uint16_t)(caller+2u))) ||
        !loaded_loop_record_parent(b,cpu->sp,depth,jp))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    const uint8_t *call=jp ? call_jp : call_us, *prep=jp ? prep_jp : prep_us;
    unsigned len=jp ? sizeof prep_jp : sizeof prep_us;
    for (unsigned i=0;i<sizeof call_jp;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(caller+i),&v) || v!=call[i])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned i=0;i<len;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=prep[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu; unsigned n;
    if (entry || off==12u) {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=entry ? base : jp ? 0x525e : 0x5220; n=7;
    } else if (off==0u || off==3u || off==6u || off==9u) {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u | (off==0u ? 0u : off==3u ? 1u :
                off==6u ? 4u : 5u)),&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4;
    } else if (off==2u || off==5u || off==8u || off==11u) {
        if (!push(b,&c,c.a)) return THERON_LOADED_ENTRY_INVALID;
        ++c.pc; n=3;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Read the live record flag and enter the source joy service when needed. */
/* The foreground record calls the source wrapper with four saved zero-page
 * bytes. $E0D8 dispatches subfunction $0B through the system-card vector.
 * The native service records $F8/$F9 in $22E1/$22E2 and clears bit 7 of $E7.
 * The caller owns clocking and interrupt sampling between these instructions. */
static bool loaded_record_cd_wrapper_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp)
{
    if (!b || !b->bound || !c || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x80 || b->mpr[3]!=0x68 || b->mpr[4]!=0x69 ||
        b->mpr[5]!=0x6a || b->mpr[7]!=0) return false;
    uint16_t base=jp ? 0x51e4 : 0x51ae;
    unsigned depth,service=0;
    bool system=false;
    if (c->pc>=base && c->pc<=base+35u) {
        unsigned off=(uint16_t)(c->pc-base);
        switch (off) {
        case 0: case 2: depth=0; break;
        case 3: case 5: depth=1; break;
        case 6: case 8: depth=2; break;
        case 9: case 11: depth=3; break;
        case 12: case 14: case 16: case 18: case 20: case 23: depth=4; break;
        case 24: case 26: depth=3; break;
        case 27: case 29: depth=2; break;
        case 30: case 32: depth=1; break;
        case 33: case 35: depth=0; break;
        default: return false;
        }
    } else {
        system=true;
        switch(c->pc) {
        case 0xe0d8: case 0xfe0c: depth=6; service=0; break;
        case 0xfe0d: depth=7; service=1; break;
        case 0xfe0e: case 0xfe10: depth=8; service=2; break;
        case 0xfe11: case 0xfe13: case 0xfe15: case 0xfe17: case 0xfe19:
        case 0xfe1b: case 0xfe1c: case 0xfe1d: case 0xfe1f:
            depth=9; service=3; break;
        case 0xfe2a: case 0xc142: case 0xc145: case 0xc147:
        case 0xc14a: case 0xc14c: case 0xc14e: case 0xc150:
            depth=11; service=5; break;
        case 0xfe22: case 0xfe23: depth=9; service=3; break;
        case 0xfe24: case 0xfe26: case 0xfe27: depth=8; service=2; break;
        case 0xfe28: depth=7; service=1; break;
        case 0xfe29: depth=6; service=0; break;
        default: return false;
        }
    }
    bool mapped=system && (c->pc==0xfe15 || c->pc==0xfe17 ||
        c->pc==0xfe19 || c->pc==0xfe1b || c->pc==0xfe1c ||
        c->pc==0xfe1d || c->pc==0xfe1f || c->pc==0xfe2a ||
        (c->pc>=0xc142 && c->pc<=0xc150) || c->pc==0xfe22 ||
        c->pc==0xfe23 || c->pc==0xfe24);
    if (b->mpr[6]!=(mapped ? 2 : 0x6b)) return false;
    if (system && (!dir_frame(b,c->sp,depth-6u,(uint16_t)(base+22u)) ||
        (service==5u && !dir_frame(b,c->sp,0,0xfe21)))) return false;
    /* The system dispatcher temporarily maps bank $02 into MPR6. Check
     * its saved bank before validating the outer frame in its original map. */
    if (mapped) {
        uint8_t saved;
        unsigned offset=c->pc==0xfe24 ? 0u :
            (c->pc==0xfe2a || (c->pc>=0xc142 && c->pc<=0xc150)) ? 3u : 1u;
        if (c->pc==0xfe24) { if (c->a!=0x6b) return false; }
        else if (!theron_v1_scene_cold_bus_read(b,
            (uint16_t)(0x2100u|(uint8_t)(c->sp+offset)),&saved) || saved!=0x6b) return false;
        TheronV1SceneColdMappedBus original=*b;
        original.mpr[6]=0x6b;
        return dir_frame(b,c->sp,depth,jp ? 0x5059 : 0x504f) &&
            loaded_loop_record_parent(&original,c->sp,depth+2u,jp);
    }
    return dir_frame(b,c->sp,depth,jp ? 0x5059 : 0x504f) &&
        loaded_loop_record_parent(b,c->sp,depth+2u,jp);
}
static TheronV1LoadedEntryResult loaded_record_cd_wrapper_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={
        0xa5,0xf8,0x48,0xa5,0xf9,0x48,0xa5,0xfe,0x48,0xa5,0xff,0x48,
        0xa9,0x09,0x85,0xf8,0xa9,0x0b,0x85,0xff,0x20,0xd8,0xe0,
        0x68,0x85,0xff,0x68,0x85,0xfe,0x68,0x85,0xf9,0x68,0x85,0xf8,0x60};
    static const uint8_t vector[]={0x4c,0x0c,0xfe};
    static const uint8_t dispatch[]={0xda,0x5a,0x43,0x40,0x48,0xa9,0x02,0x53,
        0x40,0xa5,0xff,0xc9,0x15,0xb0,0x07,0x0a,0xaa,0xa5,0xf8,0x20,0x2a,
        0xfe,0xa8,0x68,0x53,0x40,0x98,0x7a,0xfa,0x60};
    static const uint8_t service[]={0x8d,0xe1,0x22,0xa5,0xf9,0x8d,0xe2,0x22,
        0xa5,0xe7,0x29,0x7f,0x85,0xe7,0x60};
    if (!cycles || !loaded_record_cd_wrapper_owns(b,cpu,jp) || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x51e4 : 0x51ae;
    if (!loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
    const uint8_t *rom=b->storage.system_rom;
    if (rom && (memcmp(rom+0xd8,vector,sizeof vector) ||
        memcmp(rom+0x1e0c,dispatch,sizeof dispatch) ||
        memcmp(rom+0x4142,service,sizeof service))) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    unsigned n=0;
    if (c.pc>=base && c.pc<=base+35u) {
        unsigned off=(uint16_t)(c.pc-base);
        switch(off) {
        case 0: case 3: case 6: case 9:
            G(R((uint16_t)(0x2000u|code[off+1u]),&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 2: case 5: case 8: case 11:
            G(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 12: case 16: c.a=code[off+1u]; nz(&c,c.a); c.pc+=2; n=2; break;
        case 14: case 18: case 24: case 27: case 30: case 33:
            G(W((uint16_t)(0x2000u|code[off+1u]),c.a)); c.pc+=2; n=4; break;
        case 20: {
            uint16_t ret=(uint16_t)(c.pc+2u);
            G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=0xe0d8; n=7; break;
        }
        case 23: case 26: case 29: case 32:
            G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 35:
            G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
    } else switch(c.pc) {
    case 0xe0d8: c.pc=0xfe0c; n=4; break;
    case 0xfe0c: G(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 0xfe0d: G(push(b,&c,c.y)); ++c.pc; n=3; break;
    case 0xfe0e: c.a=b->mpr[6]; c.pc=0xfe10; n=4; break;
    case 0xfe10: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 0xfe11: c.a=2; nz(&c,c.a); c.pc=0xfe13; n=2; break;
    case 0xfe13: G(theron_v1_scene_cold_bus_set_mpr(b,6,c.a)); c.pc=0xfe15; n=5; break;
    case 0xfe15: G(R(0x20ff,&c.a) && c.a==0x0b); nz(&c,c.a); c.pc=0xfe17; n=4; break;
    case 0xfe17: compare(&c,0x15); c.pc=0xfe19; n=2; break;
    case 0xfe19:
        /* Only the source-proven $0B service is owned here. */
        G(!(c.p&1u)); c.pc=0xfe1b; n=2; break;
    case 0xfe1b: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0xfe1c: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xfe1d: G(R(0x20f8,&c.a)); nz(&c,c.a); c.pc=0xfe1f; n=4; break;
    case 0xfe1f:
        G(c.x==0x16 && c.a==9 && push(b,&c,0xfe) && push(b,&c,0x21));
        c.pc=0xfe2a; n=7; break;
    case 0xfe2a: c.pc=0xc142; n=7; break;
    case 0xc142: G(W(0x22e1,c.a)); c.pc=0xc145; n=5; break;
    case 0xc145: G(R(0x20f9,&c.a)); nz(&c,c.a); c.pc=0xc147; n=4; break;
    case 0xc147: G(W(0x22e2,c.a)); c.pc=0xc14a; n=5; break;
    case 0xc14a: G(R(0x20e7,&c.a)); nz(&c,c.a); c.pc=0xc14c; n=4; break;
    case 0xc14c: c.a&=0x7f; nz(&c,c.a); c.pc=0xc14e; n=2; break;
    case 0xc14e: G(W(0x20e7,c.a)); c.pc=0xc150; n=4; break;
    case 0xc150: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0xfe22: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xfe23: G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0xfe24: G(theron_v1_scene_cold_bus_set_mpr(b,6,c.a)); c.pc=0xfe26; n=5; break;
    case 0xfe26: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xfe27: G(dir_pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
    case 0xfe28: G(dir_pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
    case 0xfe29: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    (void)v;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

static TheronV1LoadedEntryResult loaded_loop_record_ready(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jp_code[]={0xad,0xf4,0x50,0xf0,0x16,0x9c,0x33,0x3b,
        0x20,0x63,0xe0,0xad,0x28,0x22,0xd0,0x0b,0xad,0xdd,0x4f,0xcd,0x33,0x3b,
        0xb0,0xf0,0x20,0xe4,0x51};
    static const uint8_t us_code[]={0xad,0xc2,0x50,0xf0,0x13,0x9c,0x33,0x3b,
        0x20,0x63,0xe0,0xad,0x28,0x22,0xd0,0x08,0xad,0x33,0x3b,0xf0,0xfb,
        0x20,0xae,0x51};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68 || !loaded_loop_record_parent(b,cpu->sp,0,jp))
        return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x503f : 0x5038;
    const uint8_t *code=jp ? jp_code : us_code;
    unsigned len=jp ? sizeof jp_code : sizeof us_code;
    uint8_t v;
    for (unsigned i=0;i<len;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base),n;
    if (off==0u || off==11u || off==16u) {
        uint16_t addr=off==0 ? (jp ? 0x50f4 : 0x50c2) :
            off==11 ? 0x2228 : jp ? 0x4fdd : 0x3b33;
        if (!theron_v1_scene_cold_bus_read(b,addr,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5;
    } else if (off==3u || off==14u || (!jp && off==19u)) {
        bool take=off==14u ? !(c.p&2u) : (c.p&2u)!=0;
        int8_t delta=code[off+1u];
        c.pc=(uint16_t)(c.pc+2u+(take ? delta : 0)); n=take ? 4 : 2;
    } else if (off==5u) {
        if (!theron_v1_scene_cold_bus_write(b,0x3b33,0)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5;
    } else if (jp && off==19u) {
        if (!theron_v1_scene_cold_bus_read(b,0x3b33,&v))
            return THERON_LOADED_ENTRY_INVALID;
        compare(&c,v); c.pc+=3; n=5;
    } else if (jp && off==22u) {
        bool take=(c.p&1u)!=0;
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)code[off+1u] : 0));
        n=take ? 4 : 2;
    } else if (off==8u || off==(jp ? 24u : 21u)) {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=off==8u ? 0xe063 : jp ? 0x51e4 : 0x51ae; n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Test the first work-pointer component in the exhausted-count retry path.
 * The matching branch enters the existing record advance service. */
static TheronV1LoadedEntryResult loaded_loop_record_retry_first(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jc[]={0xa5,0xf8,0xc9,0x8f,0xd0,0x0d,0xa5,0xf9,
        0xc9,0x81,0xd0,0x07,0x20,0x11,0x51,0x44,0xd8,0x18,0x60,0x38,0x60};
    static const uint8_t uc[]={0xa5,0xf8,0xc9,0x01,0xd0,0x07,0x20,0xdf,
        0x50,0x44,0xeb,0x18,0x60,0x38,0x60};
    uint16_t caller=jp ? 0x5074 : 0x5067,base=jp ? 0x50a2 : 0x5088;
    const uint8_t call[]={0x44,jp ? 0x2c : 0x1f,0x90,jp ? 0xab : 0xb1};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    bool returning=cpu->pc==caller || cpu->pc==caller+2u;
    unsigned depth=returning ? 0u : 2u;
    if ((!returning && !dir_frame(b,cpu->sp,0,(uint16_t)(caller+1u))) ||
        !loaded_loop_record_parent(b,cpu->sp,depth,jp) ||
        !loaded_cd_code_matches(b,caller,call,sizeof call) ||
        !loaded_cd_code_matches(b,base,jp ? jc : uc,jp ? sizeof jc : sizeof uc))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n,off=(uint16_t)(c.pc-(returning ? caller : base));
    if (returning && off==0u) {
        uint16_t ret=(uint16_t)(caller+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=base; n=8;
    } else if (returning && off==2u) {
        bool take=!(c.p&1u);
        c.pc=take ? (jp ? 0x5023 : 0x501c) : (uint16_t)(caller+4u);
        n=take ? 4 : 2;
    } else if (returning) return THERON_LOADED_ENTRY_INVALID;
    else if (off==0u || (jp && off==6u)) {
        if (!theron_v1_scene_cold_bus_read(b,off==0u ? 0x20f8 : 0x20f9,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4;
    } else if (off==2u || (jp && off==8u)) {
        compare(&c,off==2u ? (jp ? 0x8f : 0x01) : 0x81); c.pc+=2; n=2;
    } else if (off==4u || (jp && off==10u)) {
        bool take=!(c.p&2u);
        c.pc=take ? (jp ? 0x50b5 : 0x5095) : (uint16_t)(c.pc+2u);
        n=take ? 4 : 2;
    } else if (off==(jp ? 12u : 6u)) {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=jp ? 0x5111 : 0x50df; n=7;
    } else if (off==(jp ? 15u : 9u)) {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=jp ? 0x508b : 0x507e; n=8;
    } else if (off==(jp ? 17u : 11u) || off==(jp ? 19u : 13u)) {
        if (off==(jp ? 19u : 13u)) c.p|=1u; else c.p&=(uint8_t)~1u;
        ++c.pc; n=2;
    } else if (off==(jp ? 18u : 12u) || off==(jp ? 20u : 14u)) {
        uint8_t lo,hi;
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Test the next live work pointer and retry through the source caller. */
static TheronV1LoadedEntryResult loaded_loop_record_test_next(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jp_code[]={0xa5,0xf8,0xc9,0x8f,0xd0,0x0d,0xa5,0xf9,
        0xc9,0x81,0xd0,0x07,0x20,0x11,0x51,0x44,0xd8,0x18,0x60,0x38,0x60};
    static const uint8_t us_code[]={0xa5,0xf8,0xc9,0x01,0xd0,0x07,0x20,0xdf,
        0x50,0x44,0xeb,0x18,0x60,0x38,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x50a2 : 0x5088, caller=jp ? 0x5030 : 0x5029;
    bool returning=cpu->pc>=caller && cpu->pc<=caller+5u;
    unsigned depth=returning ? 0u : 2u;
    if ((!returning && !dir_frame(b,cpu->sp,0,(uint16_t)(caller+2u))) ||
        !loaded_loop_record_parent(b,cpu->sp,depth,jp))
        return THERON_LOADED_ENTRY_INVALID;
    const uint8_t *code=jp ? jp_code : us_code;
    unsigned len=jp ? sizeof jp_code : sizeof us_code;
    uint8_t v;
    for (unsigned i=0;i<len;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    uint8_t call[]={0x20,(uint8_t)base,(uint8_t)(base>>8),0x90,0xee,0x20,
        jp ? 0xcc : 0xa6,0x50};
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(caller+i),&v) || v!=call[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n,off=(uint16_t)(c.pc-(returning ? caller : base));
    if (returning) {
        if (off==0u) {
            uint16_t ret=(uint16_t)(caller+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=base; n=7;
        } else if (off==3u) { c.pc=(uint16_t)(caller+((c.p&1u) ? 5u : (unsigned)-13)); n=(c.p&1u) ? 2 : 4; }
        else if (off==5u) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=jp ? 0x50cc : 0x50a6; n=7;
        } else return THERON_LOADED_ENTRY_INVALID;
    } else if (off==0u || (jp && off==6u)) {
        if (!theron_v1_scene_cold_bus_read(b,off==0 ? 0x20f8 : 0x20f9,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4;
    } else if (off==2u || (jp && off==8u)) {
        compare(&c,off==2 ? (jp ? 0x8f : 0x01) : 0x81); c.pc+=2; n=2;
    } else if (off==4u || (jp && off==10u)) {
        c.pc=(uint16_t)(base+((c.p&2u) ? off+2u : (jp ? 19u : 13u)));
        n=(c.p&2u) ? 2 : 4;
    } else if (off==(jp ? 12u : 6u) || off==(jp ? 15u : 9u)) {
        bool sub=off==(jp ? 15u : 9u);
        uint16_t ret=(uint16_t)(c.pc+(sub ? 1u : 2u));
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=sub ? (jp ? 0x508b : 0x507e) : (jp ? 0x5111 : 0x50df);
        n=sub ? 8 : 7;
    } else if (off==(jp ? 17u : 11u) || off==(jp ? 19u : 13u)) {
        if (off==(jp ? 19u : 13u)) c.p|=1u; else c.p&=(uint8_t)~1u;
        ++c.pc; n=2;
    } else if (off==(jp ? 18u : 12u) || off==(jp ? 20u : 14u)) {
        uint8_t lo,hi;
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Execute the second source pointer test with its regional caller frame. */
static bool loaded_item_post11_frame(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned depth,bool jp);
static TheronV1LoadedEntryResult loaded_loop_record_cross(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jp_code[]={0xa5,0xf8,0xc9,0x97,0xd0,0x04,0xa5,0xf9,0xc9,0x81,0x60};
    static const uint8_t us_code[]={0xa5,0xf8,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x5097 : 0x5085, caller=jp ? 0x502d : 0x5026;
    bool final_call=(cpu->pc>= (jp ? 0x506fu : 0x5062u) &&
                      cpu->pc<= (jp ? 0x5073u : 0x5066u)) ||
        dir_frame(b,cpu->sp,0,jp ? 0x5070 : 0x5063);
    if (final_call) caller=jp ? 0x506f : 0x5062;
    bool returning=cpu->pc>=caller && cpu->pc<=caller+(final_call ? 4u : (jp ? 2u : 4u));
    unsigned depth=returning ? 0u : 2u;
    bool foreground=dir_frame(b,cpu->sp,depth,jp ? 0x5971 : 0x58f7);
    if ((!returning && !dir_frame(b,cpu->sp,0,(uint16_t)(caller+(final_call ? 1u : (unsigned)-1)))) ||
        (foreground ? !loaded_loop_record_parent(b,cpu->sp,depth,jp) :
         (!dir_frame(b,cpu->sp,depth,jp ? 0x58d4 : 0x585a) ||
          !dir_frame(b,cpu->sp,depth+4u,jp ? 0x575a : 0x56e0) ||
          !loaded_loop_outer(b,cpu->sp,depth+8u,jp ? 0x5729 : 0x56af))))
        return THERON_LOADED_ENTRY_INVALID;
    const uint8_t *code=jp ? jp_code : us_code;
    unsigned len=jp ? sizeof jp_code : sizeof us_code;
    uint8_t v;
    for (unsigned i=0;i<len;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    uint8_t tail[]={0xd0,0x01,0x60,0x20,jp ? 0xa2 : 0x88};
    if (final_call) {
        /* BSR to the regional pointer comparison, then BNE/RTS. */
        uint8_t final_tail[]={0x44,jp ? 0x26 : 0x21,0xd0,0x01,0x60};
        for (unsigned i=0;i<sizeof final_tail;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(caller+i),&v) || v!=final_tail[i])
                return THERON_LOADED_ENTRY_INVALID;
    } else
    for (unsigned i=0;i<sizeof tail;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(caller+i),&v) || v!=tail[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n,off=(uint16_t)(c.pc-(returning ? caller : base));
    if (returning && final_call) {
        if (off==0u) {
            uint16_t ret=(uint16_t)(c.pc+1u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=base; n=8;
        } else if (off==2u) {
            c.pc=(uint16_t)(caller+((c.p&2u) ? 4u : 5u)); n=(c.p&2u) ? 2 : 4;
        } else if (off==4u) {
            uint8_t lo,hi;
            if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        } else return THERON_LOADED_ENTRY_INVALID;
    } else if (returning) switch (off) {
    case 0: c.pc=(uint16_t)(caller+((c.p&2u) ? 2u : 3u)); n=(c.p&2u) ? 2 : 4; break;
    case 2: case 4: {
        if (off==2u || (!jp && off==4u)) {
            uint8_t lo,hi;
            if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        } else return THERON_LOADED_ENTRY_INVALID;
        break;
    }
    case 3:
        {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=jp ? 0x50a2 : 0x5088; n=7;
        }
        break;
    default: return THERON_LOADED_ENTRY_INVALID;
    } else switch (off) {
    case 0: case 6:
        if (!theron_v1_scene_cold_bus_read(b,off==0 ? 0x20f8 : 0x20f9,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: case 8:
        if (!jp && off==2u) {
            uint8_t lo,hi;
            if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        } else { compare(&c,off==2 ? 0x97 : 0x81); c.pc+=2; n=2; }
        break;
    case 4: c.pc+=(c.p&2u) ? 2u : 6u; n=(c.p&2u) ? 2 : 4; break;
    case 10: {
        uint8_t lo,hi;
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    default:
        if (jp || off!=2u) return THERON_LOADED_ENTRY_INVALID;
        else {
            uint8_t lo,hi;
            if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        }
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
static bool loaded_item_post11_frame(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned depth,bool jp);
/* Test the live work pointer and preserve the source call and retry flags. */
static TheronV1LoadedEntryResult loaded_loop_record_test(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jp_code[]={0xa5,0xf8,0xc9,0x4f,0xd0,0x0d,0xa5,0xf9,
        0xc9,0x81,0xd0,0x07,0x20,0xce,0x51,0x44,0xc3,0x18,0x60,0x38,0x60};
    static const uint8_t us_code[]={0xa5,0xf8,0xc9,0x04,0xd0,0x07,0x20,0x98,
        0x51,0x44,0xdc,0x18,0x60,0x38,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x50b7 : 0x5097, caller=jp ? 0x5025 : 0x501e;
    unsigned len=jp ? sizeof jp_code : sizeof us_code;
    const uint8_t *code=jp ? jp_code : us_code;
    bool in_caller=cpu->pc>=caller && cpu->pc<=caller+5u;
    unsigned depth=in_caller ? 0u : 2u;
    bool foreground=dir_frame(b,cpu->sp,depth,jp ? 0x5971 : 0x58f7);
    if ((!in_caller && !dir_frame(b,cpu->sp,0,(uint16_t)(caller+2u))) ||
        (foreground ? !loaded_loop_record_parent(b,cpu->sp,depth,jp) :
         (!dir_frame(b,cpu->sp,depth,jp ? 0x58d4 : 0x585a) ||
          !dir_frame(b,cpu->sp,depth+4u,jp ? 0x575a : 0x56e0) ||
          !loaded_loop_outer(b,cpu->sp,depth+8u,jp ? 0x5729 : 0x56af))))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    for (unsigned i=0;i<len;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    uint16_t next=jp ? 0x5097 : 0x5085;
    uint8_t call[]={0x20,(uint8_t)base,(uint8_t)(base>>8),0x90,0xf9,0x20,
        (uint8_t)next,(uint8_t)(next>>8)};
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(caller+i),&v) || v!=call[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n,off=(uint16_t)(c.pc-(in_caller ? caller : base));
    if (in_caller) {
        if (off==0u) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=base; n=7;
        } else if (off==3u) { c.pc=(uint16_t)(caller+((c.p&1u) ? 5u : 0u)); n=(c.p&1u) ? 2 : 4; }
        else if (off==5u) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=next; n=7;
        } else return THERON_LOADED_ENTRY_INVALID;
    } else if (off==0u || (jp && off==6u)) {
        if (!theron_v1_scene_cold_bus_read(b,off==0 ? 0x20f8 : 0x20f9,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4;
    } else if (off==2u || (jp && off==8u)) {
        compare(&c,off==2 ? (jp ? 0x4f : 0x04) : 0x81); c.pc+=2; n=2;
    } else if (off==4u || (jp && off==10u)) {
        unsigned dest=jp ? 19u : 13u;
        c.pc=(uint16_t)(base+((c.p&2u) ? off+2u : dest));
        n=(c.p&2u) ? 2 : 4;
    } else if (off==(jp ? 12u : 6u) || off==(jp ? 15u : 9u)) {
        bool sub=off==(jp ? 15u : 9u);
        uint16_t ret=(uint16_t)(c.pc+(sub ? 1u : 2u));
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=sub ? (jp ? 0x508b : 0x507e) : (jp ? 0x51ce : 0x5198);
        n=sub ? 8 : 7;
    } else if (off==(jp ? 17u : 11u) || off==(jp ? 19u : 13u)) {
        if (off==(jp ? 19u : 13u)) c.p|=1u; else c.p&=(uint8_t)~1u;
        ++c.pc; n=2;
    } else if (off==(jp ? 18u : 20u) || off==(jp ? 20u : 14u)) {
        uint8_t lo,hi;
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Load the live indirect work pointer and resume the source service. */
static TheronV1LoadedEntryResult loaded_loop_record_pointer(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jp_code[]={0xc2,0xb1,0x00,0x85,0xf9,0xc8,0xb1,0x00,0x85,0xf8,0x60};
    static const uint8_t us_code[]={0xb2,0x00,0x85,0xf8,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t resume=jp ? 0x5025 : 0x501e, target=jp ? 0x50b7 : 0x5097;
    bool returning=cpu->pc>=resume && cpu->pc<=resume+2u;
    bool final_call=!returning && dir_frame(b,cpu->sp,0,jp ? 0x506e : 0x5061);
    if (returning) {
        if (!loaded_loop_record_parent(b,cpu->sp,0,jp))
            return THERON_LOADED_ENTRY_INVALID;
    } else if ((!final_call && !dir_frame(b,cpu->sp,0,(uint16_t)(resume-1u))) ||
        !loaded_loop_record_parent(b,cpu->sp,2,jp))
        return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x4fdf : 0x4fdf;
    const uint8_t *code=jp ? jp_code : us_code;
    unsigned len=jp ? sizeof jp_code : sizeof us_code;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<len;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    uint8_t call[]={0x20,(uint8_t)target,(uint8_t)(target>>8)};
    if (final_call) {
        resume=jp ? 0x506c : 0x505f;
        call[1]=0xdf; call[2]=0x4f;
    }
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(resume+i),&v) || v!=call[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (returning) {
        if (c.pc!=resume) return THERON_LOADED_ENTRY_INVALID;
        uint16_t ret=(uint16_t)(resume+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=target; n=7;
    } else {
        unsigned off=(uint16_t)(c.pc-base);
        if (jp && off==0) { c.y=0; ++c.pc; n=2; }
        else if ((jp && (off==1 || off==6)) || (!jp && off==0)) {
            if (!theron_v1_scene_cold_bus_read(b,0x2000,&lo) ||
                !theron_v1_scene_cold_bus_read(b,0x2001,&hi) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((uint16_t)hi<<8))+(jp ? c.y : 0u)),&c.a))
                return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a); c.pc+=2; n=7;
        } else if ((jp && (off==3 || off==8)) || (!jp && off==2)) {
            uint16_t addr=jp && off==3 ? 0x20f9 : 0x20f8;
            if (!theron_v1_scene_cold_bus_write(b,addr,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=4;
        } else if (jp && off==5) { ++c.y; nz(&c,c.y); ++c.pc; n=2; }
        else if (off==len-1u) {
            if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        } else return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Prepare the source service's live pointers and work fields. */
static TheronV1LoadedEntryResult loaded_loop_record_service(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t prefix[]={0x18,0xad,0x98,0x4f,0x6d,0xd9,0x4f,0x85,0x00,
        0xad,0x99,0x4f,0x6d,0xda,0x4f,0x85,0x01,0xad,0x89,0x4f,0x85,0x10,
        0xad,0x8a,0x4f,0x85,0x11,0xad,0x8b,0x4f,0x8d,0x93,0x4f,
        0xad,0x8c,0x4f,0x8d,0x94,0x4f,0xad,0x8d,0x4f,0x4a,0x85,0x04,
        0x8d,0x95,0x4f,0xad,0x96,0x4f,0x8d,0x97,0x4f,0x9c,0,0x50,0x44,0};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x4fea : 0x4fe4, caller=jp ? 0x58d2 : 0x5858;
    uint16_t after=jp ? 0x58d4 : 0x585a;
    bool in_caller=cpu->pc>=caller && cpu->pc<=caller+7u;
    if (in_caller) {
        if (!dir_frame(b,cpu->sp,2,jp ? 0x575a : 0x56e0) ||
            !loaded_loop_outer(b,cpu->sp,6,jp ? 0x5729 : 0x56af))
            return THERON_LOADED_ENTRY_INVALID;
    } else if (!dir_frame(b,cpu->sp,0,after) ||
        !dir_frame(b,cpu->sp,4,jp ? 0x575a : 0x56e0) ||
        !loaded_loop_outer(b,cpu->sp,8,jp ? 0x5729 : 0x56af))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t call[]={0x20,(uint8_t)base,(uint8_t)(base>>8),0xa9,0x0a,0x85,0x0a,
        0x4c,jp ? 0x2c : 0xb2,jp ? 0x58 : 0x57},v;
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(caller+i),&v) || v!=call[i])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof prefix;i++) {
        uint8_t expected=i==55 ? (jp ? 0xf4 : 0xc2) :
            i==58 ? (jp ? 0xba : 0xc1) : prefix[i];
        if (!jp && i==42u) continue;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i-(!jp && i>42u ? 1u : 0u)),&v) || v!=expected)
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (in_caller) switch ((uint16_t)(c.pc-caller)) {
    case 0:
        if (!push(b,&c,(uint8_t)(after>>8)) || !push(b,&c,(uint8_t)after))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=base; n=7; break;
    case 3: c.a=10; nz(&c,c.a); c.pc+=2; n=2; break;
    case 5:
        if (!theron_v1_scene_cold_bus_write(b,0x200a,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 7: c.pc=jp ? 0x582c : 0x57b2; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    } else switch ((uint16_t)(c.pc-base+(!jp && c.pc>=base+42u ? 1u : 0u))) {
    case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 1: case 9: case 17: case 22: case 27: case 33: case 39: case 48: {
        static const uint8_t low[]={0x98,0x99,0x89,0x8a,0x8b,0x8c,0x8d,0x96};
        static const unsigned offsets[]={1,9,17,22,27,33,39,48};
        unsigned off=(uint16_t)(c.pc-base+(!jp && c.pc>=base+42u ? 1u : 0u)),j=0;
        while (j<8 && offsets[j]!=off) ++j;
        if (j==8 || !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4f00u|low[j]),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 4: case 12:
        if (!theron_v1_scene_cold_bus_read(b,c.pc==base+4u ? 0x4fd9 : 0x4fda,&v))
            return THERON_LOADED_ENTRY_INVALID;
        adc(&c,v); c.pc+=3; n=5; break;
    case 7: case 15: case 20: case 25: case 43: {
        uint16_t addr=(uint16_t)(0x2000u| (c.pc==base+7u ? 0 : c.pc==base+15u ? 1 :
            c.pc==base+20u ? 0x10 : c.pc==base+25u ? 0x11 : 4));
        if (!theron_v1_scene_cold_bus_write(b,addr,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    }
    case 30: case 36: case 45: case 51:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==base+30u ? 0x4f93 :
            c.pc==base+36u ? 0x4f94 : c.pc==(uint16_t)(base+(jp ? 45u : 44u)) ? 0x4f95 : 0x4f97,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 42:
        if (!jp) return THERON_LOADED_ENTRY_INVALID;
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 54:
        if (!theron_v1_scene_cold_bus_write(b,jp ? 0x50f4 : 0x50c2,0))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 57: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x4fdf; n=8; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Copy the selected source record into the live item fields. */
static TheronV1LoadedEntryResult loaded_loop_nested_record(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t fields[]={0x8b,0x8c,0x89,0x8a,0x8f,0x98,0x99,0x9a,0x9b};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x5895 : 0x581b, dest=jp ? 0x5529 : 0x54af;
    if (!dir_frame(b,cpu->sp,2,jp ? 0x575a : 0x56e0) ||
        !loaded_loop_outer(b,cpu->sp,6,jp ? 0x5729 : 0x56af))
        return THERON_LOADED_ENTRY_INVALID;
    unsigned off=(uint16_t)(cpu->pc-base);
    uint8_t v;
#define RCHECK(a,x) do { if (!theron_v1_scene_cold_bus_read(b,(a),&v) || v!=(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    RCHECK(base,0xa0); RCHECK(base+1u,1);
    for (unsigned j=0;j<sizeof fields;j++) {
        unsigned pos=2u+j*6u;
        RCHECK(base+pos,0xb1); RCHECK(base+pos+1u,0x18);
        RCHECK(base+pos+2u,0x8d); RCHECK(base+pos+3u,fields[j]);
        RCHECK(base+pos+4u,0x4f);
        if (j+1u<sizeof fields) RCHECK(base+pos+5u,0xc8);
    }
    RCHECK(base+55u,0x9c); RCHECK(base+56u,0x96); RCHECK(base+57u,0x4f);
    RCHECK(base+58u,0x20); RCHECK(base+59u,(uint8_t)dest); RCHECK(base+60u,(uint8_t)(dest>>8));
#undef RCHECK
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (off==0) { c.y=1; nz(&c,c.y); c.pc+=2; n=2; }
    else if (off>=2 && off<55) {
        unsigned j=(off-2u)/6u, sub=(off-2u)%6u;
        if (j>=sizeof fields) return THERON_LOADED_ENTRY_INVALID;
        if (sub==0) {
            uint8_t lo,hi;
            if (!theron_v1_scene_cold_bus_read(b,0x2018,&lo) ||
                !theron_v1_scene_cold_bus_read(b,0x2019,&hi) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a))
                return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a); c.pc+=2; n=7;
        } else if (sub==2) {
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x4f00u|fields[j]),c.a))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc+=3; n=5;
        } else if (sub==5 && j+1u<sizeof fields) { ++c.y; nz(&c,c.y); ++c.pc; n=2; }
        else return THERON_LOADED_ENTRY_INVALID;
    } else if (off==55) {
        if (!theron_v1_scene_cold_bus_write(b,0x4f96,0)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5;
    } else if (off==58) {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=dest; n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Restore the enclosing pointer and select the next source pass. */
static TheronV1LoadedEntryResult loaded_loop_nested_select(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x585e : 0x57e4, target=jp ? 0x582c : 0x57b2;
    uint8_t code[]={0x68,0x85,0x19,0x68,0x85,0x18,0xa9,0x03,0x85,0x0a,
        0x4c,(uint8_t)target,(uint8_t)(target>>8)},v;
    unsigned off=(uint16_t)(cpu->pc-base);
    if (off>=sizeof code) return THERON_LOADED_ENTRY_INVALID;
    unsigned depth=off==0 ? 2u : off<=3u ? 1u : 0u;
    if (!dir_frame(b,cpu->sp,depth+2u,jp ? 0x575a : 0x56e0) ||
        !loaded_loop_outer(b,cpu->sp,depth+6u,jp ? 0x5729 : 0x56af))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: case 3:
        if (!dir_pop(b,&c,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 1: case 4:
        if (!theron_v1_scene_cold_bus_write(b,off==1 ? 0x2019 : 0x2018,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 6: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
    case 8:
        if (!theron_v1_scene_cold_bus_write(b,0x200a,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 10: c.pc=target; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Restore the saved pointer bytes when the indexed handler returns. */
static TheronV1LoadedEntryResult loaded_loop_nested_unwind(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x586b : 0x57f1;
    unsigned off=(uint16_t)(cpu->pc-base),depth=2u-off;
    uint8_t v;
    if (off>2u || !dir_frame(b,cpu->sp,depth,jp ? 0x585d : 0x57e3) ||
        !dir_frame(b,cpu->sp,depth+6u,jp ? 0x575a : 0x56e0) ||
        !loaded_loop_outer(b,cpu->sp,depth+10u,jp ? 0x5729 : 0x56af))
        return THERON_LOADED_ENTRY_INVALID;
    const uint8_t code[]={0x68,0x68,0x60};
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (off<2u) {
        if (!dir_pop(b,&c,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); ++c.pc; n=4;
    } else {
        uint8_t lo,hi;
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Restore the source pointer and advance it before the next item pass. */
static TheronV1LoadedEntryResult loaded_loop_nested_advance(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0x68,0x85,0x19,0x68,0x85,0x18,0x18,
        0xa5,0x18,0x65,0x0a,0x85,0x18,0x90,0x02,0xe6,0x19,0x80,0xc1};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x582c : 0x57b2;
    unsigned off=(uint16_t)(cpu->pc-base);
    if (off>=sizeof code) return THERON_LOADED_ENTRY_INVALID;
    unsigned depth=off==0 ? 2u : off<=3u ? 1u : 0u;
    bool direct=dir_frame(b,cpu->sp,depth,jp ? 0x575a : 0x56e0);
    bool resumed=dir_frame(b,cpu->sp,depth,jp ? 0x579c : 0x5722) &&
        loaded_loop_outer(b,cpu->sp,depth+5u,jp ? 0x5729 : 0x56af);
    if (!resumed && ((!direct && (!dir_frame(b,cpu->sp,depth,jp ? 0x585d : 0x57e3) ||
         !dir_frame(b,cpu->sp,depth+6u,jp ? 0x575a : 0x56e0))) ||
        !loaded_loop_outer(b,cpu->sp,depth+(direct ? 4u : 10u),jp ? 0x5729 : 0x56af)))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: case 3:
        if (!dir_pop(b,&c,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 1: case 4:
        if (!theron_v1_scene_cold_bus_write(b,off==1 ? 0x2019 : 0x2018,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 6: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 7:
        if (!theron_v1_scene_cold_bus_read(b,0x2018,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 9:
        if (!theron_v1_scene_cold_bus_read(b,0x200a,&v)) return THERON_LOADED_ENTRY_INVALID;
        adc(&c,v); c.pc+=2; n=4; break;
    case 11:
        if (!theron_v1_scene_cold_bus_write(b,0x2018,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 13: c.pc+=(c.p&1u) ? 2u : 4u; n=(c.p&1u) ? 2u : 4u; break;
    case 15:
        if (!theron_v1_scene_cold_bus_read(b,0x2019,&v)) return THERON_LOADED_ENTRY_INVALID;
        ++v;
        if (!theron_v1_scene_cold_bus_write(b,0x2019,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=2; n=6; break;
    case 17: c.pc=(uint16_t)(base+19u-63u); n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Continue the nested item handler after its live service returns. */
static TheronV1LoadedEntryResult loaded_loop_nested_return(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x58f2 : 0x5878, target=jp ? 0x582c : 0x57b2;
    uint8_t code[]={0xa9,0x07,0x85,0x0a,0x4c,(uint8_t)target,(uint8_t)(target>>8)},v;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    if (!dir_frame(b,cpu->sp,2,jp ? 0x585d : 0x57e3) ||
        !dir_frame(b,cpu->sp,8,jp ? 0x575a : 0x56e0) ||
        !loaded_loop_outer(b,cpu->sp,12,jp ? 0x5729 : 0x56af))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: c.a=7; nz(&c,c.a); c.pc+=2; n=2; break;
    case 2:
        if (!theron_v1_scene_cold_bus_write(b,0x200a,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 4: c.pc=target; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Enter the nested item service and preserve its distinct caller frame. */
static TheronV1LoadedEntryResult loaded_loop_nested_service(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    uint16_t base=jp ? 0x5555 : 0x54db, dest=jp ? 0x53e8 : 0x536e;
    uint16_t handler=jp ? 0x58eb : 0x5871;
    G(dir_frame(b,cpu->sp,0,(uint16_t)(handler+6u)) &&
      dir_frame(b,cpu->sp,4,jp ? 0x585d : 0x57e3) &&
      dir_frame(b,cpu->sp,10,jp ? 0x575a : 0x56e0) &&
      loaded_loop_outer(b,cpu->sp,14,jp ? 0x5729 : 0x56af));
    uint8_t code[]={0x20,(uint8_t)dest,(uint8_t)(dest>>8),0xb0,0x02,0x44,0x0d,0x60},v;
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(base+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch((uint16_t)(c.pc-base)) {
    case 0: case 5: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if(c.pc==base) ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=c.pc==base ? dest : (uint16_t)(base+0x14u); n=7;
        if(c.pc!=dest) n=8;
        break;
    }
    case 3: c.pc=(uint16_t)(base+((c.p&1u) ? 7u : 5u)); n=(c.p&1u) ? 4 : 2; break;
    case 7: {
        uint8_t lo,hi;
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi) &&
          lo==(uint8_t)(handler+6u) && hi==(uint8_t)((handler+6u)>>8));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}
/* Restore the saved list pointer when the dispatched item is empty. */
static TheronV1LoadedEntryResult loaded_loop_restore(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x68,0x85,0x0d,0x68,0x85,0x0c};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    uint8_t v;
    bool jp=cpu->pc>=0x575bu && cpu->pc<=0x5760u;
    uint16_t base=jp ? 0x575b : 0x56e1;
    unsigned off=(uint16_t)(cpu->pc-base);
    /* PLA consumes one saved byte at each occurrence. */
    unsigned depth=off==0 ? 2u : off<=3u ? 1u : 0u;
    CHECK(loaded_loop_outer(b,cpu->sp,depth,jp ? 0x5729 : 0x56af));
    for (unsigned j=0;j<sizeof code;j++)
        CHECK(theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) && v==code[j]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: case 3: CHECK(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 1: case 4:
        CHECK(theron_v1_scene_cold_bus_write(b,off==1 ? 0x200d : 0x200c,c.a));
        c.pc+=2; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* A nested dispatcher saves the previous $18/$19 pointer below its
 * return address. In the IRQ-mapped path the outer dispatcher retained
 * another pointer between $575A and the $4670 call frame. */
static bool loaded_item_parent_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    if (!dir_frame(b,sp,depth,jp ? 0x575a : 0x56e0)) return false;
    if (b && b->mpr[3]==0x81 && b->mpr[4]==0x84)
        return dir_frame(b,sp,depth+4u,0x8326) &&
            dir_frame(b,sp,depth+6u,0x8023) && dir_frame(b,sp,depth+8u,0x4013);
    /* $4297/$429A push the stream pointer beneath the $429C return.
     * The saved word is data and may change with the active stream. */
    static const uint8_t save_restore[]={0x48,0xa5,0x1d,0x48,0x44,0x09,
        0x68,0x85,0x1d,0x68,0x85,0x1c};
    return loaded_loop_mapping(b) && b->mpr[3]==0x68 &&
        loaded_cd_code_matches(b,0x4297,save_restore,sizeof save_restore) &&
        loaded_loop_outer(b,sp,depth+4u,jp ? 0x5729 : 0x56af);
}
static bool loaded_item_copy_parent(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    return (dir_frame(b,sp,depth,jp ? 0x5916 : 0x589c) ||
            dir_frame(b,sp,depth,jp ? 0x5947 : 0x58cd)) &&
        loaded_item_parent_frame(b,sp,depth+4u,jp);
}
/* Selector 11 calls the shared field copier before its second service.
 * Its BSR return is distinct from selector 10's return. */
static TheronV1LoadedEntryResult loaded_item_selector11(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x44,0xd9,0x44,0x3a,0x80,0xcd};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x5946u+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    if (!loaded_item_parent_frame(b,cpu->sp,2,true))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x5946: case 0x5948: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=c.pc==0x5946 ? 0x5921 : 0x5984; n=8; break;
    }
    case 0x594a: c.pc=0x5919; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* The selected item first calls a source setup routine before its data
 * service. Preserve both the BSR and nested JSR return frames. */
static TheronV1LoadedEntryResult loaded_item_setup(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
         !((b->mpr[3]==0x81 && b->mpr[4]==0x84) ||
          (b->mpr[3]==0x68 && b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b)) || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    uint8_t v;
    bool jp=cpu->pc==0x5915u || cpu->pc==0x5921u;
    uint16_t base=jp ? 0x5915 : 0x589b;
    uint16_t dest=jp ? 0x586e : 0x57f4;
    uint8_t code[]={0x44,0x0a,0x44,0x35,0xa9,0x0c,0x85,0x0a,0x4c,0,0,0x60,
        0x20,0,0};
    uint16_t jump=jp ? 0x582c : 0x57b2;
    code[9]=(uint8_t)jump; code[10]=(uint8_t)(jump>>8);
    code[13]=(uint8_t)dest; code[14]=(uint8_t)(dest>>8);
    for (unsigned j=0;j<sizeof code;j++)
        CHECK(theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) && v==code[j]);
    bool nested=cpu->pc==base+12u;
    if (nested) CHECK(dir_frame(b,cpu->sp,0,(uint16_t)(base+1u)) ||
        dir_frame(b,cpu->sp,0,jp ? 0x5947 : 0x58cd));
    unsigned depth=nested ? 2u : 0u;
    CHECK(loaded_item_parent_frame(b,cpu->sp,depth+2u,jp));
    TheronV1ColdCpu c=*cpu;
    if (c.pc!=base && !nested) return THERON_LOADED_ENTRY_INVALID;
    uint16_t ret=(uint16_t)(c.pc+(nested ? 2u : 1u));
    CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
    c.pc=nested ? dest : (uint16_t)(base+12u);
    *cpu=c; *cycles=nested ? 7u : 8u; return THERON_LOADED_ENTRY_STEP;
#undef CHECK
}
/* Copy four fields from the live item and enter the next source helper. */
static TheronV1LoadedEntryResult loaded_item_fields(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa0,1,0xb1,0x18,0x8d,0x8b,0x4f,0xc8,
        0xb1,0x18,0x8d,0x8c,0x4f,0xc8,0xb1,0x18,0x8d,0x8d,0x4f,0xc8,
        0xb1,0x18,0x8d,0x8e,0x4f,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
         !((b->mpr[3]==0x81 && b->mpr[4]==0x84) ||
          (b->mpr[3]==0x68 && b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b)) || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    /* The region follows the source PC. $831F is mutable game data. */
    bool jp=(cpu->pc>=0x586eu && cpu->pc<=0x5887u) || cpu->pc==0x5924u;
    v=jp ? 0x57 : 0x27;
    uint16_t base=v==0x57 ? 0x586e : 0x57f4;
    uint16_t next=v==0x57 ? 0x5888 : 0x580e;
    uint16_t handler=v==0x57 ? 0x5915 : 0x589b;
    if (cpu->pc==handler+15u) {
        CHECK(loaded_item_copy_parent(b,cpu->sp,0,v==0x57));
        CHECK(READ(cpu->pc,&lo) && lo==0x20 && READ((uint16_t)(cpu->pc+1u),&lo) &&
            READ((uint16_t)(cpu->pc+2u),&hi) && (uint16_t)(lo|((uint16_t)hi<<8))==next);
        TheronV1ColdCpu c=*cpu;
        uint16_t ret=(uint16_t)(c.pc+2u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=next; *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
    }
    CHECK(dir_frame(b,cpu->sp,0,(uint16_t)(handler+14u)) &&
        loaded_item_copy_parent(b,cpu->sp,2,v==0x57));
    for (unsigned j=0;j<sizeof code;j++) CHECK(READ((uint16_t)(base+j),&v) && v==code[j]);
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base),n;
    switch (off) {
    case 0: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 2: case 8: case 14: case 20:
        CHECK(READ(0x2018,&lo) && READ(0x2019,&hi) &&
            READ((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 4: case 10: case 16: case 22:
        CHECK(WRITE((uint16_t)(0x4f8bu+(off-4u)/6u),c.a)); c.pc+=3; n=5; break;
    case 7: case 13: case 19: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 25:
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Copy the last two fields of this source item. */
static TheronV1LoadedEntryResult loaded_item_tail(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
         !((b->mpr[3]==0x81 && b->mpr[4]==0x84) ||
          (b->mpr[3]==0x68 && b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b)) || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    uint8_t v,lo,hi;
    bool jp=cpu->pc>=0x5888u && cpu->pc<=0x5894u;
    v=jp ? 0x57 : 0x27;
    uint16_t base=v==0x57 ? 0x5888 : 0x580e;
    uint16_t first=0x4f92;
    uint16_t handler=v==0x57 ? 0x5915 : 0x589b;
    CHECK(dir_frame(b,cpu->sp,0,(uint16_t)(handler+17u)) &&
        loaded_item_copy_parent(b,cpu->sp,2,v==0x57));
    uint8_t code[]={0xc8,0xb1,0x18,0x8d,(uint8_t)first,0x4f,0xc8,
        0xb1,0x18,0x8d,0x8a,0x4f,0x60};
    for (unsigned j=0;j<sizeof code;j++) CHECK(READ((uint16_t)(base+j),&v) && v==code[j]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: case 6: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 1: case 7:
        CHECK(READ(0x2018,&lo) && READ(0x2019,&hi) &&
            READ((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 3: case 9:
        CHECK(theron_v1_scene_cold_bus_write(b,c.pc==base+3u ? first : 0x4f8a,c.a));
        c.pc+=3; n=5; break;
    case 12:
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* The selected item's remaining five fields are copied in source order. */
static TheronV1LoadedEntryResult loaded_item_more(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t fields[]={0x89,0x8f,0x96,0x9a,0x9b};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
         !((b->mpr[3]==0x81 && b->mpr[4]==0x84) ||
          (b->mpr[3]==0x68 && b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b)) || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    uint8_t v,lo,hi;
    bool jp=cpu->pc>=0x5927u && cpu->pc<=0x5945u;
    v=jp ? 0x57 : 0x27;
    uint16_t base=v==0x57 ? 0x5927 : 0x58ad;
    CHECK(loaded_item_copy_parent(b,cpu->sp,0,v==0x57));
    for (unsigned j=0;j<5;j++) {
        uint16_t a=(uint16_t)(base+6u*j);
        CHECK(READ(a,&v) && v==0xc8 && READ((uint16_t)(a+1u),&v) && v==0xb1 &&
            READ((uint16_t)(a+2u),&v) && v==0x18 &&
            READ((uint16_t)(a+3u),&v) && v==0x8d &&
            READ((uint16_t)(a+4u),&v) && v==fields[j] &&
            READ((uint16_t)(a+5u),&v) && v==0x4f);
    }
    CHECK(READ((uint16_t)(base+30u),&v) && v==0x60);
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base),n;
    if (off==30u) {
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else {
        unsigned j=off/6u;
        CHECK(j<5u);
        switch (off%6u) {
        case 0: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 1:
            CHECK(READ(0x2018,&lo) && READ(0x2019,&hi) &&
                READ((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 3:
            CHECK(theron_v1_scene_cold_bus_write(b,(uint16_t)(0x4f00u|fields[j]),c.a));
            c.pc+=3; n=5; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
    }
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Call the second item service after the field-copy BSR returns. */
static TheronV1LoadedEntryResult loaded_item_second(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
         !((b->mpr[3]==0x81 && b->mpr[4]==0x84) ||
          (b->mpr[3]==0x68 && b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b)) || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    uint8_t v,lo,hi;
    bool jp=cpu->pc==0x5917u || cpu->pc==0x594eu;
    v=jp ? 0x57 : 0x27;
    uint16_t handler=v==0x57 ? 0x5915 : 0x589b;
    uint16_t service=v==0x57 ? 0x594e : 0x58d4;
    uint16_t dest=v==0x57 ? 0x5555 : 0x54db;
    CHECK(READ((uint16_t)(handler+2u),&lo) && lo==0x44 &&
        READ((uint16_t)(handler+3u),&lo) && lo==0x35);
    CHECK(READ(service,&lo) && lo==0x20 && READ((uint16_t)(service+1u),&lo) &&
        READ((uint16_t)(service+2u),&hi) && (uint16_t)(lo|((uint16_t)hi<<8))==dest);
    bool nested=cpu->pc==service;
    if (nested) CHECK(dir_frame(b,cpu->sp,0,(uint16_t)(handler+3u)));
    unsigned depth=nested ? 2u : 0u;
    CHECK(loaded_item_copy_parent(b,cpu->sp,depth,jp) ||
        (dir_frame(b,cpu->sp,depth+2u,jp ? 0x575a : 0x56e0) &&
         dir_frame(b,cpu->sp,depth+6u,0x8326) &&
         dir_frame(b,cpu->sp,depth+8u,0x8023) &&
         dir_frame(b,cpu->sp,depth+10u,0x4013)));
    TheronV1ColdCpu c=*cpu;
    CHECK(c.pc==handler+2u || nested);
    uint16_t ret=(uint16_t)(c.pc+(nested ? 2u : 1u));
    CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
    c.pc=nested ? dest : service; *cpu=c; *cycles=nested ? 7u : 8u;
#undef READ
#undef CHECK
    return THERON_LOADED_ENTRY_STEP;
}
/* Selector 11 retains the second BSR and the saved item pointer beneath
 * the service's own caller. The pointer bytes are data, not return PCs. */
static bool loaded_item_11_service_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    return dir_frame(b,sp,depth,jp ? 0x5986 : 0x590c) &&
        dir_frame(b,sp,depth+2u,jp ? 0x5949 : 0x58cf) &&
        loaded_item_parent_frame(b,sp,depth+6u,jp);
}
/* Continue the first service's carry branch on the selector-11 stack. */
static TheronV1LoadedEntryResult loaded_item_11_dispatch(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jp_code[]={0x20,0xe8,0x53,0xb0,0x02,0x44,0x0d,0x60};
    static const uint8_t us_code[]={0x20,0x6e,0x53,0xb0,0x02,0x44,0x0d,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68 || !loaded_item_11_service_frame(b,cpu->sp,0,jp))
        return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x5555 : 0x54db, dest=jp ? 0x53e8 : 0x536e;
    uint8_t v;
    const uint8_t *code=jp ? jp_code : us_code;
    for (unsigned i=0;i<sizeof jp_code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 3: c.pc=(uint16_t)(base+((c.p&1u) ? 7u : 5u)); n=(c.p&1u) ? 4 : 2; break;
    case 5: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)(base+0x14u); n=8; break;
    }
    case 7: {
        uint8_t lo,hi;
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    (void)dest;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* The second selector-11 BSR calls $5555, then branches to $5966. */
static TheronV1LoadedEntryResult loaded_item_11_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jp_code[]={0x20,0x55,0x55,0x80,0xdd};
    static const uint8_t us_code[]={0x20,0xdb,0x54,0x80,0xdd};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68 || !dir_frame(b,cpu->sp,0,jp ? 0x5949 : 0x58cf) ||
        !loaded_item_parent_frame(b,cpu->sp,4,jp)) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x5984 : 0x590a;
    const uint8_t *code=jp ? jp_code : us_code;
    uint8_t v;
    for (unsigned i=0;i<sizeof jp_code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (c.pc==base) {
        uint16_t ret=(uint16_t)(base+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=jp ? 0x5555 : 0x54db; n=7;
    } else if (c.pc==base+3u) {
        c.pc=jp ? 0x5966 : 0x58ec; n=4;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* The selector-11 return enters the source's indexed foreground sequence.
 * The saved stream pointer is data, followed by the mapped stage caller. */
static bool loaded_item_post11_frame(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned depth,bool jp)
{
    return dir_frame(b,sp,depth,jp ? 0x5949 : 0x58cf) &&
        loaded_item_parent_frame(b,sp,depth+4u,jp);
}
static TheronV1LoadedEntryResult loaded_item_post11(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code_jp[]={0x20,0x08,0x52,0x20,0x89,0x59,0x20,0x29,0x55,
        0x20,0xfb,0x4f,0xad,0xde,0x4f,0xd0,0x03,0x20,0x41,0x51,0x9c,0xde,0x4f,
        0x20,0x3f,0x55,0x20,0x5d,0x55,0x60};
    static const uint8_t code_us[]={0x20,0xd2,0x51,0x20,0x0f,0x59,0x20,0xaf,0x54,
        0x20,0xf5,0x4f,0xad,0xde,0x4f,0xd0,0x03,0x20,0x0b,0x51,0x9c,0xde,0x4f,
        0x20,0xc5,0x54,0x20,0xe3,0x54,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68 || !loaded_item_post11_frame(b,cpu->sp,0,jp) ||
        !loaded_cd_code_matches(b,jp ? 0x5966 : 0x58ec,jp ? code_jp : code_us,
            sizeof code_jp)) return THERON_LOADED_ENTRY_INVALID;
    /* The first call is owned here. Later calls remain explicit boundaries. */
    TheronV1ColdCpu c=*cpu;
    uint16_t base=jp ? 0x5966 : 0x58ec;
    if (c.pc!=base) return THERON_LOADED_ENTRY_INVALID;
    uint16_t ret=(uint16_t)(base+2u);
    if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
        return THERON_LOADED_ENTRY_INVALID;
    c.pc=jp ? 0x5208 : 0x51d2;
    *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
}
/* Execute the first source pointer scan. The shared $507E/$508B helper
 * increments $00/$01, using the return word from this scan. */
static TheronV1LoadedEntryResult loaded_item_post11_scan(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t us_code[]={0x18,0xad,0x9a,0x4f,0x6d,0xd9,0x4f,0x85,0x00,
        0xad,0x9b,0x4f,0x6d,0xda,0x4f,0x85,0x01,0xae,0x91,0x4f,0xd0,0x01,0x60,
        0x20,0x7e,0x50,0xb2,0x00,0xc9,0x00,0xd0,0xf7,0xca,0xd0,0xf4,0x20,0x7e,0x50,0x60};
    static const uint8_t jp_code[]={0x18,0xad,0x9a,0x4f,0x6d,0xd9,0x4f,0x85,0x00,
        0xad,0x9b,0x4f,0x6d,0xda,0x4f,0x85,0x01,0xae,0x91,0x4f,0xd0,0x01,0x60,
        0xa0,0x01,0x20,0x8b,0x50,0xb2,0x00,0xc9,0x81,0xd0,0xf7,0xb1,0x00,0xc9,0x97,
        0xd0,0xf1,0xca,0xd0,0xee,0x20,0x8b,0x50,0x60};
    static const uint8_t us_inc[]={0xe6,0x00,0xd0,0x02,0xe6,0x01,0x60};
    static const uint8_t jp_inc[]={0x18,0xa5,0x00,0x69,0x02,0x85,0x00,0x90,0x02,0xe6,0x01,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68) return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x5208 : 0x51d2, incbase=jp ? 0x508b : 0x507e;
    uint16_t caller=jp ? 0x5968 : 0x58ee;
    unsigned off=(uint16_t)(cpu->pc-base), depth=0;
    bool increment=cpu->pc>=incbase && cpu->pc<=incbase+(jp ? 11u : 6u);
    if (increment) {
        depth=2;
        if ((!dir_frame(b,cpu->sp,0,(uint16_t)(base+(jp ? 27u : 25u))) &&
             !dir_frame(b,cpu->sp,0,(uint16_t)(base+(jp ? 45u : 37u)))) ||
            !loaded_cd_code_matches(b,incbase,jp ? jp_inc : us_inc,jp ? sizeof jp_inc : sizeof us_inc))
            return THERON_LOADED_ENTRY_INVALID;
    }
    if (!dir_frame(b,cpu->sp,depth,caller) ||
        !loaded_item_post11_frame(b,cpu->sp,depth+2u,jp) ||
        !loaded_cd_code_matches(b,base,jp ? jp_code : us_code,jp ? sizeof jp_code : sizeof us_code)) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
#define Z(a,v) R((uint16_t)(0x2000u|(uint8_t)(a)),(v))
#define S(a,v) W((uint16_t)(0x2000u|(uint8_t)(a)),(v))
    if (increment) {
        unsigned k=(uint16_t)(c.pc-incbase);
        if (jp) {
            switch(k) {
            case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
            case 1: G(Z(0,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
            case 3: adc(&c,2); c.pc+=2; n=2; break;
            case 5: G(S(0,c.a)); c.pc+=2; n=4; break;
            case 7: c.pc+=(c.p&1u) ? 2u : 4u; n=(c.p&1u) ? 2 : 4; break;
            case 9: G(Z(1,&v)); ++v; G(S(1,v)); nz(&c,v); c.pc+=2; n=6; break;
            case 11: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
                c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
            default: return THERON_LOADED_ENTRY_INVALID;
            }
        } else switch (k) {
        case 0: case 4:
            G(Z(k==0 ? 0 : 1,&v)); ++v;
            G(S(k==0 ? 0 : 1,v)); nz(&c,v); c.pc+=2; n=6; break;
        case 2: c.pc+=(c.p&2u) ? 2u : 4u; n=(c.p&2u) ? 2 : 4; break;
        case 6: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
    } else switch (off) {
    case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 1: case 4: case 9: case 12:
        G(R(off==1 ? 0x4f9a : off==4 ? 0x4fd9 : off==9 ? 0x4f9b : 0x4fda,&v));
        if (off==4 || off==12) adc(&c,v); else { c.a=v; nz(&c,c.a); }
        c.pc+=3; n=5; break;
    case 7: case 15: G(S(off==7 ? 0 : 1,c.a)); c.pc+=2; n=4; break;
    case 17: G(R(0x4f91,&c.x)); nz(&c,c.x); c.pc+=3; n=5; break;
    case 20: c.pc+=(c.p&2u) ? 2u : 3u; n=(c.p&2u) ? 2 : 4; break;
    case 22: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 23:
        if (jp) { c.y=1; nz(&c,c.y); c.pc+=2; n=2; break; }
        /* fall through */
    case 25: case 35: case 43: {
        if ((jp && off==35) || (!jp && off!=23 && off!=35))
            return THERON_LOADED_ENTRY_INVALID;
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=incbase; n=7; break;
    }
    default:
        if ((!jp && off==38u) || (jp && off==46u)) {
            G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        } else if ((!jp && off==26u) || (jp && (off==28u || off==34u))) {
            G(Z(0,&lo) && Z(1,&hi) &&
              R((uint16_t)((lo|((uint16_t)hi<<8))+(off==34u ? c.y : 0)),&c.a));
            nz(&c,c.a); c.pc+=2; n=7;
        } else if ((!jp && off==28u) || (jp && (off==30u || off==36u))) {
            uint8_t a=c.a; compare(&c,jp ? (off==30u ? 0x81 : 0x97) : 0);
            c.a=a; c.pc+=2; n=2;
        } else if ((!jp && off==30u) || (jp && (off==32u || off==38u))) {
            unsigned back=off==30u ? 7u : off==32u ? 9u : 15u;
            c.pc+=(c.p&2u) ? 2u : (uint16_t)(0u-back);
            n=(c.p&2u) ? 2 : 4;
        } else if ((!jp && off==32u) || (jp && off==40u)) {
            --c.x; nz(&c,c.x); ++c.pc; n=2;
        } else if ((!jp && off==33u) || (jp && off==41u)) {
            c.pc+=(c.p&2u) ? 2u : (uint16_t)(jp ? -18 : -12);
            n=(c.p&2u) ? 2 : 4;
        } else return THERON_LOADED_ENTRY_INVALID;
    }
#undef S
#undef Z
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* The second foreground call tests the source marker at $00. */
static TheronV1LoadedEntryResult loaded_item_post11_marker(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jc[]={0xc2,0xb1,0x00,0xc9,0x81,0xd0,0x0d,0xc8,0xb1,0x00,
        0xc9,0x96,0xd0,0x06,0x8d,0xde,0x4f,0x20,0x8b,0x50,0x60};
    static const uint8_t uc[]={0xb2,0x00,0xc9,0x05,0xd0,0x06,0x8d,0xde,0x4f,
        0x20,0x7e,0x50,0x60};
    static const uint8_t ji[]={0x18,0xa5,0x00,0x69,0x02,0x85,0x00,0x90,0x02,0xe6,0x01,0x60};
    static const uint8_t ui[]={0xe6,0x00,0xd0,0x02,0xe6,0x01,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[3]!=0x68)
        return THERON_LOADED_ENTRY_INVALID;
    uint16_t call=jp ? 0x5969 : 0x58ef, base=jp ? 0x5989 : 0x590f;
    uint16_t inc=jp ? 0x508b : 0x507e;
    uint8_t callcode[]={0x20,(uint8_t)base,(uint8_t)(base>>8)};
    bool inside=cpu->pc>=inc && cpu->pc<=inc+(jp ? 11u : 6u);
    bool entry=cpu->pc==call;
    unsigned depth=entry ? 0u : inside ? 4u : 2u;
    if ((!entry && !dir_frame(b,cpu->sp,inside ? 2u : 0u,(uint16_t)(call+2u))) ||
        (inside && !dir_frame(b,cpu->sp,0,(uint16_t)(base+(jp ? 19u : 11u)))) ||
        !loaded_item_post11_frame(b,cpu->sp,depth,jp) ||
        !loaded_cd_code_matches(b,call,callcode,sizeof callcode) ||
        !loaded_cd_code_matches(b,base,jp ? jc : uc,jp ? sizeof jc : sizeof uc) ||
        !loaded_cd_code_matches(b,inc,jp ? ji : ui,jp ? sizeof ji : sizeof ui))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    unsigned n;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    if (entry) {
        uint16_t ret=(uint16_t)(call+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=base; n=7;
    } else if (inside) {
        unsigned k=(uint16_t)(c.pc-inc);
        if (jp && k==0) { c.p&=(uint8_t)~1u; ++c.pc; n=2; }
        else if (jp && k==1) { G(R(0x2000,&c.a)); nz(&c,c.a); c.pc+=2; n=4; }
        else if (jp && k==3) { adc(&c,2); c.pc+=2; n=2; }
        else if (jp && k==5) { G(W(0x2000,c.a)); c.pc+=2; n=4; }
        else if (k==(jp ? 7u : 2u)) {
            bool take=jp ? !(c.p&1u) : !(c.p&2u);
            c.pc+=take ? 4u : 2u; n=take ? 4 : 2;
        } else if ((!jp && (k==0 || k==4)) || (jp && k==9)) {
            uint16_t a=(uint16_t)(0x2000u+(jp ? 1u : k==0 ? 0u : 1u));
            G(R(a,&v)); ++v; G(W(a,v)); nz(&c,v); c.pc+=2; n=6;
        } else if (k==(jp ? 11u : 6u)) {
            G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        } else return THERON_LOADED_ENTRY_INVALID;
    } else {
        unsigned k=(uint16_t)(c.pc-base);
        if (jp && k==0) { c.y=0; ++c.pc; n=2; }
        else if (k==(jp ? 1u : 0u) || (jp && k==8)) {
            G(R(0x2000,&lo) && R(0x2001,&hi) &&
              R((uint16_t)((lo|((uint16_t)hi<<8))+(jp && k==8 ? c.y : 0)),&c.a));
            nz(&c,c.a); c.pc+=2; n=7;
        } else if (k==(jp ? 3u : 2u) || (jp && k==10)) {
            uint8_t a=c.a; compare(&c,jp ? (k==3 ? 0x81 : 0x96) : 5);
            c.a=a; c.pc+=2; n=2;
        } else if (k==(jp ? 5u : 4u) || (jp && k==12)) {
            c.pc+=(c.p&2u) ? 2u : (jp && k==5 ? 15u : 8u);
            n=(c.p&2u) ? 2 : 4;
        } else if (jp && k==7) { ++c.y; nz(&c,c.y); ++c.pc; n=2; }
        else if (k==(jp ? 14u : 6u)) { G(W(0x4fde,c.a)); c.pc+=3; n=5; }
        else if (k==(jp ? 17u : 9u)) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=inc; n=7;
        } else if (k==(jp ? 20u : 12u)) {
            G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        } else return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* The indexed pair and pointer setup follow the marker test. */
static TheronV1LoadedEntryResult loaded_item_post11_pair_call(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jc[]={0x20,0x29,0x55,0x20,0xfb,0x4f};
    static const uint8_t uc[]={0x20,0xaf,0x54,0x20,0xf5,0x4f};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68 || !loaded_item_post11_frame(b,cpu->sp,0,jp) ||
        !loaded_cd_code_matches(b,jp ? 0x596c : 0x58f2,jp ? jc : uc,sizeof jc))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint16_t base=jp ? 0x596c : 0x58f2;
    if (c.pc!=base && c.pc!=base+3u) return THERON_LOADED_ENTRY_INVALID;
    uint16_t ret=(uint16_t)(c.pc+2u);
    if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
        return THERON_LOADED_ENTRY_INVALID;
    c.pc=c.pc==base ? (jp ? 0x5529 : 0x54af) : (jp ? 0x4ffb : 0x4ff5);
    *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
}

/* Prepare the source pointer and work fields after the indexed pair.
 * The BSR and its pointer helper retain the foreground caller frame. */
static TheronV1LoadedEntryResult loaded_item_post11_prepare(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jc[]={0xad,0x89,0x4f,0x85,0x10,0xad,0x8a,0x4f,0x85,0x11,0xad,0x8b,0x4f,0x8d,0x93,0x4f,0xad,0x8c,0x4f,0x8d,0x94,0x4f,0xad,0x8d,0x4f,0x4a,0x85,0x04,0x8d,0x95,0x4f,0xad,0x96,0x4f,0x8d,0x97,0x4f,0x9c,0xf4,0x50,0x44,0xba};
    static const uint8_t uc[]={0xad,0x89,0x4f,0x85,0x10,0xad,0x8a,0x4f,0x85,0x11,0xad,0x8b,0x4f,0x8d,0x93,0x4f,0xad,0x8c,0x4f,0x8d,0x94,0x4f,0xad,0x8d,0x4f,0x85,0x04,0x8d,0x95,0x4f,0xad,0x96,0x4f,0x8d,0x97,0x4f,0x9c,0xc2,0x50,0x44,0xc1};
    static const uint8_t ptr_j[]={0xc2,0xb1,0x00,0x85,0xf9,0xc8,0xb1,0x00,0x85,0xf8,0x60};
    static const uint8_t ptr_u[]={0xb2,0x00,0x85,0xf8,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[3]!=0x68)
        return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x4ffb : 0x4ff5, call=jp ? 0x596f : 0x58f5;
    bool sub=cpu->pc>=0x4fdfu && cpu->pc<=(jp ? 0x4fe9u : 0x4fe3u);
    bool entry=cpu->pc==call;
    unsigned depth=sub ? 2u : 0u;
    if ((sub && !dir_frame(b,cpu->sp,0,jp ? 0x5024 : 0x501d)) ||
        (!entry && !dir_frame(b,cpu->sp,depth,(uint16_t)(call+2u))) ||
        !loaded_item_post11_frame(b,cpu->sp,entry ? 0u : depth+2u,jp) ||
        !loaded_cd_code_matches(b,base,jp ? jc : uc,jp ? sizeof jc : sizeof uc) ||
        !loaded_cd_code_matches(b,0x4fdf,jp ? ptr_j : ptr_u,jp ? sizeof ptr_j : sizeof ptr_u))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t lo,hi;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    if (sub) {
        unsigned k=(uint16_t)(c.pc-0x4fdfu);
        if (jp && k==0) { c.y=0; ++c.pc; n=2; }
        else if ((!jp && k==0) || (jp && (k==1 || k==6))) {
            G(R(0x2000,&lo) && R(0x2001,&hi) &&
              R((uint16_t)((lo|((uint16_t)hi<<8))+(jp ? c.y : 0u)),&c.a));
            nz(&c,c.a); c.pc+=2; n=7;
        } else if ((!jp && k==2) || (jp && (k==3 || k==8))) {
            G(W(jp && k==3 ? 0x20f9 : 0x20f8,c.a)); c.pc+=2; n=4;
        } else if (jp && k==5) { ++c.y; nz(&c,c.y); ++c.pc; n=2; }
        else if (k==(jp ? 10u : 4u)) {
            G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        } else return THERON_LOADED_ENTRY_INVALID;
    } else {
        unsigned k=(uint16_t)(c.pc-base), ls=jp ? 25u : 24u;
        if (c.pc==call) {
            uint16_t ret=(uint16_t)(call+2u);
            G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); c.pc=base; n=7;
        } else if (k==0 || k==5 || k==10 || k==16 || k==22 ||
                   k==(jp ? 31u : 30u)) {
            uint16_t a=k==0 ? 0x4f89 : k==5 ? 0x4f8a : k==10 ? 0x4f8b :
                k==16 ? 0x4f8c : k==22 ? 0x4f8d : 0x4f96;
            G(R(a,&c.a)); nz(&c,c.a); c.pc+=3; n=5;
        } else if (k==3 || k==8 || k==(jp ? 26u : 25u)) {
            G(W((uint16_t)(0x2000u|(k==3 ? 0x10u : k==8 ? 0x11u : 4u)),c.a));
            c.pc+=2; n=4;
        } else if (jp && k==ls) {
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2;
        } else if (k==13 || k==19 || k==(jp ? 28u : 27u) || k==(jp ? 34u : 33u)) {
            G(W(k==13 ? 0x4f93 : k==19 ? 0x4f94 :
                k==(jp ? 28u : 27u) ? 0x4f95 : 0x4f97,c.a)); c.pc+=3; n=5;
        } else if (k==(jp ? 37u : 36u)) {
            G(W(jp ? 0x50f4 : 0x50c2,0)); c.pc+=3; n=5;
        } else if (k==(jp ? 40u : 39u)) {
            uint16_t ret=(uint16_t)(c.pc+1u);
            G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=0x4fdf; n=8;
        } else return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* The mapped foreground call saves the stream pointer between its return
 * address and the stage frame. The saved pointer is live data. */
static bool loaded_foreground_service_outer(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off)
{
    return loaded_loop_mapping(b) && b->mpr[3]==0x68 &&
        dir_frame(b,sp,off,0x58cf) && dir_frame(b,sp,off+4u,0x56e0) &&
        dir_frame(b,sp,off+6u,0x3a79) && loaded_loop_outer(b,sp,off+8u,0x56af);
}
static bool loaded_foreground_service_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
    if (!c || !loaded_loop_mapping(b) || b->mpr[3]!=0x68) return false;
    if (c->pc==0x590a) return loaded_foreground_service_outer(b,c->sp,0);
    if (c->pc==0x54db || c->pc==0x54de || c->pc==0x54e0 || c->pc==0x54e2)
        return dir_frame(b,c->sp,0,0x590c) &&
            loaded_foreground_service_outer(b,c->sp,2);
    return false;
}
/* Execute the foreground JSR and its immediate branch/return. The BSR
 * target $54EF remains a separate service boundary. */
static TheronV1LoadedEntryResult loaded_foreground_service_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0x20,0xdb,0x54,0x80,0xdd};
    static const uint8_t service[]={0x20,0x6e,0x53,0xb0,0x02,0x44,0x0d,0x60};
    if (!cycles || !loaded_foreground_service_owns(b,cpu) || (cpu->p&0x28u) ||
        !loaded_cd_code_matches(b,0x590a,caller,sizeof caller) ||
        !loaded_cd_code_matches(b,0x54db,service,sizeof service))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (c.pc==0x590a || c.pc==0x54db || c.pc==0x54e0) {
        uint16_t ret=(uint16_t)(c.pc+(c.pc==0x54e0 ? 1u : 2u));
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=c.pc==0x590a ? 0x54db : c.pc==0x54db ? 0x536e : 0x54ef;
        n=ret==0x54e1 ? 8u : 7u;
    } else if (c.pc==0x54de) {
        bool carry=(c.p&1u)!=0;
        c.pc=carry ? 0x54e2 : 0x54e0; n=carry ? 4u : 2u;
    } else {
        uint8_t lo,hi;
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=0x0c || hi!=0x59)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Enter the nested source service used by the second item BSR. */
static TheronV1LoadedEntryResult loaded_item_service(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
         !((b->mpr[3]==0x81 && b->mpr[4]==0x84) ||
          (b->mpr[3]==0x68 && b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b)) || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    uint8_t v,lo,hi;
    v=cpu->pc==0x5555u ? 0x57 : 0x27;
    uint16_t base=v==0x57 ? 0x5555 : 0x54db, dest=v==0x57 ? 0x53e8 : 0x536e;
    uint16_t handler=v==0x57 ? 0x5915 : 0x589b, service=v==0x57 ? 0x594e : 0x58d4;
    CHECK(loaded_item_11_service_frame(b,cpu->sp,0,v==0x57) ||
        (dir_frame(b,cpu->sp,0,(uint16_t)(service+2u)) &&
         dir_frame(b,cpu->sp,2,(uint16_t)(handler+3u)) &&
         dir_frame(b,cpu->sp,6,v==0x57 ? 0x575a : 0x56e0) &&
         dir_frame(b,cpu->sp,10,0x8326) && dir_frame(b,cpu->sp,12,0x8023) &&
         dir_frame(b,cpu->sp,14,0x4013)));
    CHECK(theron_v1_scene_cold_bus_read(b,base,&lo) && lo==0x20 &&
        theron_v1_scene_cold_bus_read(b,(uint16_t)(base+1u),&lo) &&
        theron_v1_scene_cold_bus_read(b,(uint16_t)(base+2u),&hi) &&
        (uint16_t)(lo|((uint16_t)hi<<8))==dest);
    TheronV1ColdCpu c=*cpu;
    uint16_t ret=(uint16_t)(base+2u);
    CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
    c.pc=dest; *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
#undef CHECK
}
static bool loaded_item_graphics_frame(TheronV1SceneColdMappedBus *,uint8_t,unsigned,bool);
/* A selected record calls the item service with the list caller still live. */
static bool loaded_item_selected_service_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    return dir_frame(b,sp,depth,jp ? 0x5a6c : 0x59ea) &&
        dir_frame(b,sp,depth+2u,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,sp,depth+8u,jp ? 0x5729 : 0x56af);
}
static bool loaded_loop_term_frame(TheronV1SceneColdMappedBus *,uint8_t,unsigned,bool);
 /* $5A8C/$5A0A saves A below the graphics or wait call. */
static bool loaded_loop_term_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    return dir_frame(b,sp,depth,jp ? 0x5a8f : 0x5a0d) &&
        dir_frame(b,sp,depth+3u,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,sp,depth+9u,jp ? 0x5729 : 0x56af);
}
static bool loaded_loop_term_wait_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    return dir_frame(b,sp,depth,jp ? 0x5a92 : 0x5a10) &&
        dir_frame(b,sp,depth+3u,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,sp,depth+9u,jp ? 0x5729 : 0x56af);
}
/* The stage display wait calls the toggle from either branch. The two
 * saved registers separate its caller from the outer service. */
static bool loaded_stage_display_toggle_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    return (dir_frame(b,sp,depth,jp ? 0x5c9a : 0x5c18) ||
            dir_frame(b,sp,depth,jp ? 0x5c9f : 0x5c1d)) &&
        dir_frame(b,sp,depth+2u,jp ? 0x5d10 : 0x5c8e) &&
        dir_frame(b,sp,depth+4u,jp ? 0x51b8 : 0x5182) &&
        dir_frame(b,sp,depth+6u,jp ? 0x51db : 0x51a5) &&
        dir_frame(b,sp,depth+10u,jp ? 0x50c5 : 0x509f) &&
        dir_frame(b,sp,depth+12u,jp ? 0x5027 : 0x5020);
}
/* The display toggle owns the graphics call until its RTS. */
static bool loaded_stage_display_graphics_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    return dir_frame(b,sp,depth,jp ? 0x5cb5 : 0x5c33) &&
        loaded_stage_display_toggle_frame(b,sp,depth+2u,jp);
}
/* The list-field caller reaches the same service with an extra saved A. */
static bool loaded_item_list_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    if (loaded_stage_display_graphics_frame(b,sp,depth,jp)) return true;
    if (dir_frame(b,sp,depth,jp ? 0x5cb5 : 0x5c33) &&
        (loaded_item_selected_service_frame(b,sp,depth+2u,jp) ||
         loaded_loop_term_frame(b,sp,depth+2u,jp))) return true;
    /* The world-choice second service call keeps the saved pointer below it. */
    if (dir_frame(b,sp,depth,jp ? 0x5cb5 : 0x5c33) &&
        dir_frame(b,sp,depth+2u,jp ? 0x5b72 : 0x5af0) &&
        dir_frame(b,sp,depth+4u,jp ? 0x5b46 : 0x5ac4) &&
        dir_frame(b,sp,depth+8u,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,sp,depth+14u,jp ? 0x5729 : 0x56af)) return true;
    /* The world-choice output saves $1A/$1B below its caller frame. */
    if (dir_frame(b,sp,depth,jp ? 0x5cb5 : 0x5c33) &&
        dir_frame(b,sp,depth+2u,jp ? 0x5b5e : 0x5adc) &&
        dir_frame(b,sp,depth+4u,jp ? 0x5b46 : 0x5ac4) &&
        dir_frame(b,sp,depth+8u,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,sp,depth+14u,jp ? 0x5729 : 0x56af)) return true;
    if (dir_frame(b,sp,depth,jp ? 0x5cb5 : 0x5c33) &&
        (dir_frame(b,sp,depth+2u,jp ? 0x5c9a : 0x5c18) ||
         dir_frame(b,sp,depth+2u,jp ? 0x5c9f : 0x5c1d)) &&
        dir_frame(b,sp,depth+4u,jp ? 0x5d10 : 0x5c8e) &&
        dir_frame(b,sp,depth+6u,jp ? 0x59e5 : 0x5963) &&
        dir_frame(b,sp,depth+8u,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,sp,depth+14u,jp ? 0x5729 : 0x56af)) return true;
    return dir_frame(b,sp,depth,jp ? 0x5cb5 : 0x5c33) &&
        dir_frame(b,sp,depth+2u,jp ? 0x5c56 : 0x5bd4) &&
        dir_frame(b,sp,depth+5u,jp ? 0x59e2 : 0x5960) &&
        dir_frame(b,sp,depth+7u,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,sp,depth+13u,jp ? 0x5729 : 0x56af);
}
/* The world-choice caller keeps two saved pointer bytes between frames. */
static bool loaded_loop_world_choice_parent(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned depth,bool jp)
{
    return (dir_frame(b,sp,depth,jp ? 0x5b5e : 0x5adc) ||
            dir_frame(b,sp,depth,jp ? 0x5b72 : 0x5af0)) &&
        dir_frame(b,sp,depth+2u,jp ? 0x5b46 : 0x5ac4) &&
        dir_frame(b,sp,depth+6u,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,sp,depth+12u,jp ? 0x5729 : 0x56af);
}
static TheronV1LoadedEntryResult loaded_loop_list_service_call(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5cae : 0x5c2c, target=jp ? 0x53e8 : 0x536e;
    uint16_t field=jp ? 0x5ca6 : 0x5c24;
    uint8_t code[]={0xa9,0xef,0x8d,(uint8_t)field,(uint8_t)(field>>8),
        0x20,(uint8_t)target,(uint8_t)(target>>8)};
    bool normal=cpu && dir_frame(b,cpu->sp,0,jp ? 0x5c56 : 0x5bd4) &&
        dir_frame(b,cpu->sp,3,jp ? 0x59e2 : 0x5960) &&
        dir_frame(b,cpu->sp,5,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,cpu->sp,11,jp ? 0x5729 : 0x56af);
    bool toggle=cpu && dir_frame(b,cpu->sp,0,jp ? 0x5c9f : 0x5c1d) &&
        dir_frame(b,cpu->sp,2,jp ? 0x5d10 : 0x5c8e) &&
        dir_frame(b,cpu->sp,4,jp ? 0x59e5 : 0x5963) &&
        dir_frame(b,cpu->sp,6,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,cpu->sp,12,jp ? 0x5729 : 0x56af);
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !(normal || toggle || (cpu && (loaded_loop_world_choice_parent(b,cpu->sp,0,jp) ||
        loaded_item_selected_service_frame(b,cpu->sp,0,jp) ||
        (dir_frame(b,cpu->sp,0,jp ? 0x5b72 : 0x5af0) &&
         dir_frame(b,cpu->sp,2,jp ? 0x5b46 : 0x5ac4) &&
         dir_frame(b,cpu->sp,6,jp ? 0x578a : 0x5710) &&
         loaded_loop_outer(b,cpu->sp,12,jp ? 0x5729 : 0x56af))))) || !loaded_cd_code_matches(b,base,code,sizeof code))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: c.a=0xef; nz(&c,c.a); c.pc+=2; n=2; break;
    case 2: G(theron_v1_scene_cold_bus_write(b,field,c.a)); c.pc+=3; n=5; break;
    case 5: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=target; n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* The graphics service saves its mode above the list caller. */
static bool loaded_item_graphics_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    if (dir_frame(b,sp,depth,jp ? 0x5ce5 : 0x5c63) &&
        dir_frame(b,sp,depth+3u,jp ? 0x5cd4 : 0x5c52) &&
        loaded_loop_term_frame(b,sp,depth+7u,jp)) return true;
    /* The world-choice graphics call retains a saved mode byte. */
    if (dir_frame(b,sp,depth,jp ? 0x5ce5 : 0x5c63) &&
        loaded_loop_world_choice_parent(b,sp,depth+3u,jp)) return true;
    if (dir_frame(b,sp,depth,jp ? 0x5ce5 : 0x5c63) &&
        loaded_item_selected_service_frame(b,sp,depth+3u,jp)) return true;
    if (dir_frame(b,sp,depth,jp ? 0x5ce5 : 0x5c63) &&
        (dir_frame(b,sp,depth+3u,jp ? 0x5c9a : 0x5c18) ||
         dir_frame(b,sp,depth+3u,jp ? 0x5c9f : 0x5c1d)) &&
        dir_frame(b,sp,depth+5u,jp ? 0x5d10 : 0x5c8e) &&
        dir_frame(b,sp,depth+7u,jp ? 0x59e5 : 0x5963) &&
        dir_frame(b,sp,depth+9u,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,sp,depth+15u,jp ? 0x5729 : 0x56af)) return true;
    return dir_frame(b,sp,depth,jp ? 0x5ce5 : 0x5c63) &&
        dir_frame(b,sp,depth+3u,jp ? 0x5c56 : 0x5bd4) &&
        dir_frame(b,sp,depth+6u,jp ? 0x59e2 : 0x5960) &&
        dir_frame(b,sp,depth+8u,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,sp,depth+14u,jp ? 0x5729 : 0x56af);
}
/* The row callback retains its saved registers above the graphics caller. */
static bool loaded_item_graphics_row_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    return dir_frame(b,sp,depth,jp ? 0x550a : 0x5490) &&
        dir_frame(b,sp,depth+2u,jp ? 0x54f5 : 0x547b) &&
        loaded_item_graphics_frame(b,sp,depth+6u,jp);
}
/* The byte-stream caller retains X and Y above the list frame. */
static bool loaded_item_stream_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    if (dir_frame(b,sp,depth,jp ? 0x5d0c : 0x5c8a) &&
        dir_frame(b,sp,depth+2u,jp ? 0x5cd4 : 0x5c52) &&
        loaded_loop_world_choice_parent(b,sp,depth+6u,jp)) return true;
    if (dir_frame(b,sp,depth,jp ? 0x5d0c : 0x5c8a) &&
        dir_frame(b,sp,depth+2u,jp ? 0x5cd4 : 0x5c52) &&
        loaded_item_selected_service_frame(b,sp,depth+6u,jp)) return true;
    if (dir_frame(b,sp,depth,jp ? 0x5d0c : 0x5c8a) &&
        dir_frame(b,sp,depth+2u,jp ? 0x5cd4 : 0x5c52) &&
        (dir_frame(b,sp,depth+6u,jp ? 0x5c9a : 0x5c18) ||
         dir_frame(b,sp,depth+6u,jp ? 0x5c9f : 0x5c1d)) &&
        dir_frame(b,sp,depth+8u,jp ? 0x5d10 : 0x5c8e) &&
        dir_frame(b,sp,depth+10u,jp ? 0x59e5 : 0x5963) &&
        dir_frame(b,sp,depth+12u,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,sp,depth+18u,jp ? 0x5729 : 0x56af)) return true;
    return dir_frame(b,sp,depth,jp ? 0x5d0c : 0x5c8a) &&
        dir_frame(b,sp,depth+2u,jp ? 0x5cd4 : 0x5c52) &&
        dir_frame(b,sp,depth+6u,jp ? 0x5c56 : 0x5bd4) &&
        dir_frame(b,sp,depth+9u,jp ? 0x59e2 : 0x5960) &&
        dir_frame(b,sp,depth+11u,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,sp,depth+17u,jp ? 0x5729 : 0x56af);
}
/* The nested service inserts a word into the live table and saves X. */
static TheronV1LoadedEntryResult loaded_item_service_prefix(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0xb8,0x4f,0x0a,0xaa,0xad,0xd5,0x4f,
        0x9d,0xb9,0x4f,0xe8,0xad,0xd6,0x4f,0x9d,0xb9,0x4f,
        0xee,0xb8,0x4f,0xda,0x64,0x0e,0x64,0x0f,0xae,0x8e,0x4f};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v;
    bool regional=b->mpr[3]==0x68;
    bool jp=cpu->pc>=0x53e8u && cpu->pc<=0x5404u;
    if(!regional) {
        CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27));
        jp=v==0x57;
    }
    uint16_t base=jp ? 0x53e8 : 0x536e;
    unsigned off=(uint16_t)(cpu->pc-base),depth=off>=22u ? 1u : 0u;
    bool list=regional && loaded_item_list_frame(b,cpu->sp,depth,jp);
    if (!list) CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x5557 : 0x54dd));
    if(regional && loaded_item_11_service_frame(b,cpu->sp,depth+2u,jp)) {
        /* Selector 11 retains its own BSR and IRQ caller. */
    } else if(list) {
        /* The alternate caller chain was checked above. */
    } else if(regional) {
        CHECK(dir_frame(b,cpu->sp,depth+2u,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,depth+6u,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,depth+12u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+16u,jp ? 0x5729 : 0x56af));
    } else {
        CHECK(dir_frame(b,cpu->sp,depth+2u,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,depth+4u,jp ? 0x5918 : 0x589e) &&
            dir_frame(b,cpu->sp,depth+8u,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,cpu->sp,depth+12u,0x8326) &&
            dir_frame(b,cpu->sp,depth+14u,0x8023) && dir_frame(b,cpu->sp,depth+16u,0x4013));
    }
    for (unsigned j=0;j<sizeof code;j++) CHECK(READ((uint16_t)(base+j),&v) && v==code[j]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: case 5: case 12:
        CHECK(READ(off==0 ? 0x4fb8 : off==5 ? 0x4fd5 : 0x4fd6,&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 3: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 4: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 8: case 15:
        CHECK(WRITE((uint16_t)(0x4fb9u+c.x),c.a)); c.pc+=3; n=5; break;
    case 11: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 18: CHECK(READ(0x4fb8,&v)); ++v; CHECK(WRITE(0x4fb8,v)); nz(&c,v); c.pc+=3; n=7; break;
    case 21: CHECK(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 22: case 24: CHECK(WRITE(off==22 ? 0x200e : 0x200f,0)); c.pc+=2; n=4; break;
    case 26: CHECK(READ(0x4f8e,&c.x)); nz(&c,c.x); c.pc+=3; n=5; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Accumulate the live per-item value using the source's byte loop. */
static TheronV1LoadedEntryResult loaded_item_service_loop(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x18,0xa5,0x0e,0x6d,0x8d,0x4f,0x85,0x0e,
        0x90,0x02,0xe6,0x0f,0xca,0xd0,0xf1,0x06,0x0e,0x26,0x0f,0xfa};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v;
    bool regional=b->mpr[3]==0x68;
    bool jp=cpu->pc>=0x5405u && cpu->pc<=0x5418u;
    if(!regional) {
        CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27));
        jp=v==0x57;
    }
    uint16_t base=jp ? 0x5405 : 0x538b;
    bool list=regional && loaded_item_list_frame(b,cpu->sp,1,jp);
    if (!list) CHECK(dir_frame(b,cpu->sp,1,jp ? 0x5557 : 0x54dd));
    if(regional && loaded_item_11_service_frame(b,cpu->sp,3,jp)) {
        /* Selector 11 retains its own BSR and IRQ caller. */
    } else if(list) {
        /* The alternate caller chain was checked above. */
    } else if(regional) {
        CHECK(dir_frame(b,cpu->sp,3,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,7,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,13,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,17,jp ? 0x5729 : 0x56af));
    } else {
        CHECK(dir_frame(b,cpu->sp,3,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,5,jp ? 0x5918 : 0x589e) &&
            dir_frame(b,cpu->sp,9,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,cpu->sp,13,0x8326) && dir_frame(b,cpu->sp,15,0x8023) &&
            dir_frame(b,cpu->sp,17,0x4013));
    }
    for (unsigned j=0;j<sizeof code;j++) CHECK(READ((uint16_t)(base+j),&v) && v==code[j]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 1: CHECK(READ(0x200e,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 3: CHECK(READ(0x4f8d,&v)); adc(&c,v); c.pc+=3; n=5; break;
    case 6: CHECK(WRITE(0x200e,c.a)); c.pc+=2; n=4; break;
    case 8: c.pc=(uint16_t)(base+((c.p&1u) ? 10u : 12u)); n=(c.p&1u) ? 2 : 4; break;
    case 10: CHECK(READ(0x200f,&v)); ++v; CHECK(WRITE(0x200f,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 12: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 13: c.pc=(uint16_t)(base+((c.p&2u) ? 15u : 0u)); n=(c.p&2u) ? 2 : 4; break;
    case 15: case 17: {
        uint16_t a=(uint16_t)(0x200eu+(c.pc-base==17u));
        CHECK(READ(a,&v));
        uint8_t carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(v>>7));
        v=(uint8_t)((v<<1)|(c.pc-base==17u ? carry : 0u));
        CHECK(WRITE(a,v)); nz(&c,v); c.pc+=2; n=6; break;
    }
    case 19: CHECK(dir_pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Add the live table base and enforce the source's range checks. */
static TheronV1LoadedEntryResult loaded_item_service_range(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x18,0xa5,0x0e,0x6d,0xd5,0x4f,0x85,0x0e,
        0xa5,0x0f,0x6d,0xd6,0x4f,0x85,0x0f,0xa5,0x0f,0xc9,0xdf,0x90,
        0x06,0xd0,0x04,0xa5,0x0e,0xc9,0xf0,0x90,0x08,0x9e,0xb9,0x4f,
        0xca,0x9e,0xb9,0x4f,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v;
    bool regional=b->mpr[3]==0x68;
    bool jp=cpu->pc>=0x5419u && cpu->pc<=0x543du;
    if(!regional) {
        CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27));
        jp=v==0x57;
    }
    uint16_t base=jp ? 0x5419 : 0x539f;
    bool list=regional && loaded_item_list_frame(b,cpu->sp,0,jp);
    if (!list) CHECK(dir_frame(b,cpu->sp,0,jp ? 0x5557 : 0x54dd));
    if(regional && loaded_item_11_service_frame(b,cpu->sp,2,jp)) {
        /* Selector 11 retains its own BSR and IRQ caller. */
    } else if(list) {
        /* The alternate caller chain was checked above. */
    } else if(regional) {
        CHECK(dir_frame(b,cpu->sp,2,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,6,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,12,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,16,jp ? 0x5729 : 0x56af));
    } else {
        CHECK(dir_frame(b,cpu->sp,2,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,4,jp ? 0x5918 : 0x589e) &&
            dir_frame(b,cpu->sp,8,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,cpu->sp,12,0x8326) && dir_frame(b,cpu->sp,14,0x8023) &&
            dir_frame(b,cpu->sp,16,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 1: case 8: case 15: case 23:
        CHECK(READ((c.pc-base==8u || c.pc-base==15u) ? 0x200f : 0x200e,&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 3: case 10:
        CHECK(READ(c.pc==base+3u ? 0x4fd5 : 0x4fd6,&v));
        adc(&c,v); c.pc+=3; n=5; break;
    case 6: case 13:
        CHECK(WRITE(c.pc==base+6u ? 0x200e : 0x200f,c.a)); c.pc+=2; n=4; break;
    case 17: case 25:
        compare(&c,c.pc==base+17u ? 0xdf : 0xf0); c.pc+=2; n=2; break;
    case 19: case 27: {
        bool take=!(c.p&1u);
        c.pc=(uint16_t)(base+(take ? (c.pc==base+19u ? 27u : 37u) : (c.pc==base+19u ? 21u : 29u)));
        n=take ? 4 : 2; break;
    }
    case 21: c.pc=(uint16_t)(base+((c.p&2u) ? 23u : 27u)); n=(c.p&2u) ? 2 : 4; break;
    case 29: case 33:
        CHECK(WRITE((uint16_t)(0x4fb9u+c.x),0)); c.pc+=3; n=5; break;
    case 32: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 36: {
        uint8_t lo,hi;
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Scale the source field and add its live base through the nested JSR. */
static TheronV1LoadedEntryResult loaded_item_scale(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x64,0x0e,0xad,0x8c,0x4f,0x4a,0x66,0x0e,
        0x4a,0x66,0x0e,0x85,0x0f,0x18,0xa5,0x0e,0x6d,0x8b,0x4f,0x85,0x0e,
        0x90,0x02,0xe6,0x0f,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=false, nested=false;
    uint16_t base=0,caller=0;
    if(regional) {
        jp=cpu->pc==0x543eu || (cpu->pc>=0x5237u && cpu->pc<=0x5250u);
        base=jp ? 0x5237 : 0x51f9; caller=jp ? 0x543e : 0x53c4;
        nested=cpu->pc!=caller;
        unsigned depth=nested ? 2u : 0u;
        bool alternate=nested && dir_frame(b,cpu->sp,0,jp ? 0x52c8 : 0x526f);
        bool list=(!nested || dir_frame(b,cpu->sp,0,(uint16_t)(caller+2u))) &&
            loaded_item_list_frame(b,cpu->sp,depth,jp);
        bool stage=(!nested || dir_frame(b,cpu->sp,0,(uint16_t)(caller+2u))) &&
            loaded_stage_display_graphics_frame(b,cpu->sp,depth,jp);
        if (stage) {
            /* The stage toggle retains its graphics and wait frames. */
        } else if (loaded_item_11_service_frame(b,cpu->sp,depth+2u,jp)) {
            CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x5557 : 0x54dd));
        } else if (list) {
            /* The list caller and its saved A have been checked. */
        } else if (alternate && dir_frame(b,cpu->sp,2,jp ? 0x5284 : 0x5246)) {
            CHECK(dir_frame(b,cpu->sp,4,jp ? 0x5103 : 0x50d1) &&
                dir_frame(b,cpu->sp,10,jp ? 0x505c : 0x5052) &&
                loaded_loop_record_parent(b,cpu->sp,12,jp));
        } else if (alternate && dir_frame(b,cpu->sp,2,jp ? 0x55ac : 0x5532) &&
            dir_frame(b,cpu->sp,4,jp ? 0x559a : 0x5520) &&
            dir_frame(b,cpu->sp,6,jp ? 0x555b : 0x54e1) &&
            loaded_item_11_service_frame(b,cpu->sp,8u,jp)) {
            /* The selector's row service called the scale helper. */
        } else if (alternate) {
            CHECK(dir_frame(b,cpu->sp,2,jp ? 0x55ac : 0x5532) &&
                dir_frame(b,cpu->sp,4,jp ? 0x559a : 0x5520) &&
                dir_frame(b,cpu->sp,6,jp ? 0x555b : 0x54e1) &&
                dir_frame(b,cpu->sp,8,jp ? 0x58f1 : 0x5877) &&
                dir_frame(b,cpu->sp,12,jp ? 0x585d : 0x57e3) &&
                dir_frame(b,cpu->sp,18,jp ? 0x575a : 0x56e0) &&
                loaded_loop_outer(b,cpu->sp,22,jp ? 0x5729 : 0x56af));
        } else {
        CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x5557 : 0x54dd) &&
            dir_frame(b,cpu->sp,depth+2u,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,depth+6u,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,depth+12u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+16u,jp ? 0x5729 : 0x56af));
        }
        if(nested) CHECK(stage || list || alternate || dir_frame(b,cpu->sp,0,(uint16_t)(caller+2u)));
        else CHECK(READ(caller,&lo) && lo==0x20 && READ((uint16_t)(caller+1u),&lo) &&
            READ((uint16_t)(caller+2u),&hi) && (uint16_t)(lo|((uint16_t)hi<<8))==base);
        CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
        TheronV1ColdCpu c=*cpu;
        if(!nested) {
            uint16_t ret=(uint16_t)(caller+2u);
            CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=base; *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
        }
    } else {
    CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27));
    base=v==0x57 ? 0x5237 : 0x51f9; caller=v==0x57 ? 0x543e : 0x53c4;
    jp=v==0x57;
    uint16_t service=jp ? 0x52c6 : 0x526d;
    bool alternate=dir_frame(b,cpu->sp,0,(uint16_t)(service+2u));
    nested=cpu->pc!=caller;
    if (alternate) {
        CHECK(nested && dir_frame(b,cpu->sp,2,jp ? 0x55ac : 0x5532) &&
            dir_frame(b,cpu->sp,4,jp ? 0x559a : 0x5520) &&
            dir_frame(b,cpu->sp,6,jp ? 0x555b : 0x54e1) &&
            dir_frame(b,cpu->sp,8,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,10,jp ? 0x5918 : 0x589e));
    } else {
        if (nested) CHECK(dir_frame(b,cpu->sp,0,(uint16_t)(caller+2u)));
        unsigned depth=nested ? 2u : 0u;
        CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x5557 : 0x54dd) &&
            dir_frame(b,cpu->sp,depth+2u,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,depth+4u,jp ? 0x5918 : 0x589e) &&
            dir_frame(b,cpu->sp,depth+8u,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,cpu->sp,depth+12u,0x8326) &&
            dir_frame(b,cpu->sp,depth+14u,0x8023) &&
            dir_frame(b,cpu->sp,depth+16u,0x4013));
        CHECK(READ(caller,&lo) && lo==0x20 && READ((uint16_t)(caller+1u),&lo) &&
            READ((uint16_t)(caller+2u),&hi) && (uint16_t)(lo|((uint16_t)hi<<8))==base);
    }
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (!nested) {
        uint16_t ret=(uint16_t)(caller+2u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=base; n=7;
    } else switch ((uint16_t)(c.pc-base)) {
    case 0: CHECK(WRITE(0x200e,0)); c.pc+=2; n=4; break;
    case 2: CHECK(READ(0x4f8c,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 5: case 8:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 6: case 9:
        CHECK(READ(0x200e,&v));
        lo=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(v&1u)); v=(uint8_t)((v>>1)|(lo<<7));
        CHECK(WRITE(0x200e,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 11: CHECK(WRITE(0x200f,c.a)); c.pc+=2; n=4; break;
    case 13: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 14: CHECK(READ(0x200e,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 16: CHECK(READ(0x4f8b,&v)); adc(&c,v); c.pc+=3; n=5; break;
    case 19: CHECK(WRITE(0x200e,c.a)); c.pc+=2; n=4; break;
    case 21: c.pc=(uint16_t)(base+((c.p&1u) ? 23u : 25u)); n=(c.p&1u) ? 2 : 4; break;
    case 23: CHECK(READ(0x200f,&v)); ++v; CHECK(WRITE(0x200f,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 25:
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Copy the live item bytes to its destination before the next BSR. */
static TheronV1LoadedEntryResult loaded_item_transfer(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0xd5,0x4f,0x85,0x04,0xad,0xd6,0x4f,0x85,0x05,
        0xa2,0x04,0xc2,0xb9,0x8b,0x4f,0x91,0x04,0xc8,0xca,0xd0,0xf7,
        0xa5,0x0e,0x91,0x04,0xc8,0xa5,0x0f,0x91,0x04,0x44,0x45};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x5441u && cpu->pc<=0x5461u;
    if(!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x5441 : 0x53c7;
    bool list=regional && loaded_item_list_frame(b,cpu->sp,0,jp);
    if (!list) CHECK(dir_frame(b,cpu->sp,0,jp ? 0x5557 : 0x54dd));
    if(regional && loaded_item_11_service_frame(b,cpu->sp,2,jp)) {
        /* Selector 11 retains its own BSR and IRQ caller. */
    } else if(list) {
        /* The alternate caller chain was checked above. */
    } else if(regional) {
        CHECK(dir_frame(b,cpu->sp,2,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,6,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,12,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,16,jp ? 0x5729 : 0x56af));
    } else {
        CHECK(dir_frame(b,cpu->sp,2,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,4,jp ? 0x5918 : 0x589e) &&
            dir_frame(b,cpu->sp,8,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,cpu->sp,12,0x8326) && dir_frame(b,cpu->sp,14,0x8023) &&
            dir_frame(b,cpu->sp,16,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: case 5: CHECK(READ(c.pc==base ? 0x4fd5 : 0x4fd6,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 3: case 8: CHECK(WRITE(c.pc==base+3u ? 0x2004 : 0x2005,c.a)); c.pc+=2; n=4; break;
    case 10: c.x=4; nz(&c,c.x); c.pc+=2; n=2; break;
    case 12: c.y=0; ++c.pc; n=2; break;
    case 13:
        CHECK(READ((uint16_t)(0x4f8bu+c.y),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 22: case 27:
        CHECK(READ(c.pc==base+22u ? 0x200e : 0x200f,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 16: case 24: case 29:
        CHECK(READ(0x2004,&lo) && READ(0x2005,&hi) &&
            WRITE((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a));
        c.pc+=2; n=7; break;
    case 18: case 26: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 19: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 20: c.pc=(uint16_t)(base+((c.p&2u) ? 22u : 13u)); n=(c.p&2u) ? 2 : 4; break;
    case 31: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+33u+0x45u); n=8; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Advance the destination by the six bytes just copied. */
static TheronV1LoadedEntryResult loaded_item_advance(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x18,0xa5,0x04,0x69,0x06,0x85,0x04,0x90,0x02,0xe6,0x05,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x54a7u && cpu->pc<=0x54b2u;
    if(!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x54a7 : 0x542d;
    bool resumed=regional && dir_frame(b,cpu->sp,0,jp ? 0x54ee : 0x5474) &&
        dir_frame(b,cpu->sp,2,jp ? 0x5567 : 0x54ed) &&
        dir_frame(b,cpu->sp,4,jp ? 0x590d : 0x5893) &&
        dir_frame(b,cpu->sp,8,jp ? 0x579c : 0x5722) &&
        loaded_loop_outer(b,cpu->sp,13,jp ? 0x5729 : 0x56af);
    bool graphics=regional && dir_frame(b,cpu->sp,0,jp ? 0x54ee : 0x5474) &&
        (resumed || loaded_item_graphics_frame(b,cpu->sp,2,jp));
    if (!graphics) CHECK(dir_frame(b,cpu->sp,0,jp ? 0x5461 : 0x53e7));
    bool list=regional && loaded_item_list_frame(b,cpu->sp,2,jp);
    if (!list && !graphics) CHECK(dir_frame(b,cpu->sp,2,jp ? 0x5557 : 0x54dd));
    if(regional && loaded_item_11_service_frame(b,cpu->sp,4,jp)) {
        /* The transfer retains the selector-11 service caller. */
    } else if(list || graphics) {
        /* The alternate caller chain was checked above. */
    } else if(regional) {
        CHECK(dir_frame(b,cpu->sp,4,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,8,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,14,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,18,jp ? 0x5729 : 0x56af));
    } else {
        CHECK(dir_frame(b,cpu->sp,4,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,6,jp ? 0x5918 : 0x589e) &&
            dir_frame(b,cpu->sp,10,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,cpu->sp,14,0x8326) && dir_frame(b,cpu->sp,16,0x8023) &&
            dir_frame(b,cpu->sp,18,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 1: CHECK(READ(0x2004,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 3: adc(&c,6); c.pc+=2; n=2; break;
    case 5: CHECK(WRITE(0x2004,c.a)); c.pc+=2; n=4; break;
    case 7: c.pc=(uint16_t)(base+((c.p&1u) ? 9u : 11u)); n=(c.p&1u) ? 2 : 4; break;
    case 9: CHECK(READ(0x2005,&v)); ++v; CHECK(WRITE(0x2005,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 11:
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Save the live loop registers and enter its first source iteration. */
static TheronV1LoadedEntryResult loaded_item_repeat(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xac,0x8e,0x4f,0xae,0x8d,0x4f,0x5a,0xda,
        0x44,0x11,0xfa,0x7a,0x88,0xd0,0xf7,0xa5};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    uint8_t v;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x5462u && cpu->pc<=0x5470u;
    if(!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x5462 : 0x53e8;
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned depth=(off==8u || off==10u) ? 2u : (off==7u || off==11u) ? 1u : 0u;
    bool list=regional && loaded_item_list_frame(b,cpu->sp,depth,jp);
    if (!list) CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x5557 : 0x54dd));
    if(regional && loaded_item_11_service_frame(b,cpu->sp,depth+2u,jp)) {
        /* Selector 11 retains its own BSR and IRQ caller. */
    } else if(list) {
        /* The alternate caller chain was checked above. */
    } else if(regional) {
        CHECK(dir_frame(b,cpu->sp,depth+2u,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,depth+6u,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,depth+12u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+16u,jp ? 0x5729 : 0x56af));
    } else {
        CHECK(dir_frame(b,cpu->sp,depth+2u,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,depth+4u,jp ? 0x5918 : 0x589e) &&
            dir_frame(b,cpu->sp,depth+8u,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,cpu->sp,depth+12u,0x8326) && dir_frame(b,cpu->sp,depth+14u,0x8023) &&
            dir_frame(b,cpu->sp,depth+16u,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: CHECK(READ(0x4f8e,&c.y)); nz(&c,c.y); c.pc+=3; n=5; break;
    case 3: CHECK(READ(0x4f8d,&c.x)); nz(&c,c.x); c.pc+=3; n=5; break;
    case 6: CHECK(push(b,&c,c.y)); ++c.pc; n=3; break;
    case 7: CHECK(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 8: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+10u+0x11u); n=8; break;
    }
    case 10: CHECK(dir_pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
    case 11: CHECK(dir_pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
    case 12: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 13: c.pc=(uint16_t)(base+((c.p&2u) ? 15u : 6u)); n=(c.p&2u) ? 2 : 4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Prepare the source iteration and enter its VDC address service. */
static TheronV1LoadedEntryResult loaded_item_iteration(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xda,0xc2,0xc6,0x5a,0x44,0x15};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    uint8_t v;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x547du && cpu->pc<=0x5482u;
    if(!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x547d : 0x5403;
    unsigned off=(uint16_t)(cpu->pc-base),depth=off ? 1u : 0u;
    CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x546b : 0x53f1));
    bool list=regional && loaded_item_list_frame(b,cpu->sp,depth+4u,jp);
    if (!list) CHECK(dir_frame(b,cpu->sp,depth+4u,jp ? 0x5557 : 0x54dd));
    if(regional && loaded_item_11_service_frame(b,cpu->sp,depth+6u,jp)) {
        /* Selector 11 retains its own BSR and IRQ caller. */
    } else if(list) {
        /* The alternate caller chain was checked above. */
    } else if(regional) {
        CHECK(dir_frame(b,cpu->sp,depth+6u,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,depth+10u,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,depth+16u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+20u,jp ? 0x5729 : 0x56af));
    } else {
        CHECK(dir_frame(b,cpu->sp,depth+6u,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,depth+8u,jp ? 0x5918 : 0x589e) &&
            dir_frame(b,cpu->sp,depth+12u,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,cpu->sp,depth+16u,0x8326) &&
            dir_frame(b,cpu->sp,depth+18u,0x8023) && dir_frame(b,cpu->sp,depth+20u,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: CHECK(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 1: c.y=0; ++c.pc; n=2; break;
    case 2:
        CHECK(READ(0x205a,&v)); --v;
        CHECK(theron_v1_scene_cold_bus_write(b,0x205a,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 4: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+6u+0x15u); n=8; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Set the live VDC write address before the source's VWR loop. */
static TheronV1LoadedEntryResult loaded_item_vdc_address(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x03,0x01,0xa5,0x0e,0x8d,0x02,0x00,0xa5,0x0f,
        0x8d,0x03,0x00,0x03,0x02,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x5498u && cpu->pc<=0x54a6u;
    if(!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x5498 : 0x541e;
    CHECK(dir_frame(b,cpu->sp,0,jp ? 0x5482 : 0x5408) &&
        dir_frame(b,cpu->sp,3,jp ? 0x546b : 0x53f1));
    bool list=regional && loaded_item_list_frame(b,cpu->sp,7,jp);
    if (!list) CHECK(dir_frame(b,cpu->sp,7,jp ? 0x5557 : 0x54dd));
    if(regional && loaded_item_11_service_frame(b,cpu->sp,9,jp)) {
        /* Selector 11 retains its own BSR and IRQ caller. */
    } else if(list) {
        /* The alternate caller chain was checked above. */
    } else if(regional) {
        CHECK(dir_frame(b,cpu->sp,9,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,13,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,19,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,23,jp ? 0x5729 : 0x56af));
    } else {
        CHECK(dir_frame(b,cpu->sp,9,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,11,jp ? 0x5918 : 0x589e) &&
            dir_frame(b,cpu->sp,15,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,cpu->sp,19,0x8326) && dir_frame(b,cpu->sp,21,0x8023) &&
            dir_frame(b,cpu->sp,23,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: case 12: CHECK(WRITE(0,code[c.pc-base+1u])); c.pc+=2; n=4; break;
    case 2: case 7:
        CHECK(READ(c.pc==base+2u ? 0x200e : 0x200f,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 4: case 9:
        CHECK(WRITE(c.pc==base+4u ? 2 : 3,c.a)); c.pc+=3; n=6; break;
    case 14:
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Read the live VDC word stream into the source destination. */
static TheronV1LoadedEntryResult loaded_item_vrr(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,2,0,0x91,4,0xc8,0xad,3,0,0x91,4,0xc8,
        0xca,0xd0,0xf1,0x64,0x5a,0x68,0x44,0x75};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x5483u && cpu->pc<=0x5495u;
    if(!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x5483 : 0x5409;
    unsigned off=(uint16_t)(cpu->pc-base),depth=off<18u ? 1u : 0u;
    CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x546b : 0x53f1));
    bool list=regional && loaded_item_list_frame(b,cpu->sp,depth+4u,jp);
    if (!list) CHECK(dir_frame(b,cpu->sp,depth+4u,jp ? 0x5557 : 0x54dd));
    if(regional && loaded_item_11_service_frame(b,cpu->sp,depth+6u,jp)) {
        /* Selector 11 retains its own BSR and IRQ caller. */
    } else if(list) {
        /* The alternate caller chain was checked above. */
    } else if(regional) {
        CHECK(dir_frame(b,cpu->sp,depth+6u,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,depth+10u,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,depth+16u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+20u,jp ? 0x5729 : 0x56af));
    } else {
        CHECK(dir_frame(b,cpu->sp,depth+6u,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,depth+8u,jp ? 0x5918 : 0x589e) &&
            dir_frame(b,cpu->sp,depth+12u,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,cpu->sp,depth+16u,0x8326) &&
            dir_frame(b,cpu->sp,depth+18u,0x8023) && dir_frame(b,cpu->sp,depth+20u,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: case 6: CHECK(READ(off==0 ? 2 : 3,&c.a)); nz(&c,c.a); c.pc+=3; n=6; break;
    case 3: case 9:
        CHECK(READ(0x2004,&lo) && READ(0x2005,&hi) &&
            WRITE((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a));
        c.pc+=2; n=7; break;
    case 5: case 11: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 12: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 13: c.pc=(uint16_t)(base+((c.p&2u) ? 15u : 0u)); n=(c.p&2u) ? 2 : 4; break;
    case 15: CHECK(WRITE(0x205a,0)); c.pc+=2; n=4; break;
    case 17: CHECK(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 18: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+20u+0x75u); n=8; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Advance the destination by the live byte count and call the next helper. */
static TheronV1LoadedEntryResult loaded_item_address_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v;
    bool regional=b->mpr[3]==0x68;
    bool jp=cpu->pc>=0x550cu && cpu->pc<=0x5516u;
    if(!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x550c : 0x5492;
    bool row=regional && loaded_item_graphics_row_frame(b,cpu->sp,0,jp);
    bool stream=regional && loaded_item_stream_frame(b,cpu->sp,0,jp);
    if (!stream && !row) CHECK(dir_frame(b,cpu->sp,0,jp ? 0x5496 : 0x541c) &&
        dir_frame(b,cpu->sp,2,jp ? 0x546b : 0x53f1));
    bool list=regional && loaded_item_list_frame(b,cpu->sp,6,jp);
    if (!list && !stream && !row) CHECK(dir_frame(b,cpu->sp,6,jp ? 0x5557 : 0x54dd));
    if(regional && loaded_item_11_service_frame(b,cpu->sp,8,jp)) {
        /* Selector 11 retains its own BSR and IRQ caller. */
    } else if(list || stream || row) {
        /* The alternate caller chain was checked above. */
    } else if(regional) {
        CHECK(dir_frame(b,cpu->sp,8,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,12,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,18,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,22,jp ? 0x5729 : 0x56af));
    } else {
        CHECK(dir_frame(b,cpu->sp,8,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,10,jp ? 0x5918 : 0x589e) &&
            dir_frame(b,cpu->sp,14,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,cpu->sp,18,0x8326) && dir_frame(b,cpu->sp,20,0x8023) &&
            dir_frame(b,cpu->sp,22,0x4013));
    }
    uint16_t dest=jp ? 0x5251 : 0x5213;
    uint8_t code[]={0x0a,0x18,0x65,0x04,0x85,0x04,0x90,0x02,0xe6,0x05,
        0x20,(uint8_t)dest,(uint8_t)(dest>>8),0x60};
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 1: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 2: CHECK(READ(0x2004,&v)); adc(&c,v); c.pc+=2; n=4; break;
    case 4: CHECK(WRITE(0x2004,c.a)); c.pc+=2; n=4; break;
    case 6: c.pc=(uint16_t)(base+((c.p&1u) ? 8u : 10u)); n=(c.p&1u) ? 2 : 4; break;
    case 8: CHECK(READ(0x2005,&v)); ++v; CHECK(WRITE(0x2005,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 10: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=dest; n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Advance the source field, then unwind the nested service calls. */
static TheronV1LoadedEntryResult loaded_item_scale_next(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x18,0xa5,0x0e,0x69,0x40,0x85,0x0e,0x90,0x02,
        0xe6,0x0f,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=false, inner=false;
    uint16_t base=0;
    unsigned off=0,depth=0;
    if(regional && (cpu->pc==0x5497u || cpu->pc==0x541du)) {
        jp=cpu->pc==0x5497u;
        CHECK(READ(cpu->pc,&v) && v==0x60 &&
            dir_frame(b,cpu->sp,0,jp ? 0x546b : 0x53f1));
        if (!loaded_item_list_frame(b,cpu->sp,4,jp) &&
            !loaded_item_11_service_frame(b,cpu->sp,6,jp)) {
            CHECK(dir_frame(b,cpu->sp,4,jp ? 0x5557 : 0x54dd) &&
                dir_frame(b,cpu->sp,6,jp ? 0x58f1 : 0x5877) &&
                dir_frame(b,cpu->sp,10,jp ? 0x585d : 0x57e3) &&
                dir_frame(b,cpu->sp,16,jp ? 0x575a : 0x56e0) &&
                loaded_loop_outer(b,cpu->sp,20,jp ? 0x5729 : 0x56af));
        }
        TheronV1ColdCpu c=*cpu;
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
        *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
    }
    if(regional) {
        jp=cpu->pc==0x5519u || (cpu->pc>=0x5251u && cpu->pc<=0x525cu);
        base=jp ? 0x5251 : 0x5213;
        off=(uint16_t)(cpu->pc-base); inner=off<sizeof code; depth=inner ? 2u : 0u;
        if(inner) CHECK(dir_frame(b,cpu->sp,0,jp ? 0x5518 : 0x549e));
        bool row=loaded_item_graphics_row_frame(b,cpu->sp,depth,jp);
        bool stream=loaded_item_stream_frame(b,cpu->sp,depth,jp);
        if (!stream && !row) CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x5496 : 0x541c) &&
            dir_frame(b,cpu->sp,depth+2u,jp ? 0x546b : 0x53f1));
        bool list=regional && !stream && !row && loaded_item_list_frame(b,cpu->sp,depth+6u,jp);
        bool selector11=loaded_item_11_service_frame(b,cpu->sp,depth+8u,jp);
        if (!list && !stream && !row) CHECK(dir_frame(b,cpu->sp,depth+6u,jp ? 0x5557 : 0x54dd));
        if (!list && !stream && !row && !selector11) CHECK(
            dir_frame(b,cpu->sp,depth+8u,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,depth+12u,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,depth+18u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+22u,jp ? 0x5729 : 0x56af));
        if(!inner) {
            CHECK(cpu->pc==(jp ? 0x5519 : 0x549f) && READ(cpu->pc,&v) && v==0x60);
            TheronV1ColdCpu c=*cpu;
            CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
            *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
        }
    } else {
    CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27));
    jp=v==0x57;
    base=jp ? 0x5251 : 0x5213;
    off=(uint16_t)(cpu->pc-base);
    inner=off<sizeof code;
    depth=inner ? 2u : 0u;
    if (cpu->pc==(jp ? 0x5497 : 0x541d)) {
        CHECK(READ(cpu->pc,&lo) && lo==0x60 &&
            dir_frame(b,cpu->sp,0,jp ? 0x546b : 0x53f1) &&
            dir_frame(b,cpu->sp,4,jp ? 0x5557 : 0x54dd) &&
            dir_frame(b,cpu->sp,6,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,8,jp ? 0x5918 : 0x589e) &&
            dir_frame(b,cpu->sp,12,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,cpu->sp,16,0x8326) && dir_frame(b,cpu->sp,18,0x8023) &&
            dir_frame(b,cpu->sp,20,0x4013));
        TheronV1ColdCpu c=*cpu;
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
        *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
    }
    if (inner) CHECK(dir_frame(b,cpu->sp,0,jp ? 0x5518 : 0x549e));
    CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x5496 : 0x541c) &&
        dir_frame(b,cpu->sp,depth+2u,jp ? 0x546b : 0x53f1) &&
        dir_frame(b,cpu->sp,depth+6u,jp ? 0x5557 : 0x54dd) &&
        dir_frame(b,cpu->sp,depth+8u,jp ? 0x5950 : 0x58d6) &&
        dir_frame(b,cpu->sp,depth+10u,jp ? 0x5918 : 0x589e) &&
        dir_frame(b,cpu->sp,depth+14u,jp ? 0x575a : 0x56e0) &&
        dir_frame(b,cpu->sp,depth+18u,0x8326) &&
        dir_frame(b,cpu->sp,depth+20u,0x8023) && dir_frame(b,cpu->sp,depth+22u,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (!inner) {
        CHECK(c.pc==(jp ? 0x5519 : 0x549f) && READ(c.pc,&v) && v==0x60);
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else switch (off) {
    case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 1: CHECK(READ(0x200e,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 3: adc(&c,0x40); c.pc+=2; n=2; break;
    case 5: CHECK(WRITE(0x200e,c.a)); c.pc+=2; n=4; break;
    case 7: c.pc=(uint16_t)(base+((c.p&1u) ? 9u : 11u)); n=(c.p&1u) ? 2 : 4; break;
    case 9: CHECK(READ(0x200f,&v)); ++v; CHECK(WRITE(0x200f,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 11:
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Publish the live destination and return from the item service. */
static TheronV1LoadedEntryResult loaded_item_return(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x04,0x8d,0xd5,0x4f,0xa5,0x05,0x8d,0xd6,0x4f,0x18,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x5471u && cpu->pc<=0x547cu;
    if(!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x5471 : 0x53f7;
    bool list=regional && loaded_item_list_frame(b,cpu->sp,0,jp);
    if (!list) CHECK(dir_frame(b,cpu->sp,0,jp ? 0x5557 : 0x54dd));
    if(regional && loaded_item_11_service_frame(b,cpu->sp,2,jp)) {
        /* Selector 11 retains its own BSR and IRQ caller. */
    } else if(list) {
        /* The alternate caller chain was checked above. */
    } else if(regional) {
        CHECK(dir_frame(b,cpu->sp,2,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,6,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,12,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,16,jp ? 0x5729 : 0x56af));
    } else {
        CHECK(dir_frame(b,cpu->sp,2,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,4,jp ? 0x5918 : 0x589e) &&
            dir_frame(b,cpu->sp,8,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,cpu->sp,12,0x8326) && dir_frame(b,cpu->sp,14,0x8023) &&
            dir_frame(b,cpu->sp,16,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: case 5: CHECK(READ(c.pc==base ? 0x2004 : 0x2005,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: case 7: CHECK(WRITE(c.pc==base+2u ? 0x4fd5 : 0x4fd6,c.a)); c.pc+=3; n=5; break;
    case 10: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 11:
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Follow the carry branch and source subroutine call after publishing the item. */
static TheronV1LoadedEntryResult loaded_item_dispatch(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t jp_code[]={0xb0,0x02,0x44,0x0d,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x84 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    uint8_t v;
    CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27));
    bool jp=v==0x57;
    uint16_t base=jp ? 0x5558 : 0x54de;
    CHECK(dir_frame(b,cpu->sp,0,jp ? 0x5950 : 0x58d6) &&
        dir_frame(b,cpu->sp,2,jp ? 0x5918 : 0x589e) &&
        dir_frame(b,cpu->sp,6,jp ? 0x575a : 0x56e0) &&
        dir_frame(b,cpu->sp,10,0x8326) && dir_frame(b,cpu->sp,12,0x8023) &&
        dir_frame(b,cpu->sp,14,0x4013));
    for (unsigned j=0;j<sizeof jp_code;j++) CHECK(READ((uint16_t)(base+j),&v) && v==jp_code[j]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: c.pc=(uint16_t)(base+((c.p&1u) ? 4u : 2u)); n=(c.p&1u) ? 4 : 2; break;
    case 2: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+4u+0x0du); n=8; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Evaluate the live item limits before entering the next service. */
static TheronV1LoadedEntryResult loaded_item_guard(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0xd8,0x4f,0xc9,0x7f,0x90,0x07,0xd0,0x05,
        0xad,0xd7,0x4f,0xc9,0x31,0xb0,0x23,0xad,0x9c,0x4f,0xd0,0x1b};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    uint8_t v;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x5569u && cpu->pc<=0x557du;
    if(!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x5569 : 0x54ef;
    CHECK(dir_frame(b,cpu->sp,0,jp ? 0x555b : 0x54e1));
    if(regional && loaded_item_11_service_frame(b,cpu->sp,2,jp)) {
        /* The selector-11 BSR is above the checked caller. */
    } else if(regional) {
        CHECK(dir_frame(b,cpu->sp,2,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,6,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,12,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,16,jp ? 0x5729 : 0x56af));
    } else {
        CHECK(dir_frame(b,cpu->sp,2,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,4,jp ? 0x5918 : 0x589e) &&
            dir_frame(b,cpu->sp,8,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,cpu->sp,12,0x8326) && dir_frame(b,cpu->sp,14,0x8023) &&
            dir_frame(b,cpu->sp,16,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: case 9: case 16:
        CHECK(READ(c.pc==base ? 0x4fd8 : c.pc==base+9u ? 0x4fd7 : 0x4f9c,&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 3: case 12: compare(&c,c.pc==base+3u ? 0x7f : 0x31); c.pc+=2; n=2; break;
    case 5: case 7: case 14: case 19: {
        bool take=c.pc==base+5u ? !(c.p&1u) :
            c.pc==base+14u ? !!(c.p&1u) : !(c.p&2u);
        uint16_t target=c.pc==base+14u ? (uint16_t)(base+51u) :
            c.pc==base+19u ? (uint16_t)(base+48u) : (uint16_t)(base+14u);
        c.pc=take ? target : (uint16_t)(c.pc+2u); n=take ? 4 : 2; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Publish the live item bounds and enter the next source helper. */
static TheronV1LoadedEntryResult loaded_item_prepare(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0xd7,0x4f,0x8d,0x9d,0x4f,0xad,0xd8,0x4f,0x8d,0x9e,0x4f,0x44,0x9d};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x557eu && cpu->pc<=0x558au;
    if(!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x557e : 0x5504;
    CHECK(dir_frame(b,cpu->sp,0,jp ? 0x555b : 0x54e1));
    if(regional && loaded_item_11_service_frame(b,cpu->sp,2,jp)) {
        /* The selector-11 service caller is checked. */
    } else if(regional) {
        CHECK(dir_frame(b,cpu->sp,2,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,6,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,12,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,16,jp ? 0x5729 : 0x56af));
    } else {
        CHECK(dir_frame(b,cpu->sp,2,jp ? 0x5950 : 0x58d6) &&
            dir_frame(b,cpu->sp,4,jp ? 0x5918 : 0x589e) &&
            dir_frame(b,cpu->sp,8,jp ? 0x575a : 0x56e0) &&
            dir_frame(b,cpu->sp,12,0x8326) && dir_frame(b,cpu->sp,14,0x8023) &&
            dir_frame(b,cpu->sp,16,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: case 6: CHECK(READ(c.pc==base ? 0x4fd7 : 0x4fd8,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 3: case 9: CHECK(WRITE(c.pc==base+3u ? 0x4f9d : 0x4f9e,c.a)); c.pc+=3; n=5; break;
    case 12: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+14u-0x63u); n=8; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Append the live bounds to the indexed item table. */
static TheronV1LoadedEntryResult loaded_item_indexed(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0x9f,0x4f,0x0a,0xaa,0xad,0xd7,0x4f,0x9d,0xa0,0x4f,
        0xe8,0xad,0xd8,0x4f,0x9d,0xa0,0x4f,0xee,0x9f,0x4f,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x5529u && cpu->pc<=0x55ffu;
    if (!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x5529 : 0x54af;
    if (regional && dir_frame(b,cpu->sp,0,jp ? 0x512f : 0x50fa)) {
        CHECK(dir_frame(b,cpu->sp,2,jp ? 0x5117 : 0x50e5) &&
            dir_frame(b,cpu->sp,4,jp ? 0x50b0 : 0x5090) &&
            dir_frame(b,cpu->sp,6,jp ? 0x5075 : 0x5068) &&
            loaded_loop_record_parent(b,cpu->sp,8,jp));
    } else if (regional && dir_frame(b,cpu->sp,0,jp ? 0x596e : 0x58f4)) {
        CHECK(loaded_item_post11_frame(b,cpu->sp,2,jp));
    } else if (regional && loaded_item_11_service_frame(b,cpu->sp,4,jp)) {
        CHECK(dir_frame(b,cpu->sp,0,jp ? 0x558b : 0x5511) &&
            dir_frame(b,cpu->sp,2,jp ? 0x555b : 0x54e1));
    } else if (regional && dir_frame(b,cpu->sp,0,jp ? 0x58d1 : 0x5857)) {
        CHECK(dir_frame(b,cpu->sp,4,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,8,jp ? 0x5729 : 0x56af));
    } else if (regional) {
        CHECK(dir_frame(b,cpu->sp,2u,jp ? 0x555b : 0x54e1) &&
            dir_frame(b,cpu->sp,2u+2,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,2u+6,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,2u+12,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,2u+16,jp ? 0x5729 : 0x56af));
    } else {
        CHECK(dir_frame(b,cpu->sp,0,jp ? 0x558b : 0x5511) &&
        dir_frame(b,cpu->sp,2,jp ? 0x555b : 0x54e1) &&
        dir_frame(b,cpu->sp,4,jp ? 0x5950 : 0x58d6) &&
        dir_frame(b,cpu->sp,6,jp ? 0x5918 : 0x589e) &&
        dir_frame(b,cpu->sp,10,jp ? 0x575a : 0x56e0) &&
        dir_frame(b,cpu->sp,14,0x8326) && dir_frame(b,cpu->sp,16,0x8023) &&
        dir_frame(b,cpu->sp,18,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: case 5: case 12:
        CHECK(READ(c.pc==base ? 0x4f9f : c.pc==base+5u ? 0x4fd7 : 0x4fd8,&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 3: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 4: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 8: case 15: CHECK(WRITE((uint16_t)(0x4fa0u+c.x),c.a)); c.pc+=3; n=5; break;
    case 11: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 18: CHECK(READ(0x4f9f,&v)); ++v; CHECK(WRITE(0x4f9f,v)); nz(&c,v); c.pc+=3; n=6; break;
    case 21:
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Enter the next item service with the source BSR frame. */
static TheronV1LoadedEntryResult loaded_item_call_next(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0x92,0x4f,0x85,0x10,0xad,0x8a,0x4f,0x85,0x11,0x20};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x5529u && cpu->pc<=0x55ffu;
    if (!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x558c : 0x5512;
    if (regional && loaded_item_11_service_frame(b,cpu->sp,2,jp)) {
        CHECK(dir_frame(b,cpu->sp,0,jp ? 0x555b : 0x54e1));
    } else if (regional) {
        CHECK(dir_frame(b,cpu->sp,0u,jp ? 0x555b : 0x54e1) &&
            dir_frame(b,cpu->sp,0u+2,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,0u+6,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,0u+12,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,0u+16,jp ? 0x5729 : 0x56af));
    } else {
        CHECK(dir_frame(b,cpu->sp,0,jp ? 0x555b : 0x54e1) &&
        dir_frame(b,cpu->sp,2,jp ? 0x5950 : 0x58d6) &&
        dir_frame(b,cpu->sp,4,jp ? 0x5918 : 0x589e) &&
        dir_frame(b,cpu->sp,8,jp ? 0x575a : 0x56e0) &&
        dir_frame(b,cpu->sp,12,0x8326) && dir_frame(b,cpu->sp,14,0x8023) &&
        dir_frame(b,cpu->sp,16,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    CHECK(READ((uint16_t)(base+11u),&lo) && READ((uint16_t)(base+12u),&hi) &&
        lo==(jp ? 0x85 : 0x0b) && hi==0x56);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: case 5: CHECK(READ(c.pc==base ? 0x4f92 : 0x4f8a,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 3: case 8: CHECK(WRITE(c.pc==base+3u ? 0x2010 : 0x2011,c.a)); c.pc+=2; n=4; break;
    case 10: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Build the next live item pointer and enter the source row helper. */
static TheronV1LoadedEntryResult loaded_item_pointer_setup(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x18,0xad,0xd5,0x4f,0x69,0x11,0x85,0x02,0x62,
        0x6d,0xd6,0x4f,0x85,0x03,0xa9,0,0x85,0x00,0xa9,0x56,0x85,0x01,
        0xa2,0x09,0xda,0xa5,0x00,0x48,0xa5,0x01,0x48,0x44,0x2b};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x5685 && cpu->pc<=0x56a4;
    if (!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x5685 : 0x560b;
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned depth=off>=31u ? 3u : off>=28u ? 2u : off>=25u ? 1u : 0u;
    if (regional && loaded_item_11_service_frame(b,cpu->sp,depth+4u,jp)) {
        CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,depth+2u,jp ? 0x555b : 0x54e1));
    } else if (regional) {
        CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,depth+2u,jp ? 0x555b : 0x54e1) &&
            dir_frame(b,cpu->sp,depth+4u,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,depth+8u,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,depth+14u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+18u,jp ? 0x5729 : 0x56af));
    } else {
    CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,depth+2u,jp ? 0x555b : 0x54e1) &&
        dir_frame(b,cpu->sp,depth+4u,jp ? 0x5950 : 0x58d6) &&
        dir_frame(b,cpu->sp,depth+6u,jp ? 0x5918 : 0x589e) &&
        dir_frame(b,cpu->sp,depth+10u,jp ? 0x575a : 0x56e0) &&
        dir_frame(b,cpu->sp,depth+14u,0x8326) && dir_frame(b,cpu->sp,depth+16u,0x8023) &&
        dir_frame(b,cpu->sp,depth+18u,0x4013));
    }
    for (unsigned j=0;j<sizeof code;j++)
        CHECK(READ((uint16_t)(base+j),&v) && v==(j==15u ? (jp ? 0xe1 : 0x67) : code[j]));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 1: CHECK(READ(0x4fd5,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 4: adc(&c,0x11); c.pc+=2; n=2; break;
    case 6: case 12: case 16: case 20:
        CHECK(WRITE(off==6 ? 0x2002 : off==12 ? 0x2003 : off==16 ? 0x2000 : 0x2001,c.a));
        c.pc+=2; n=4; break;
    case 8: c.a=0; ++c.pc; n=2; break;
    case 9: CHECK(READ(0x4fd6,&v)); adc(&c,v); c.pc+=3; n=5; break;
    case 14: case 18: c.a=off==14 ? (jp ? 0xe1 : 0x67) : 0x56; nz(&c,c.a); c.pc+=2; n=2; break;
    case 22: c.x=9; nz(&c,c.x); c.pc+=2; n=2; break;
    case 24: CHECK(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 25: case 28: CHECK(READ(off==25 ? 0x2000 : 0x2001,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 27: case 30: CHECK(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 31: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+33u+0x2bu); n=8; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Copy the eight indexed bytes through the live source and destination pointers. */
static TheronV1LoadedEntryResult loaded_item_copy_pairs(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x82,0xc2,0xb1,0x00,0x02,0x91,0x02,0xc8,
        0xc8,0xe8,0x02,0xc0,0x08,0xd0,0xf3,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x56d1 && cpu->pc<=0x56e0;
    if (!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x56d1 : 0x5657;
    if (regional && loaded_item_11_service_frame(b,cpu->sp,9,jp)) {
        CHECK(dir_frame(b,cpu->sp,0,jp ? 0x56a5 : 0x562b) &&
            dir_frame(b,cpu->sp,5,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,7,jp ? 0x555b : 0x54e1));
    } else if (regional) {
        CHECK(dir_frame(b,cpu->sp,0,jp ? 0x56a5 : 0x562b) &&
            dir_frame(b,cpu->sp,5,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,7,jp ? 0x555b : 0x54e1) &&
            dir_frame(b,cpu->sp,9,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,13,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,19,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,23,jp ? 0x5729 : 0x56af));
    } else {
    CHECK(dir_frame(b,cpu->sp,0,jp ? 0x56a5 : 0x562b) &&
        dir_frame(b,cpu->sp,5,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,7,jp ? 0x555b : 0x54e1) &&
        dir_frame(b,cpu->sp,9,jp ? 0x5950 : 0x58d6) &&
        dir_frame(b,cpu->sp,11,jp ? 0x5918 : 0x589e) &&
        dir_frame(b,cpu->sp,15,jp ? 0x575a : 0x56e0) &&
        dir_frame(b,cpu->sp,19,0x8326) && dir_frame(b,cpu->sp,21,0x8023) &&
        dir_frame(b,cpu->sp,23,0x4013));
    }
    for (unsigned j=0;j<sizeof code;j++) CHECK(READ((uint16_t)(base+j),&v) && v==code[j]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: c.x=0; ++c.pc; n=2; break;
    case 1: c.y=0; ++c.pc; n=2; break;
    case 2: CHECK(READ(0x2000,&lo) && READ(0x2001,&hi) &&
        READ((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 4: v=c.x; c.x=c.y; c.y=v; ++c.pc; n=3; break;
    case 5: CHECK(READ(0x2002,&lo) && READ(0x2003,&hi) &&
        WRITE((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a)); c.pc+=2; n=7; break;
    case 7: case 8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 9: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 10: v=c.x; c.x=c.y; c.y=v; ++c.pc; n=3; break;
    case 11: c.p=(uint8_t)((c.p&~1u)|(c.y>=8u ? 1u : 0u));
        nz(&c,(uint8_t)(c.y-8u)); c.pc+=2; n=2; break;
    case 13: c.pc=(uint16_t)(base+((c.p&2u) ? 15u : 2u)); n=(c.p&2u) ? 2 : 4; break;
    case 15: CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Enter the next source helper after the indexed copy returns. */
static TheronV1LoadedEntryResult loaded_item_call_helper(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x56a6 && cpu->pc<=0x56a6;
    if (!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x56a6 : 0x562c;
    CHECK(cpu->pc==base && READ(base,&v) && v==0x20 &&
        READ((uint16_t)(base+1u),&lo) && lo==(jp ? 0x18 : 0xa2) &&
        READ((uint16_t)(base+2u),&hi) && hi==(jp ? 0x53 : 0x52));
    if (regional && loaded_item_11_service_frame(b,cpu->sp,7,jp)) {
        CHECK(dir_frame(b,cpu->sp,3,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,5,jp ? 0x555b : 0x54e1));
    } else if (regional) {
        CHECK(dir_frame(b,cpu->sp,3,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,5,jp ? 0x555b : 0x54e1) &&
            dir_frame(b,cpu->sp,7,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,11,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,17,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,21,jp ? 0x5729 : 0x56af));
    } else {
    CHECK(cpu->pc==base && READ(base,&v) && v==0x20 &&
        READ((uint16_t)(base+1u),&lo) && lo==(jp ? 0x18 : 0xa2) &&
        READ((uint16_t)(base+2u),&hi) && hi==(jp ? 0x53 : 0x52) &&
        dir_frame(b,cpu->sp,3,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,5,jp ? 0x555b : 0x54e1) &&
        dir_frame(b,cpu->sp,7,jp ? 0x5950 : 0x58d6) &&
        dir_frame(b,cpu->sp,9,jp ? 0x5918 : 0x589e) &&
        dir_frame(b,cpu->sp,13,jp ? 0x575a : 0x56e0) &&
        dir_frame(b,cpu->sp,17,0x8326) && dir_frame(b,cpu->sp,19,0x8023) &&
        dir_frame(b,cpu->sp,21,0x4013));
    }
    TheronV1ColdCpu c=*cpu;
    uint16_t ret=(uint16_t)(base+2u);
    CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
    c.pc=(uint16_t)(lo|((uint16_t)hi<<8));
#undef READ
#undef CHECK
    *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
}
/* Initialize the live item geometry and return to the caller. */
static TheronV1LoadedEntryResult loaded_item_geometry(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0xd7,0x4f,0x85,0x06,0xad,0xd8,0x4f,0x85,0x07,
        0x18,0xad,0xd5,0x4f,0x69,0x20,0x85,0x04,0x62,0x6d,0xd6,0x4f,0x85,0x05,
        0xa9,0x10,0x85,0x15,0x1a,0x85,0x14,0x62,0x85,0x17,0x1a,0x85,0x16,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x5318u && cpu->pc<=0x533du;
    if (!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x5318 : 0x52a2;
    if (regional && dir_frame(b,cpu->sp,0,jp ? 0x56a8 : 0x562e) &&
        dir_frame(b,cpu->sp,5,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,7,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,cpu->sp,9,jp)) {
        /* Foreground geometry call with saved pointer and X. */
        CHECK(loaded_item_region(b,&v) && v==(jp ? 0x57 : 0x27));
    } else if (regional && jp && dir_frame(b,cpu->sp,0,0x5304)) {
        CHECK(dir_frame(b,cpu->sp,2,0x527c) && dir_frame(b,cpu->sp,6,0x5103) &&
            dir_frame(b,cpu->sp,12,0x505c) && loaded_loop_record_parent(b,cpu->sp,14,true));
    } else if (regional && !jp && dir_frame(b,cpu->sp,0,0x528e)) {
        CHECK(dir_frame(b,cpu->sp,2,0x523e) && dir_frame(b,cpu->sp,6,0x50d1) &&
            dir_frame(b,cpu->sp,12,0x5052) && loaded_loop_record_parent(b,cpu->sp,14,false));
    } else if (regional) {
        CHECK(dir_frame(b,cpu->sp,0,jp ? 0x56a8 : 0x562e) &&
            dir_frame(b,cpu->sp,5,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,7,jp ? 0x555b : 0x54e1) &&
            dir_frame(b,cpu->sp,9,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,13,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,19,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,23,jp ? 0x5729 : 0x56af));
    } else {
    CHECK(dir_frame(b,cpu->sp,0,jp ? 0x56a8 : 0x562e) &&
        dir_frame(b,cpu->sp,5,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,7,jp ? 0x555b : 0x54e1) &&
        dir_frame(b,cpu->sp,9,jp ? 0x5950 : 0x58d6) &&
        dir_frame(b,cpu->sp,11,jp ? 0x5918 : 0x589e) &&
        dir_frame(b,cpu->sp,15,jp ? 0x575a : 0x56e0) &&
        dir_frame(b,cpu->sp,19,0x8326) && dir_frame(b,cpu->sp,21,0x8023) &&
        dir_frame(b,cpu->sp,23,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: case 5: CHECK(READ(c.pc==base ? 0x4fd7 : 0x4fd8,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 3: case 8: CHECK(WRITE(c.pc==base+3u ? 0x2006 : 0x2007,c.a)); c.pc+=2; n=4; break;
    case 10: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 11: CHECK(READ(0x4fd5,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 14: adc(&c,0x20); c.pc+=2; n=2; break;
    case 16: case 22: case 26: case 29: case 32: case 35: {
        static const uint8_t dest[36]={[16]=4,[22]=5,[26]=0x15,[29]=0x14,[32]=0x17,[35]=0x16};
        CHECK(WRITE((uint16_t)(0x2000u+dest[(uint16_t)(c.pc-base)]),c.a)); c.pc+=2; n=4; break;
    }
    case 18: case 31: c.a=0; ++c.pc; n=2; break;
    case 19: CHECK(READ(0x4fd6,&v)); adc(&c,v); c.pc+=3; n=5; break;
    case 24: c.a=0x10; nz(&c,c.a); c.pc+=2; n=2; break;
    case 28: case 34: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 37: CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Clear X and call the source geometry subroutine. */
static TheronV1LoadedEntryResult loaded_item_geometry_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x56a9u && cpu->pc<=0x56aau;
    if (!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x56a9 : 0x562f;
    if (regional && loaded_item_11_service_frame(b,cpu->sp,7,jp)) {
        CHECK(dir_frame(b,cpu->sp,3,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,5,jp ? 0x555b : 0x54e1));
    } else if (regional) {
        CHECK(dir_frame(b,cpu->sp,3,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,5,jp ? 0x555b : 0x54e1) &&
            dir_frame(b,cpu->sp,7,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,11,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,17,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,21,jp ? 0x5729 : 0x56af));
    } else {
    CHECK(dir_frame(b,cpu->sp,3,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,5,jp ? 0x555b : 0x54e1) &&
        dir_frame(b,cpu->sp,7,jp ? 0x5950 : 0x58d6) &&
        dir_frame(b,cpu->sp,9,jp ? 0x5918 : 0x589e) &&
        dir_frame(b,cpu->sp,13,jp ? 0x575a : 0x56e0) &&
        dir_frame(b,cpu->sp,17,0x8326) && dir_frame(b,cpu->sp,19,0x8023) &&
        dir_frame(b,cpu->sp,21,0x4013));
    }
    CHECK(READ(base,&v) && v==0x82 && READ((uint16_t)(base+1u),&v) && v==0x20 &&
        READ((uint16_t)(base+2u),&lo) && lo==(jp ? 0x3e : 0xc8) &&
        READ((uint16_t)(base+3u),&hi) && hi==(jp ? 0x53 : 0x52));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (c.pc==base) { c.x=0; ++c.pc; n=2; }
    else if (c.pc==base+1u) {
        uint16_t ret=(uint16_t)(base+3u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Validate the record output's live caller chain at the supplied depth. */
static bool loaded_record_stack(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    return dir_frame(b,sp,depth,jp ? 0x527c : 0x523e) &&
        dir_frame(b,sp,depth+4u,jp ? 0x5103 : 0x50d1) &&
        dir_frame(b,sp,depth+10u,jp ? 0x505c : 0x5052) &&
        loaded_loop_record_parent(b,sp,depth+12u,jp);
}
/* Restore the source pointer after the row operation, then enter its caller's helper. */
static TheronV1LoadedEntryResult loaded_record_row_resume(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t prefix[]={0x68,0x85,0x07,0x68,0x85,0x06,0x44};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[3]!=0x68)
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint16_t base=jp ? 0x527d : 0x523f;
    unsigned off=(uint16_t)(cpu->pc-base),saved;
    switch (off) {
    case 0: saved=2; break;
    case 1: case 3: saved=1; break;
    case 4: case 6: saved=0; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    CHECK(dir_frame(b,cpu->sp,saved,jp ? 0x5103 : 0x50d1) &&
        dir_frame(b,cpu->sp,saved+6u,jp ? 0x505c : 0x5052) &&
        loaded_loop_record_parent(b,cpu->sp,saved+8u,jp));
    uint8_t v;
    for (unsigned i=0;i<sizeof prefix;i++) CHECK(READ((uint16_t)(base+i),&v) && v==prefix[i]);
    CHECK(READ((uint16_t)(base+7u),&v) && v==(jp ? 0x41 : 0x26));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (off==0u || off==3u) { CHECK(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; }
    else if (off==1u || off==4u) { CHECK(WRITE(off==1u ? 0x2007 : 0x2006,c.a)); c.pc+=2; n=4; }
    else {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=jp ? 0x52c6 : 0x526d; n=8;
    }
    *cpu=c; *cycles=n;
#undef WRITE
#undef READ
#undef CHECK
    return THERON_LOADED_ENTRY_STEP;
}
/* Continue the record caller after its work fields have been restored. */
static TheronV1LoadedEntryResult loaded_record_count_next(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jc[]={0x44,0x2c,0xee,0x8b,0x4f,0xee,0x8b,0x4f,0xc6,0x04,0xf0,0x03,
        0x4c,0x23,0x50,0x20,0xdf,0x4f};
    static const uint8_t uc[]={0x44,0x29,0xee,0x8b,0x4f,0xc6,0x04,0xf0,0x03,
        0x4c,0x1c,0x50,0x20,0xdf,0x4f};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[3]!=0x68 ||
        !loaded_loop_record_parent(b,cpu->sp,0,jp))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint16_t base=jp ? 0x505d : 0x5053;
    const uint8_t *code=jp ? jc : uc;
    uint8_t v;
    for (unsigned i=0;i<(jp ? sizeof jc : sizeof uc);i++) CHECK(READ((uint16_t)(base+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base),n;
    switch (off) {
    case 0: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=jp ? 0x508b : 0x507e; n=8; break;
    }
    case 2: CHECK(READ(0x4f8b,&v)); ++v; CHECK(WRITE(0x4f8b,v)); nz(&c,v); c.pc+=3; n=6; break;
    case 5: case 8:
        if (jp && off==5u) { CHECK(READ(0x4f8b,&v)); ++v; CHECK(WRITE(0x4f8b,v)); nz(&c,v); c.pc+=3; n=6; break; }
        if (off!=(jp ? 8u : 5u)) return THERON_LOADED_ENTRY_INVALID;
        CHECK(READ(0x2004,&v)); --v; CHECK(WRITE(0x2004,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 7: case 10:
        if (off!=(jp ? 10u : 7u)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=(c.p&2u) ? 5u : 2u; n=(c.p&2u) ? 4 : 2; break;
    case 9:
        if (jp) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x501c; n=4; break;
    case 12:
        if (jp) { c.pc=0x5023; n=4; break; }
        /* US JSR $4FDF follows the exhausted record count. */
        /* fall through */
    case 15: {
        if (off!=(jp ? 15u : 12u)) return THERON_LOADED_ENTRY_INVALID;
        uint16_t ret=(uint16_t)(c.pc+2u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=0x4fdf; n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef WRITE
#undef READ
#undef CHECK
    return THERON_LOADED_ENTRY_STEP;
}
/* Advance the live record pointer and restore the caller's saved work fields. */
static TheronV1LoadedEntryResult loaded_record_work_return(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t advance[]={0x18,0xa5,0x0e,0x69,0x40,0x85,0x0e,0x90,0x02,0xe6,0x0f,0x60};
    static const uint8_t restore[]={0x68,0x85,0x05,0x68,0x85,0x04,0x68,0x85,0x01,
        0x68,0x85,0x00,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[3]!=0x68)
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    bool inc=jp && cpu->pc>=0x5251u && cpu->pc<=0x525cu;
    uint16_t base=inc ? 0x5251 : jp ? 0x5104 : 0x50d2;
    unsigned off=(uint16_t)(cpu->pc-base),saved=0;
    if (inc) {
        CHECK(dir_frame(b,cpu->sp,0,0x52aa) && dir_frame(b,cpu->sp,2,0x528f) &&
            dir_frame(b,cpu->sp,4,0x5103) && dir_frame(b,cpu->sp,10,0x505c) &&
            loaded_loop_record_parent(b,cpu->sp,12,true));
    } else {
        switch (off) {
        case 0: saved=4; break;
        case 1: case 3: saved=3; break;
        case 4: case 6: saved=2; break;
        case 7: case 9: saved=1; break;
        case 10: case 12: saved=0; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
        CHECK(dir_frame(b,cpu->sp,saved,jp ? 0x505c : 0x5052) &&
            loaded_loop_record_parent(b,cpu->sp,saved+2u,jp));
    }
    const uint8_t *code=inc ? advance : restore;
    unsigned size=inc ? sizeof advance : sizeof restore;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<size;i++) CHECK(READ((uint16_t)(base+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (inc) switch (off) {
    case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 1: CHECK(READ(0x200e,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 3: adc(&c,0x40); c.pc+=2; n=2; break;
    case 5: CHECK(WRITE(0x200e,c.a)); c.pc+=2; n=4; break;
    case 7: c.pc+=(c.p&1u) ? 2u : 4u; n=(c.p&1u) ? 2 : 4; break;
    case 9: CHECK(READ(0x200f,&v)); ++v; CHECK(WRITE(0x200f,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 11: CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    } else switch (off) {
    case 0: case 3: case 6: case 9:
        CHECK(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 1: case 4: case 7: case 10:
        v=(uint8_t)(off==1 ? 5 : off==4 ? 4 : off==7 ? 1 : 0);
        CHECK(WRITE((uint16_t)(0x2000u|v),c.a)); c.pc+=2; n=4; break;
    case 12: CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef WRITE
#undef READ
#undef CHECK
    return THERON_LOADED_ENTRY_STEP;
}
/* Advance the source row cursor and follow the live callback loop. */
static TheronV1LoadedEntryResult loaded_record_vdc_next(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jc[]={0x20,0x69,0x56,0xca,0xd0,0xf7,0x44,0xa6,0x88,0xd0,0xed,0x60};
    static const uint8_t inc[]={0xe6,0x06,0xd0,0x02,0xe6,0x07,0x60};
    static const uint8_t uc[]={0x60,0x64,0x5a,0x18,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[3]!=0x68)
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    bool inner=jp && cpu->pc>=0x5669u && cpu->pc<=0x566fu;
    unsigned depth=inner ? 2u : 0u;
    if (inner) CHECK(dir_frame(b,cpu->sp,0,0x52a5));
    if (!jp && cpu->pc>=0x524bu && cpu->pc<=0x524eu) depth=0;
    bool outer=!jp && cpu->pc>=0x524bu && cpu->pc<=0x524eu;
    if (outer) {
        CHECK(dir_frame(b,cpu->sp,0,0x50d1) && dir_frame(b,cpu->sp,6,0x5052) &&
            loaded_loop_record_parent(b,cpu->sp,8,false));
    } else {
        CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x528f : 0x524a) &&
            dir_frame(b,cpu->sp,depth+2u,jp ? 0x5103 : 0x50d1) &&
            dir_frame(b,cpu->sp,depth+8u,jp ? 0x505c : 0x5052) &&
            loaded_loop_record_parent(b,cpu->sp,depth+10u,jp));
    }
    uint8_t v,lo,hi;
    if (jp) {
        for (unsigned i=0;i<sizeof jc;i++) CHECK(READ((uint16_t)(0x52a3u+i),&v) && v==jc[i]);
    } else {
        CHECK(READ(0x5255,&v) && v==uc[0]);
        for (unsigned i=1;i<sizeof uc;i++) CHECK(READ((uint16_t)(0x524au+i),&v) && v==uc[i]);
    }
    if (jp) for (unsigned i=0;i<sizeof inc;i++) CHECK(READ((uint16_t)(0x5669u+i),&v) && v==inc[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (inner) switch ((unsigned)(c.pc-0x5669u)) {
    case 0: case 4: {
        uint16_t addr=c.pc==0x5669u ? 0x2006 : 0x2007;
        CHECK(READ(addr,&v)); ++v; CHECK(WRITE(addr,v)); nz(&c,v); c.pc+=2; n=6; break;
    }
    case 2: c.pc+=(c.p&2u) ? 2u : 4u; n=(c.p&2u) ? 2 : 4; break;
    case 6: CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    } else if (jp) switch ((unsigned)(c.pc-0x52a3u)) {
    case 0: case 6: {
        uint16_t ret=(uint16_t)(c.pc+(c.pc==0x52a3u ? 2u : 1u));
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        n=c.pc==0x52a3u ? 7 : 8; c.pc=c.pc==0x52a3u ? 0x5669 : 0x5251; break;
    }
    case 3: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 4: c.pc=(c.p&2u) ? 0x52a9 : 0x52a0; n=(c.p&2u) ? 2 : 4; break;
    case 8: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 9: c.pc=(c.p&2u) ? 0x52ae : 0x529b; n=(c.p&2u) ? 2 : 4; break;
    case 11: CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    } else switch (c.pc) {
    case 0x5255: case 0x524e:
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0x524b: CHECK(WRITE(0x205a,0)); c.pc+=2; n=4; break;
    case 0x524d: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef WRITE
#undef READ
#undef CHECK
    return THERON_LOADED_ENTRY_STEP;
}
/* Enter the VDC address writer from the live record callback. */
static TheronV1LoadedEntryResult loaded_record_vdc_write_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[3]!=0x68 ||
        !dir_frame(b,cpu->sp,0,jp ? 0x528f : 0x524a) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x5103 : 0x50d1) ||
        !dir_frame(b,cpu->sp,8,jp ? 0x505c : 0x5052) ||
        !loaded_loop_record_parent(b,cpu->sp,10,jp))
        return THERON_LOADED_ENTRY_INVALID;
    static const uint8_t jc[]={0xa2,0x02,0x20,0x7a,0x56};
    static const uint8_t uc[]={0x20,0x00,0x56};
    const uint8_t *code=jp ? jc : uc;
    unsigned len=jp ? sizeof jc : sizeof uc;
    uint16_t base=jp ? 0x529e : 0x5252;
    uint8_t v;
    for (unsigned i=0;i<len;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (jp && c.pc==base) { c.x=2; nz(&c,c.x); c.pc+=2; n=2; }
    else if (c.pc==base+(jp ? 2u : 0u)) {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=jp ? 0x567a : 0x5600; n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Enter the live VDC callback from the record row path. */
static TheronV1LoadedEntryResult loaded_record_vdc_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[3]!=0x68 ||
        !dir_frame(b,cpu->sp,0,jp ? 0x528f : 0x524a) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x5103 : 0x50d1) ||
        !dir_frame(b,cpu->sp,8,jp ? 0x505c : 0x5052) ||
        !loaded_loop_record_parent(b,cpu->sp,10,jp))
        return THERON_LOADED_ENTRY_INVALID;
    uint16_t pc=jp ? 0x529b : 0x524f, target=jp ? 0x551a : 0x54a0;
    uint8_t op,lo,hi;
    if (cpu->pc!=pc || !theron_v1_scene_cold_bus_read(b,pc,&op) || op!=0x20 ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(pc+1u),&lo) ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(pc+2u),&hi) ||
        (uint16_t)(lo|((uint16_t)hi<<8))!=target)
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint16_t ret=(uint16_t)(pc+2u);
    if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
        return THERON_LOADED_ENTRY_INVALID;
    c.pc=target; *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
}
/* Resume the source row caller and select its live continuation. */
static TheronV1LoadedEntryResult loaded_record_row_next(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jcode[]={0xa0,0x02,0xc6,0x5a,0xad,0x5d,0x52,0xd0,0x04,
        0x44,0x0b,0x80,0x05,0x44,0x1b,0x9c,0x5d,0x52,0x64,0x5a,0x18,0x60};
    static const uint8_t ucode[]={0xc6,0x5a,0x44,0x04,0x64,0x5a,0x18,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[3]!=0x68)
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    CHECK(dir_frame(b,cpu->sp,0,jp ? 0x5103 : 0x50d1) &&
        dir_frame(b,cpu->sp,6,jp ? 0x505c : 0x5052) &&
        loaded_loop_record_parent(b,cpu->sp,8,jp));
    uint16_t base=jp ? 0x5285 : 0x5247;
    const uint8_t *code=jp ? jcode : ucode;
    unsigned len=jp ? sizeof jcode : sizeof ucode;
    uint8_t v;
    for (unsigned i=0;i<len;i++) CHECK(READ((uint16_t)(base+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base),n;
    if (jp && off==0) { c.y=2; nz(&c,c.y); c.pc+=2; n=2; }
    else if (off==(jp ? 2u : 0u)) {
        CHECK(READ(0x205a,&v)); --v; CHECK(WRITE(0x205a,v)); nz(&c,v); c.pc+=2; n=6;
    } else if (jp && off==4) {
        CHECK(READ(0x525d,&c.a)); nz(&c,c.a); c.pc+=3; n=5;
    } else if (jp && off==7) {
        bool take=!(c.p&2u); c.pc=(uint16_t)(c.pc+2u+(take ? 4u : 0u)); n=take ? 4 : 2;
    } else if ((jp && (off==9 || off==13)) || (!jp && off==2)) {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=jp ? (off==9 ? 0x529b : 0x52af) : 0x524f; n=8;
    } else if (jp && off==11) { c.pc+=7; n=4; }
    else if (jp && off==15) { CHECK(WRITE(0x525d,0)); c.pc+=3; n=5; }
    else if (off==(jp ? 18u : 4u)) { CHECK(WRITE(0x205a,0)); c.pc+=2; n=4; }
    else if (off==(jp ? 20u : 6u)) { c.p&=(uint8_t)~1u; ++c.pc; n=2; }
    else if (off==(jp ? 21u : 7u)) {
        uint8_t lo,hi; CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n;
#undef WRITE
#undef READ
#undef CHECK
    return THERON_LOADED_ENTRY_STEP;
}
/* Form the live row pointer and enter the source row operation. */
static TheronV1LoadedEntryResult loaded_item_geometry_row(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t body[]={0xb5,0x14,0x18,0x6d,0xd5,0x4f,0x85,0x00,0x62,
        0x6d,0xd6,0x4f,0x85,0x01};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x533eu && cpu->pc<=0x534du;
    if (!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x533e : 0x52c8;
    unsigned depth=jp && cpu->pc!=base ? 1u : 0u;
    if (regional && dir_frame(b,cpu->sp,depth,jp ? 0x56ac : 0x5632) &&
        dir_frame(b,cpu->sp,depth+5u,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,depth+7u,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,cpu->sp,depth+9u,jp)) {
        /* Foreground geometry caller. */
    } else if (regional && jp && dir_frame(b,cpu->sp,depth,0x5308)) {
        CHECK(loaded_record_stack(b,cpu->sp,depth+2u,true));
    } else if (regional && !jp && dir_frame(b,cpu->sp,depth,0x5292)) {
        CHECK(loaded_record_stack(b,cpu->sp,depth+2u,false));
    } else if (regional) {
        CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x56ac : 0x5632) &&
            dir_frame(b,cpu->sp,depth+5u,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,depth+7u,jp ? 0x555b : 0x54e1) &&
            dir_frame(b,cpu->sp,depth+9u,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,depth+13u,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,depth+19u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+23u,jp ? 0x5729 : 0x56af));
    } else {
    CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x56ac : 0x5632) &&
        dir_frame(b,cpu->sp,depth+5u,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,depth+7u,jp ? 0x555b : 0x54e1) &&
        dir_frame(b,cpu->sp,depth+9u,jp ? 0x5950 : 0x58d6) &&
        dir_frame(b,cpu->sp,depth+11u,jp ? 0x5918 : 0x589e) &&
        dir_frame(b,cpu->sp,depth+15u,jp ? 0x575a : 0x56e0) &&
        dir_frame(b,cpu->sp,depth+19u,0x8326) && dir_frame(b,cpu->sp,depth+21u,0x8023) &&
        dir_frame(b,cpu->sp,depth+23u,0x4013));
    }
    if (jp) CHECK(READ(base,&v) && v==0xda);
    uint16_t start=(uint16_t)(base+(jp ? 1u : 0u));
    CHECK(loaded_cd_code_matches(b,start,body,sizeof body));
    CHECK(READ((uint16_t)(start+14u),&lo) && lo==(jp ? 0x44 : 0x20) &&
        READ((uint16_t)(start+15u),&hi) && hi==(jp ? 0x28 : 0xfd));
    if (!jp) CHECK(READ((uint16_t)(start+16u),&v) && v==0x52);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (jp && c.pc==base) { CHECK(push(b,&c,c.x)); ++c.pc; n=3; }
    else switch ((uint16_t)(c.pc-start)) {
    case 0: CHECK(READ((uint16_t)(0x2000u+(uint8_t)(0x14u+c.x)),&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 3: case 9: CHECK(READ(c.pc==start+3u ? 0x4fd5 : 0x4fd6,&v));
        adc(&c,v); c.pc+=3; n=5; break;
    case 6: case 12: CHECK(WRITE(c.pc==start+6u ? 0x2000 : 0x2001,c.a)); c.pc+=2; n=4; break;
    case 8: c.a=0; ++c.pc; n=2; break;
    case 14: {
        uint16_t ret=(uint16_t)(c.pc+(jp ? 1u : 2u));
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=jp ? (uint16_t)(start+16u+0x28u) : 0x52fd; n=jp ? 8 : 7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef WRITE
#undef READ
#undef CHECK
    return THERON_LOADED_ENTRY_STEP;
}
/* Save the live row argument and enter its source helper. */
static TheronV1LoadedEntryResult loaded_item_row_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x10,0x48,0x44,0xd8};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    uint8_t v;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x5377u && cpu->pc<=0x537bu;
    if (!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x5377 : 0x52fd;
    unsigned off=(uint16_t)(cpu->pc-base),depth=off==3u ? 1u : 0u;
    unsigned outer=jp ? 8u : 7u;
    if (regional && dir_frame(b,cpu->sp,depth,jp ? 0x534e : 0x52d8) &&
        dir_frame(b,cpu->sp,depth+(jp ? 3u : 2u),jp ? 0x56ac : 0x5632) &&
        dir_frame(b,cpu->sp,depth+outer,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,depth+outer+2u,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,cpu->sp,depth+outer+4u,jp)) {
        /* Foreground geometry caller. */
    } else if (regional && dir_frame(b,cpu->sp,depth+(jp ? 3u : 2u),jp ? 0x5308 : 0x5292)) {
        CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x534e : 0x52d8) &&
            loaded_record_stack(b,cpu->sp,depth+(jp ? 5u : 4u),jp));
    } else if (regional) {
        CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x534e : 0x52d8) &&
            dir_frame(b,cpu->sp,depth+(jp ? 3u : 2u),jp ? 0x56ac : 0x5632) &&
            dir_frame(b,cpu->sp,depth+outer,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,depth+outer+2u,jp ? 0x555b : 0x54e1) &&
            dir_frame(b,cpu->sp,depth+outer+4u,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,depth+outer+8u,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,depth+outer+14u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+outer+18u,jp ? 0x5729 : 0x56af));
    } else {
    CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x534e : 0x52d8) &&
        dir_frame(b,cpu->sp,depth+(jp ? 3u : 2u),jp ? 0x56ac : 0x5632) &&
        dir_frame(b,cpu->sp,depth+outer,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,depth+outer+2u,jp ? 0x555b : 0x54e1) &&
        dir_frame(b,cpu->sp,depth+outer+4u,jp ? 0x5950 : 0x58d6) &&
        dir_frame(b,cpu->sp,depth+outer+6u,jp ? 0x5918 : 0x589e) &&
        dir_frame(b,cpu->sp,depth+outer+10u,jp ? 0x575a : 0x56e0) &&
        dir_frame(b,cpu->sp,depth+outer+14u,0x8326) &&
        dir_frame(b,cpu->sp,depth+outer+16u,0x8023) &&
        dir_frame(b,cpu->sp,depth+outer+18u,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: CHECK(READ(0x2010,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: CHECK(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 3: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+5u-0x28u); n=8; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Fill the live rows using the source bit stream and indexed destination. */
static TheronV1LoadedEntryResult loaded_item_row_fill(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x11,0x48,0xa2,0x03,0xda,0xb5,0x14,0xa8,0x46,0x11,
        0x90,0x04,0xa9,0xff,0x80,0x01,0x62,0xa2,0x08,0x91,0x04,0xc8,0xc8,0xca,
        0xd0,0xf9,0xfa,0xca,0x10,0xe6,0x68,0x85,0x11,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x5354u && cpu->pc<=0x5376u;
    if (!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x5354 : 0x52da;
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned depth=off>=32u ? 0u : off>=28u ? 1u : off>=6u ? 2u : off>=3u ? 1u : 0u;
    unsigned outer=jp ? 6u : 5u;
    if (regional && dir_frame(b,cpu->sp,depth,jp ? 0x537b : 0x5301) &&
        dir_frame(b,cpu->sp,depth+3u,jp ? 0x534e : 0x52d8) &&
        dir_frame(b,cpu->sp,depth+outer,jp ? 0x56ac : 0x5632) &&
        dir_frame(b,cpu->sp,depth+outer+5u,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,depth+outer+7u,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,cpu->sp,depth+outer+9u,jp)) {
        /* Foreground geometry caller. */
    } else if (regional && dir_frame(b,cpu->sp,depth+(jp ? 6u : 5u),jp ? 0x5308 : 0x5292)) {
        CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x537b : 0x5301) &&
            dir_frame(b,cpu->sp,depth+3u,jp ? 0x534e : 0x52d8) &&
            loaded_record_stack(b,cpu->sp,depth+(jp ? 8u : 7u),jp));
    } else if (regional) {
        CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x537b : 0x5301) &&
            dir_frame(b,cpu->sp,depth+3u,jp ? 0x534e : 0x52d8) &&
            dir_frame(b,cpu->sp,depth+outer,jp ? 0x56ac : 0x5632) &&
            dir_frame(b,cpu->sp,depth+outer+5u,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,depth+outer+7u,jp ? 0x555b : 0x54e1) &&
            dir_frame(b,cpu->sp,depth+outer+9u,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,depth+outer+13u,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,depth+outer+19u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+outer+23u,jp ? 0x5729 : 0x56af));
    } else {
    CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x537b : 0x5301) &&
        dir_frame(b,cpu->sp,depth+3u,jp ? 0x534e : 0x52d8) &&
        dir_frame(b,cpu->sp,depth+outer,jp ? 0x56ac : 0x5632) &&
        dir_frame(b,cpu->sp,depth+outer+5u,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,depth+outer+7u,jp ? 0x555b : 0x54e1) &&
        dir_frame(b,cpu->sp,depth+outer+9u,jp ? 0x5950 : 0x58d6) &&
        dir_frame(b,cpu->sp,depth+outer+11u,jp ? 0x5918 : 0x589e) &&
        dir_frame(b,cpu->sp,depth+outer+15u,jp ? 0x575a : 0x56e0) &&
        dir_frame(b,cpu->sp,depth+outer+19u,0x8326) &&
        dir_frame(b,cpu->sp,depth+outer+21u,0x8023) &&
        dir_frame(b,cpu->sp,depth+outer+23u,0x4013));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: CHECK(READ(0x2011,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: CHECK(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 3: c.x=3; nz(&c,c.x); c.pc+=2; n=2; break;
    case 5: CHECK(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 6: CHECK(READ((uint16_t)(0x2000u+(uint8_t)(0x14u+c.x)),&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 9: CHECK(READ(0x2011,&v)); c.p=(uint8_t)((c.p&~1u)|(v&1u));
        v>>=1; CHECK(WRITE(0x2011,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 11: c.pc=(uint16_t)(base+((c.p&1u) ? 13u : 17u)); n=(c.p&1u) ? 2 : 4; break;
    case 13: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 15: c.pc=(uint16_t)(base+18u); n=4; break;
    case 17: c.a=0; ++c.pc; n=2; break;
    case 18: c.x=8; nz(&c,c.x); c.pc+=2; n=2; break;
    case 20: CHECK(READ(0x2004,&lo) && READ(0x2005,&hi) &&
        WRITE((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a)); c.pc+=2; n=7; break;
    case 22: case 23: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 24: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 25: c.pc=(uint16_t)(base+((c.p&2u) ? 27u : 20u)); n=(c.p&2u) ? 2 : 4; break;
    case 27: CHECK(dir_pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
    case 28: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 29: c.pc=(uint16_t)(base+((c.p&0x80u) ? 31u : 5u)); n=(c.p&0x80u) ? 2 : 4; break;
    case 31: CHECK(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 32: CHECK(WRITE(0x2011,c.a)); c.pc+=2; n=4; break;
    case 34: CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Compose the live bit planes into the destination row. */
static TheronV1LoadedEntryResult loaded_item_plane(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa2,0x03,0xda,0x46,0x10,0x90,0x06,0xa9,0xff,0x85,
        0x0e,0x80,0x02,0x64,0x0e,0xb5,0x14,0xaa,0xc2,0xa9,0x08,0x48,0xb1,0x00,
        0xc8,0xc8,0x02,0x46,0x0e,0x90,0x06,0x11,0x04,0x91,0x04,0x80,0x06,
        0x49,0xff,0x31,0x04,0x91,0x04,0x02,0xe8,0xe8,0x68,0x3a,0xd0,0xe3,
        0xfa,0xca,0x10,0xcc};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x537cu && cpu->pc<=0x53b0u;
    if (!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x537c : 0x5302;
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned depth=off>=51u ? 0u : off>=47u ? 1u : off>=22u ? 2u :
        off>=3u ? 1u : 0u;
    unsigned outer=jp ? 9u : 8u;
    if (regional && dir_frame(b,cpu->sp,depth+1u,jp ? 0x534e : 0x52d8) &&
        dir_frame(b,cpu->sp,depth+(jp ? 4u : 3u),jp ? 0x56ac : 0x5632) &&
        dir_frame(b,cpu->sp,depth+outer,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,depth+outer+2u,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,cpu->sp,depth+outer+4u,jp)) {
        /* Foreground geometry caller. */
    } else if (regional && dir_frame(b,cpu->sp,depth+(jp ? 4u : 3u),jp ? 0x5308 : 0x5292)) {
        CHECK(dir_frame(b,cpu->sp,depth+1u,jp ? 0x534e : 0x52d8) &&
            loaded_record_stack(b,cpu->sp,depth+(jp ? 6u : 5u),jp));
    } else if (regional) {
        CHECK(dir_frame(b,cpu->sp,depth+1u,jp ? 0x534e : 0x52d8) &&
            dir_frame(b,cpu->sp,depth+(jp ? 4u : 3u),jp ? 0x56ac : 0x5632) &&
            dir_frame(b,cpu->sp,depth+outer,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,depth+outer+2u,jp ? 0x555b : 0x54e1) &&
            dir_frame(b,cpu->sp,depth+outer+4u,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,depth+outer+8u,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,depth+outer+14u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+outer+18u,jp ? 0x5729 : 0x56af));
    } else {
    CHECK(dir_frame(b,cpu->sp,depth+1u,jp ? 0x534e : 0x52d8) &&
        dir_frame(b,cpu->sp,depth+(jp ? 4u : 3u),jp ? 0x56ac : 0x5632) &&
        dir_frame(b,cpu->sp,depth+(jp ? 9u : 8u),jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,depth+(jp ? 11u : 10u),jp ? 0x555b : 0x54e1));
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: c.x=3; nz(&c,c.x); c.pc+=2; n=2; break;
    case 2: CHECK(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 3: case 27: {
        uint16_t a=off==3 ? 0x2010 : 0x200e;
        CHECK(READ(a,&v)); c.p=(uint8_t)((c.p&~1u)|(v&1u)); v>>=1;
        CHECK(WRITE(a,v)); nz(&c,v); c.pc+=2; n=6; break;
    }
    case 5: case 29: c.pc=(uint16_t)(base+(off==5 ? ((c.p&1u) ? 7u : 13u) :
        ((c.p&1u) ? 31u : 37u))); n=(c.p&1u) ? 2 : 4; break;
    case 7: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 9: CHECK(WRITE(0x200e,c.a)); c.pc+=2; n=4; break;
    case 11: c.pc=(uint16_t)(base+15u); n=4; break;
    case 13: CHECK(WRITE(0x200e,0)); c.pc+=2; n=4; break;
    case 15: CHECK(READ((uint16_t)(0x2000u+(uint8_t)(0x14u+c.x)),&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 17: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 18: c.y=0; ++c.pc; n=2; break;
    case 19: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
    case 21: CHECK(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 22: CHECK(READ(0x2000,&lo) && READ(0x2001,&hi) &&
        READ((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 24: case 25: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 44: case 45: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 26: case 43: v=c.x; c.x=c.y; c.y=v; ++c.pc; n=3; break;
    case 31: case 39: {
        CHECK(READ(0x2004,&lo) && READ(0x2005,&hi) &&
            READ((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&v));
        c.a=off==31 ? (uint8_t)(c.a|v) : (uint8_t)(c.a&v);
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 33: case 41:
        CHECK(READ(0x2004,&lo) && READ(0x2005,&hi) &&
            WRITE((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a)); c.pc+=2; n=7; break;
    case 35: c.pc=(uint16_t)(base+43u); n=4; break;
    case 37: c.a^=0xffu; nz(&c,c.a); c.pc+=2; n=2; break;
    case 46: CHECK(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 47: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 48: c.pc=(uint16_t)(base+((c.p&2u) ? 50u : 21u)); n=(c.p&2u) ? 2 : 4; break;
    case 50: CHECK(dir_pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
    case 51: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 52: c.pc=(uint16_t)(base+((c.p&0x80u) ? 54u : 2u)); n=(c.p&0x80u) ? 2 : 4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef WRITE
#undef READ
#undef CHECK
    return THERON_LOADED_ENTRY_STEP;
}
/* Transfer the composed row to the VDC and advance the live row pointer. */
static TheronV1LoadedEntryResult loaded_item_vdc_row(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xc6,0x5a,0x03,0x00,0xa5,0x06,0x8d,0x02,0x00,
        0xa5,0x07,0x8d,0x03,0x00,0x03,0x02,0xc2,0xa2,0x10,0x44,0x11,0x18,
        0xa5,0x06,0x69,0x10,0x85,0x06,0x90,0x02,0xe6,0x07,0x64,0x5a,0x68,0x85,0x10,0x60};
    static const uint8_t transfer[]={0xb1,0x04,0xc8,0x8d,0x02,0x00,0xb1,0x04,0xc8,
        0x8d,0x03,0x00,0xca,0xd0,0xf1,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x53b2u && cpu->pc<=0x53e7u;
    if (!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x53b2 : 0x5338;
    unsigned off=(uint16_t)(cpu->pc-base);
    bool inner=off>=38u && off<38u+sizeof transfer;
    CHECK(!inner || dir_frame(b,cpu->sp,0,(uint16_t)(base+20u)));
    unsigned depth=inner ? 2u : 0u;
    unsigned outer=jp ? 3u : 2u;
    unsigned record_row=depth+(off<35u || inner ? 1u : 0u);
    unsigned row=depth+(off<35u || inner ? 1u : 0u);
    if (regional && dir_frame(b,cpu->sp,row,jp ? 0x534e : 0x52d8) &&
        dir_frame(b,cpu->sp,row+outer,jp ? 0x56ac : 0x5632) &&
        dir_frame(b,cpu->sp,row+outer+5u,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,row+outer+7u,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,cpu->sp,row+outer+9u,jp)) {
        /* Foreground geometry caller. */
    } else if (regional && dir_frame(b,cpu->sp,record_row+(jp ? 3u : 2u),jp ? 0x5308 : 0x5292) &&
        loaded_record_stack(b,cpu->sp,record_row+(jp ? 5u : 4u),jp)) {
        CHECK(dir_frame(b,cpu->sp,record_row,jp ? 0x534e : 0x52d8));
    } else if (regional) {
        CHECK(dir_frame(b,cpu->sp,row,jp ? 0x534e : 0x52d8) &&
            dir_frame(b,cpu->sp,row+outer,jp ? 0x56ac : 0x5632) &&
            dir_frame(b,cpu->sp,row+outer+5u,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,row+outer+7u,jp ? 0x555b : 0x54e1) &&
            dir_frame(b,cpu->sp,row+outer+9u,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,row+outer+13u,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,row+outer+19u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,row+outer+23u,jp ? 0x5729 : 0x56af));
    } else {
    if (off<35u || inner) {
        CHECK(dir_frame(b,cpu->sp,depth+1u,jp ? 0x534e : 0x52d8) &&
            dir_frame(b,cpu->sp,depth+outer+1u,jp ? 0x56ac : 0x5632) &&
            dir_frame(b,cpu->sp,depth+outer+6u,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,depth+outer+8u,jp ? 0x555b : 0x54e1));
    } else {
        CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x534e : 0x52d8) &&
            dir_frame(b,cpu->sp,depth+outer,jp ? 0x56ac : 0x5632) &&
            dir_frame(b,cpu->sp,depth+outer+5u,jp ? 0x5598 : 0x551e));
    }
    }
    CHECK(loaded_cd_code_matches(b,base,code,sizeof code));
    CHECK(loaded_cd_code_matches(b,(uint16_t)(base+38u),transfer,sizeof transfer));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (inner) {
        switch (off-38u) {
        case 0: case 6: CHECK(READ(0x2004,&lo) && READ(0x2005,&hi) &&
            READ((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 2: case 8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 3: case 9: CHECK(WRITE(off==41u ? 2 : 3,c.a)); c.pc+=3; n=6; break;
        case 12: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 13: c.pc=(uint16_t)(base+((c.p&2u) ? 53u : 38u)); n=(c.p&2u) ? 2 : 4; break;
        case 15: CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
    } else switch (off) {
    case 0: CHECK(READ(0x205a,&v)); --v; CHECK(WRITE(0x205a,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 2: case 14: CHECK(WRITE(0,off==2 ? 0 : 2)); c.pc+=2; n=4; break;
    case 4: case 9: case 22: CHECK(READ(off==9 ? 0x2007 : 0x2006,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 6: case 11: CHECK(WRITE(off==6 ? 2 : 3,c.a)); c.pc+=3; n=6; break;
    case 16: c.y=0; ++c.pc; n=2; break;
    case 17: c.x=16; nz(&c,c.x); c.pc+=2; n=2; break;
    case 19: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+38u); n=8; break;
    }
    case 21: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 24: adc(&c,0x10); c.pc+=2; n=2; break;
    case 26: CHECK(WRITE(0x2006,c.a)); c.pc+=2; n=4; break;
    case 28: c.pc=(uint16_t)(base+((c.p&1u) ? 30u : 32u)); n=(c.p&1u) ? 2 : 4; break;
    case 30: CHECK(READ(0x2007,&v)); ++v; CHECK(WRITE(0x2007,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 32: CHECK(WRITE(0x205a,0)); c.pc+=2; n=4; break;
    case 34: CHECK(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 35: CHECK(WRITE(0x2010,c.a)); c.pc+=2; n=4; break;
    case 37: CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef WRITE
#undef READ
#undef CHECK
    return THERON_LOADED_ENTRY_STEP;
}
/* Restore the row index and return through the live caller frame. */
static TheronV1LoadedEntryResult loaded_item_row_return(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xfa,0xca,0x10,0xeb,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    uint8_t v,lo,hi;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x534fu && cpu->pc<=0x5353u;
    if (!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x534f : 0x52d9;
    unsigned off=(uint16_t)(cpu->pc-base),depth=jp && off==0 ? 1u : 0u;
    if (regional && dir_frame(b,cpu->sp,depth,jp ? 0x5308 : 0x5292) &&
        loaded_record_stack(b,cpu->sp,depth+2u,jp)) {
        /* Return to the live record caller. */
    } else if (regional && dir_frame(b,cpu->sp,depth,jp ? 0x56ac : 0x5632) &&
        dir_frame(b,cpu->sp,depth+5u,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,depth+7u,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,cpu->sp,depth+9u,jp)) {
        /* Return to the live foreground row caller. */
    } else if (regional) {
        CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x56ac : 0x5632) &&
            dir_frame(b,cpu->sp,depth+5u,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,depth+7u,jp ? 0x555b : 0x54e1) &&
            dir_frame(b,cpu->sp,depth+9u,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,depth+13u,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,depth+19u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+23u,jp ? 0x5729 : 0x56af));
    } else {
    CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x56ac : 0x5632) &&
        dir_frame(b,cpu->sp,depth+5u,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,depth+7u,jp ? 0x555b : 0x54e1));
    }
    if (jp) {
        for (unsigned j=0;j<sizeof code;j++) CHECK(READ((uint16_t)(base+j),&v) && v==code[j]);
    } else CHECK(READ(base,&v) && v==0x60);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (jp && off==0) { CHECK(dir_pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; }
    else if (jp && off==1) { --c.x; nz(&c,c.x); ++c.pc; n=2; }
    else if (jp && off==2) { c.pc=(c.p&0x80u) ? (uint16_t)(base+4u) : (uint16_t)(base-0x11u);
        n=(c.p&0x80u) ? 2 : 4; }
    else if ((!jp && off==0) || (jp && off==4)) {
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Advance the source row pointers and restore the saved live registers. */
static TheronV1LoadedEntryResult loaded_item_advance_row(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x18,0xad,0xd7,0x4f,0x69,0x10,0x8d,0xd7,0x4f,
        0x90,0x03,0xee,0xd8,0x4f,0x68,0x85,0x01,0x68,0x85,0x00,0xfa,0x18,
        0xa5,0x00,0x69,0x08,0x85,0x00,0x90,0x02,0xe6,0x01,0xca,0xd0,0xcd,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t v;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x56adu && cpu->pc<=0x56d0u;
    if (!regional) { CHECK(loaded_item_region(b,&v) && (v==0x57 || v==0x27)); jp=v==0x57; }
    uint16_t base=jp ? 0x56ad : 0x5633;
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned depth=off>=21u ? 0u : off>=18u ? 1u : off>=15u ? 2u : 3u;
    if (regional && dir_frame(b,cpu->sp,depth,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,depth+2u,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,cpu->sp,depth+4u,jp)) {
        /* Advance the foreground row caller. */
    } else if (regional) {
        CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x5598 : 0x551e) &&
            dir_frame(b,cpu->sp,depth+2u,jp ? 0x555b : 0x54e1) &&
            dir_frame(b,cpu->sp,depth+4u,jp ? 0x58f1 : 0x5877) &&
            dir_frame(b,cpu->sp,depth+8u,jp ? 0x585d : 0x57e3) &&
            dir_frame(b,cpu->sp,depth+14u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+18u,jp ? 0x5729 : 0x56af));
    } else {
    CHECK(dir_frame(b,cpu->sp,depth,jp ? 0x5598 : 0x551e) &&
        dir_frame(b,cpu->sp,depth+2u,jp ? 0x555b : 0x54e1) &&
        dir_frame(b,cpu->sp,depth+4u,jp ? 0x5950 : 0x58d6) &&
        dir_frame(b,cpu->sp,depth+6u,jp ? 0x5918 : 0x589e));
    }
    for (unsigned j=0;j<sizeof code;j++) CHECK(READ((uint16_t)(base+j),&v) && v==code[j]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: case 21: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 1: CHECK(READ(0x4fd7,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 4: adc(&c,0x10); c.pc+=2; n=2; break;
    case 6: CHECK(WRITE(0x4fd7,c.a)); c.pc+=3; n=5; break;
    case 9: case 28: c.pc=(uint16_t)(base+((c.p&1u) ? off+2u : off+5u));
        n=(c.p&1u) ? 2 : 4; break;
    case 11: case 30: {
        uint16_t a=off==11 ? 0x4fd8 : 0x2001;
        CHECK(READ(a,&v)); ++v; CHECK(WRITE(a,v)); nz(&c,v); c.pc+=off==11 ? 3 : 2; n=6; break;
    }
    case 14: case 17: CHECK(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 15: case 18: CHECK(WRITE(off==15 ? 0x2001 : 0x2000,c.a)); c.pc+=2; n=4; break;
    case 20: CHECK(dir_pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
    case 22: CHECK(READ(0x2000,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 24: adc(&c,8); c.pc+=2; n=2; break;
    case 26: CHECK(WRITE(0x2000,c.a)); c.pc+=2; n=4; break;
    case 32: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef WRITE
#undef READ
#undef CHECK
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Finish the source row loop using the live decrement flags and return frame. */
static TheronV1LoadedEntryResult loaded_item_row_branch(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint8_t region,op,disp,lo,hi;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x56ceu && cpu->pc<=0x56d0u;
    if (!regional) {
        if (!loaded_item_region(b,&region) ||
            (region!=0x57 && region!=0x27)) return THERON_LOADED_ENTRY_INVALID;
        jp=region==0x57;
    }
    uint16_t branch=jp ? 0x56ce : 0x5654;
    if ((cpu->pc!=branch && cpu->pc!=branch+2u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x5598 : 0x551e)) return THERON_LOADED_ENTRY_INVALID;
    if (regional && dir_frame(b,cpu->sp,2,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,cpu->sp,4u,jp)) {
        /* Foreground row loop, with the live selector caller. */
    } else if (regional) {
        if (!dir_frame(b,cpu->sp,2,jp ? 0x555b : 0x54e1) ||
            !dir_frame(b,cpu->sp,4,jp ? 0x58f1 : 0x5877) ||
            !dir_frame(b,cpu->sp,8,jp ? 0x585d : 0x57e3) ||
            !dir_frame(b,cpu->sp,14,jp ? 0x575a : 0x56e0) ||
            !loaded_loop_outer(b,cpu->sp,18,jp ? 0x5729 : 0x56af))
            return THERON_LOADED_ENTRY_INVALID;
    } else if (!dir_frame(b,cpu->sp,2,jp ? 0x555b : 0x54e1) ||
        !dir_frame(b,cpu->sp,4,jp ? 0x5950 : 0x58d6) ||
        !dir_frame(b,cpu->sp,6,jp ? 0x5918 : 0x589e))
        return THERON_LOADED_ENTRY_INVALID;
    if (!theron_v1_scene_cold_bus_read(b,branch,&op) || op!=0xd0 ||
        !theron_v1_scene_cold_bus_read(b,branch+1u,&disp) || disp!=0xcd ||
        !theron_v1_scene_cold_bus_read(b,branch+2u,&op) || op!=0x60)
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (c.pc==branch) {
        bool taken=(c.p&2u)==0;
        c.pc=taken ? (uint16_t)(branch+2u-(uint8_t)(256u-disp)) : (uint16_t)(branch+2u);
        n=taken ? 4u : 2u;
    } else {
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Resume the source caller and enter its next live geometry service. */
static TheronV1LoadedEntryResult loaded_item_caller(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint8_t region,v;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x5599u && cpu->pc<=0x55aau;
    if (!regional) {
        if (!loaded_item_region(b,&region) ||
            (region!=0x57 && region!=0x27)) return THERON_LOADED_ENTRY_INVALID;
        jp=region==0x57;
    }
    uint16_t base=jp ? 0x5599 : 0x551f;
    const uint8_t code[]={0x44,0x02,0x18,0x60,0xee,0x9c,0x4f,0xad,0x9d,0x4f,
        0x85,0x06,0xad,0x9e,0x4f,0x85,0x07,0x20,
        jp ? 0xc6 : 0x6d,jp ? 0x52 : 0x52};
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    bool inner=cpu->pc>=base+4u;
    unsigned depth=inner ? 2u : 0u;
    if (inner && !dir_frame(b,cpu->sp,0,(uint16_t)(base+1u)))
        return THERON_LOADED_ENTRY_INVALID;
    if (regional && dir_frame(b,cpu->sp,depth,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,cpu->sp,depth+2u,jp)) {
        /* Resume the foreground selector's row caller. */
    } else if (regional) {
        if (!dir_frame(b,cpu->sp,depth,jp ? 0x555b : 0x54e1) ||
            !dir_frame(b,cpu->sp,depth+2u,jp ? 0x58f1 : 0x5877) ||
            !dir_frame(b,cpu->sp,depth+6u,jp ? 0x585d : 0x57e3) ||
            !dir_frame(b,cpu->sp,depth+12u,jp ? 0x575a : 0x56e0) ||
            !loaded_loop_outer(b,cpu->sp,depth+16u,jp ? 0x5729 : 0x56af))
            return THERON_LOADED_ENTRY_INVALID;
    } else if (!dir_frame(b,cpu->sp,depth,jp ? 0x555b : 0x54e1) ||
        !dir_frame(b,cpu->sp,depth+2u,jp ? 0x5950 : 0x58d6) ||
        !dir_frame(b,cpu->sp,depth+4u,jp ? 0x5918 : 0x589e))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0:
        if (!push(b,&c,(uint8_t)(base>>8)) || !push(b,&c,(uint8_t)(base+1u)))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=base+4u; n=8; break;
    case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 3:
        if (!dir_pop(b,&c,&v) || !dir_pop(b,&c,&region)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((v|((uint16_t)region<<8))+1u); n=7; break;
    case 4:
        if (!theron_v1_scene_cold_bus_read(b,0x4f9c,&v)) return THERON_LOADED_ENTRY_INVALID;
        ++v;
        if (!theron_v1_scene_cold_bus_write(b,0x4f9c,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=3; n=6; break;
    case 7: case 12:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4f9du+(c.pc==base+12u)),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 10: case 15:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==base+10u ? 0x2006 : 0x2007,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 17: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=jp ? 0x52c6 : 0x526d; n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Scale the live field through the shared helper and shift its result. */
static TheronV1LoadedEntryResult loaded_item_row_service(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint8_t region,v,lo,hi;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x52c6u && cpu->pc<=0x52d8u;
    if (!regional) {
        if (!loaded_item_region(b,&region) ||
            (region!=0x57 && region!=0x27)) return THERON_LOADED_ENTRY_INVALID;
        jp=region==0x57;
    }
    uint16_t base=jp ? 0x52c6 : 0x526d, target=jp ? 0x5237 : 0x51f9;
    const uint8_t code[]={0x20,(uint8_t)target,(uint8_t)(target>>8),0xa2,0x04,
        0x46,0x07,0x66,0x06,0xca,0xd0,0xf9,0xa5,0x07,0x09,0xf0,0x85,0x07,0x60};
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    bool record=regional && dir_frame(b,cpu->sp,0,jp ? 0x5284 : 0x5246);
    if (record) {
        if (!dir_frame(b,cpu->sp,2,jp ? 0x5103 : 0x50d1) ||
            !dir_frame(b,cpu->sp,8,jp ? 0x505c : 0x5052) ||
            !loaded_loop_record_parent(b,cpu->sp,10,jp))
            return THERON_LOADED_ENTRY_INVALID;
    } else {
    if (!dir_frame(b,cpu->sp,0,jp ? 0x55ac : 0x5532) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x559a : 0x5520))
        return THERON_LOADED_ENTRY_INVALID;
    if (regional && dir_frame(b,cpu->sp,4,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,cpu->sp,6u,jp)) {
        /* Foreground selector row service. */
    } else if (regional) {
        if (!dir_frame(b,cpu->sp,4,jp ? 0x555b : 0x54e1) ||
            !dir_frame(b,cpu->sp,6,jp ? 0x58f1 : 0x5877) ||
            !dir_frame(b,cpu->sp,10,jp ? 0x585d : 0x57e3) ||
            !dir_frame(b,cpu->sp,16,jp ? 0x575a : 0x56e0) ||
            !loaded_loop_outer(b,cpu->sp,20,jp ? 0x5729 : 0x56af))
            return THERON_LOADED_ENTRY_INVALID;
    } else if (!dir_frame(b,cpu->sp,6,jp ? 0x5950 : 0x58d6) ||
        !dir_frame(b,cpu->sp,8,jp ? 0x5918 : 0x589e))
        return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0:
        if (!push(b,&c,(uint8_t)((base+2u)>>8)) || !push(b,&c,(uint8_t)(base+2u)))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=target; n=7; break;
    case 3: c.x=4; nz(&c,c.x); c.pc+=2; n=2; break;
    case 5: case 7: {
        uint16_t a=(c.pc==base+5u) ? 0x2007 : 0x2006;
        if (!theron_v1_scene_cold_bus_read(b,a,&v)) return THERON_LOADED_ENTRY_INVALID;
        lo=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(v&1u));
        v=(uint8_t)((v>>1)|((a==0x2006) ? lo<<7 : 0));
        if (!theron_v1_scene_cold_bus_write(b,a,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=2; n=6; break;
    }
    case 9: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 10: c.pc=(uint16_t)(base+((c.p&2u) ? 12u : 5u)); n=(c.p&2u) ? 2 : 4; break;
    case 12:
        if (!theron_v1_scene_cold_bus_read(b,0x2007,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 14: c.a|=0xf0; nz(&c,c.a); c.pc+=2; n=2; break;
    case 16:
        if (!theron_v1_scene_cold_bus_write(b,0x2007,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 18:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Prepare the source callback with live self-modifying operands and stack. */
static TheronV1LoadedEntryResult loaded_item_callback(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint8_t region,v;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    bool regional=b->mpr[3]==0x68, jp=cpu->pc>=0x55adu && cpu->pc<=0x55cdu;
    if (!regional) {
        if (!loaded_item_region(b,&region) ||
            (region!=0x57 && region!=0x27)) return THERON_LOADED_ENTRY_INVALID;
        jp=region==0x57;
    }
    uint16_t base=jp ? 0x55ad : 0x5533,patch=jp ? 0x5607 : 0x558d;
    const uint8_t code[]={0xad,0x8d,0x4f,0x8d,(uint8_t)patch,(uint8_t)(patch>>8),
        0xad,0x8e,0x4f,0x8d,(uint8_t)(patch+1u),(uint8_t)(patch>>8),
        0xa2,0x04,0x8e,0x8d,0x4f,0x8e,0x8e,0x4f,0xa5,0x0e,0x48,
        0xa5,0x0f,0x48,0xa5,0x06,0x48,0xa5,0x07,0x48,0x20,0x7a,0x4f};
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    unsigned depth=cpu->pc>=base+32u ? 4u : cpu->pc>=base+29u ? 3u :
        cpu->pc>=base+26u ? 2u : cpu->pc>=base+23u ? 1u : 0u;
    if (!dir_frame(b,cpu->sp,depth,jp ? 0x559a : 0x5520) ||
        !dir_frame(b,cpu->sp,depth+2u,jp ? 0x555b : 0x54e1))
        return THERON_LOADED_ENTRY_INVALID;
    if (regional && loaded_item_11_service_frame(b,cpu->sp,depth+4u,jp)) {
        /* Foreground selector callback. */
    } else if (regional) {
        if (!dir_frame(b,cpu->sp,depth+4u,jp ? 0x58f1 : 0x5877) ||
            !dir_frame(b,cpu->sp,depth+8u,jp ? 0x585d : 0x57e3) ||
            !dir_frame(b,cpu->sp,depth+14u,jp ? 0x575a : 0x56e0) ||
            !loaded_loop_outer(b,cpu->sp,depth+18u,jp ? 0x5729 : 0x56af))
            return THERON_LOADED_ENTRY_INVALID;
    } else if (!dir_frame(b,cpu->sp,depth+4u,jp ? 0x5950 : 0x58d6) ||
        !dir_frame(b,cpu->sp,depth+6u,jp ? 0x5918 : 0x589e))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: case 6:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4f8du+(c.pc==base+6u)),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 3: case 9:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(patch+(c.pc==base+9u)),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 12: c.x=4; nz(&c,c.x); c.pc+=2; n=2; break;
    case 14: case 17:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x4f8du+(c.pc==base+17u)),c.x))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 20: case 23: case 26: case 29:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u+
            (c.pc==base+20u ? 14u : c.pc==base+23u ? 15u : c.pc==base+26u ? 6u : 7u)),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 22: case 25: case 28: case 31:
        if (!push(b,&c,c.a)) return THERON_LOADED_ENTRY_INVALID;
        ++c.pc; n=3; break;
    case 32: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x4f7a; n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Execute the live RAM delay callback with its actual saved registers. */
static TheronV1LoadedEntryResult loaded_item_callback_body(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xda,0x5a,0xae,0xd4,0x4f,0xc2,0x88,0xd0,
        0xfd,0xca,0xd0,0xf9,0x7a,0xfa,0x60};
    uint8_t region,v,lo,hi;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    bool regional=b->mpr[3]==0x68;
    bool jp=false;
    bool graphics=false, direct=false, foreground=false;
    if (regional) {
        for (unsigned d=0;d<=2;d++) {
            if (dir_frame(b,cpu->sp,d,0x54f3) &&
                (loaded_item_graphics_frame(b,cpu->sp,d+4u,true) ||
                 (dir_frame(b,cpu->sp,d+4u,0x5567) && dir_frame(b,cpu->sp,d+6u,0x590d) &&
                  dir_frame(b,cpu->sp,d+10u,0x579c) && loaded_loop_outer(b,cpu->sp,d+15u,0x5729)))) {
                graphics=true; jp=true; break;
            }
            if (dir_frame(b,cpu->sp,d,0x5479) &&
                (loaded_item_graphics_frame(b,cpu->sp,d+4u,false) ||
                 (dir_frame(b,cpu->sp,d+4u,0x54ed) && dir_frame(b,cpu->sp,d+6u,0x5893) &&
                  dir_frame(b,cpu->sp,d+10u,0x5722) && loaded_loop_outer(b,cpu->sp,d+15u,0x56af)))) {
                graphics=true; jp=false; break;
            }
        }
        for (unsigned d=0;d<=2;d++) {
            if ((dir_frame(b,cpu->sp,d,0x5b4f) &&
                 dir_frame(b,cpu->sp,d+2u,0x578a) &&
                 loaded_loop_outer(b,cpu->sp,d+8u,0x5729)) ||
                (dir_frame(b,cpu->sp,d,0x5acd) &&
                 dir_frame(b,cpu->sp,d+2u,0x5710) &&
                 loaded_loop_outer(b,cpu->sp,d+8u,0x56af))) {
                direct=true;
                jp=dir_frame(b,cpu->sp,d,0x5b4f);
                break;
            }
        }
        /* The caller return is below the saved X/Y while the delay runs. */
        if (!graphics && !direct) jp=dir_frame(b,cpu->sp,0,0x55cf) || dir_frame(b,cpu->sp,1,0x55cf) ||
            dir_frame(b,cpu->sp,2,0x55cf);
    } else {
        if (!loaded_item_region(b,&region) ||
            (region!=0x57 && region!=0x27)) return THERON_LOADED_ENTRY_INVALID;
        jp=region==0x57;
    }
    bool delay=regional && !graphics &&
        (dir_frame(b,cpu->sp,0,0x5d2c) || dir_frame(b,cpu->sp,1,0x5d2c) ||
         dir_frame(b,cpu->sp,2,0x5d2c) || dir_frame(b,cpu->sp,0,0x5caa) ||
         dir_frame(b,cpu->sp,1,0x5caa) || dir_frame(b,cpu->sp,2,0x5caa));
    if (delay) {
        jp=dir_frame(b,cpu->sp,0,0x5d2c) || dir_frame(b,cpu->sp,1,0x5d2c) ||
            dir_frame(b,cpu->sp,2,0x5d2c);
    }
    unsigned off=(uint16_t)(cpu->pc-0x4f7au);
    unsigned depth=off==0 || off==14 ? 0u : off==1 || off==13 ? 1u : 2u;
    if (regional && !graphics && !direct && !delay) {
        for (unsigned j=0;j<=1;j++) {
            bool isjp=j!=0;
            if (dir_frame(b,cpu->sp,depth,isjp ? 0x55cf : 0x5555) &&
                dir_frame(b,cpu->sp,depth+6u,isjp ? 0x559a : 0x5520) &&
                dir_frame(b,cpu->sp,depth+8u,isjp ? 0x555b : 0x54e1) &&
                loaded_item_11_service_frame(b,cpu->sp,depth+10u,isjp)) {
                foreground=true; jp=isjp; break;
            }
        }
    }
    if (delay && (!dir_frame(b,cpu->sp,depth,jp ? 0x5d2c : 0x5caa) ||
        !dir_frame(b,cpu->sp,depth+3u,jp ? 0x5d15 : 0x5c93) ||
        !dir_frame(b,cpu->sp,depth+5u,jp ? 0x59e5 : 0x5963) ||
        !dir_frame(b,cpu->sp,depth+7u,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,depth+13u,jp ? 0x5729 : 0x56af)))
        return THERON_LOADED_ENTRY_INVALID;
    if (!graphics && !delay && !direct && (!dir_frame(b,cpu->sp,depth,jp ? 0x55cf : 0x5555) ||
        !dir_frame(b,cpu->sp,depth+6u,jp ? 0x559a : 0x5520) ||
        !dir_frame(b,cpu->sp,depth+8u,jp ? 0x555b : 0x54e1)))
        return THERON_LOADED_ENTRY_INVALID;
    if (direct) {
        if (!dir_frame(b,cpu->sp,depth,jp ? 0x5b4f : 0x5acd) ||
            !dir_frame(b,cpu->sp,depth+2u,jp ? 0x578a : 0x5710) ||
            !loaded_loop_outer(b,cpu->sp,depth+8u,jp ? 0x5729 : 0x56af))
            return THERON_LOADED_ENTRY_INVALID;
    } else if (delay) {
        /* Complete list delay caller frame checked above. */
    } else if (graphics) {
        /* Complete graphics caller frame checked above. */
    } else if (foreground) {
        /* Complete foreground callback frame checked above. */
    } else if (regional) {
        if (!dir_frame(b,cpu->sp,depth+10u,jp ? 0x58f1 : 0x5877) ||
            !dir_frame(b,cpu->sp,depth+14u,jp ? 0x585d : 0x57e3) ||
            !dir_frame(b,cpu->sp,depth+20u,jp ? 0x575a : 0x56e0) ||
            !loaded_loop_outer(b,cpu->sp,depth+24u,jp ? 0x5729 : 0x56af))
            return THERON_LOADED_ENTRY_INVALID;
    } else if (!dir_frame(b,cpu->sp,depth+10u,jp ? 0x5950 : 0x58d6))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4f7au+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: case 1:
        if (!push(b,&c,off==0 ? c.x : c.y)) return THERON_LOADED_ENTRY_INVALID;
        ++c.pc; n=3; break;
    case 2:
        if (!theron_v1_scene_cold_bus_read(b,0x4fd4,&c.x)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.x); c.pc+=3; n=5; break;
    case 5: c.y=0; /* CLY preserves flags. */ ++c.pc; n=2; break;
    case 6: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 7: case 10:
        c.pc=(uint16_t)((c.p&2u) ? c.pc+2u : (off==7 ? 0x4f80u : 0x4f7fu));
        n=(c.p&2u) ? 2 : 4; break;
    case 9: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 12: case 13:
        if (!dir_pop(b,&c,off==12 ? &c.y : &c.x)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,off==12 ? c.y : c.x); ++c.pc; n=4; break;
    case 14:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Follow the two source BSRs after the live delay callback. */
static TheronV1LoadedEntryResult loaded_item_callback_next(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint8_t region,op,disp;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    bool regional=b->mpr[3]==0x68;
    bool jp=cpu->pc==0x55d0u || cpu->pc==0x5609u;
    if (!regional) {
        if (!loaded_item_region(b,&region) ||
            (region!=0x57 && region!=0x27)) return THERON_LOADED_ENTRY_INVALID;
        jp=region==0x57;
    }
    uint16_t first=jp ? 0x55d0 : 0x5556, second=jp ? 0x5609 : 0x558f;
    bool nested=cpu->pc==second;
    bool resumed=nested && regional && dir_frame(b,cpu->sp,0,jp ? 0x5605 : 0x558b);
    unsigned shift=resumed ? 0u : 4u;
    unsigned head=nested ? shift+2u : 4u;
    bool foreground=regional && dir_frame(b,cpu->sp,head,jp ? 0x559a : 0x5520) &&
        dir_frame(b,cpu->sp,head+2u,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,cpu->sp,head+4u,jp);
    if ((!nested && cpu->pc!=first) ||
        (nested && !resumed && !dir_frame(b,cpu->sp,0,(uint16_t)(first+1u))) ||
        !dir_frame(b,cpu->sp,nested ? shift+2u : 4u,jp ? 0x559a : 0x5520) ||
        !dir_frame(b,cpu->sp,nested ? shift+4u : 6u,jp ? 0x555b : 0x54e1) ||
        (regional && !foreground && (!dir_frame(b,cpu->sp,nested ? shift+6u : 8u,jp ? 0x58f1 : 0x5877) ||
        !dir_frame(b,cpu->sp,nested ? shift+10u : 12u,jp ? 0x585d : 0x57e3) ||
        !dir_frame(b,cpu->sp,nested ? shift+16u : 18u,jp ? 0x575a : 0x56e0) ||
        !loaded_loop_outer(b,cpu->sp,nested ? shift+20u : 22u,jp ? 0x5729 : 0x56af))) ||
        !theron_v1_scene_cold_bus_read(b,cpu->pc,&op) || op!=0x44 ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(cpu->pc+1u),&disp) ||
        disp!=(nested ? 0x25 : 0x37)) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint16_t ret=(uint16_t)(c.pc+1u);
    if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
        return THERON_LOADED_ENTRY_INVALID;
    c.pc=(uint16_t)(ret+1u+disp);
    *cpu=c; *cycles=8; return THERON_LOADED_ENTRY_STEP;
}
/* Save the live arguments and enter the nested source service. */
static TheronV1LoadedEntryResult loaded_item_callback_dispatch(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint8_t region,v,lo,hi;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    bool regional=b->mpr[3]==0x68;
    bool jp=(cpu->pc>=0x5630u && cpu->pc<=0x563cu) ||
        (cpu->pc>=0x5670u && cpu->pc<=0x5672u);
    if (!regional) {
        if (!loaded_item_region(b,&region) ||
            (region!=0x57 && region!=0x27)) return THERON_LOADED_ENTRY_INVALID;
        jp=region==0x57;
    }
    uint16_t base=jp ? 0x5630 : 0x55b6, sub=jp ? 0x5670 : 0x55f6;
    const uint8_t code[]={0xa5,0x06,0x48,0xa5,0x07,0x48,0xa5,0x0e,0x48,
        0xa5,0x0f,0x48,0x44,0x32};
    const uint8_t body[]={0xc6,0x5a,0x20,jp ? 0x1a : 0xa0,0x55 - (jp ? 0 : 1)};
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof body;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(sub+j),&v) || v!=body[j])
            return THERON_LOADED_ENTRY_INVALID;
    bool inner=cpu->pc==sub || cpu->pc==sub+2u;
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned depth=inner ? 6u : off>=12u ? 4u : off>=9u ? 3u : off>=6u ? 2u : off>=3u ? 1u : 0u;
    bool nested=inner && dir_frame(b,cpu->sp,0,jp ? 0x565b : 0x55e1);
    unsigned foreground_tail=nested ? 8u : inner ? 6u : depth;
    unsigned foreground_extra=dir_tail_extra(b,cpu->sp,foreground_tail,jp);
    bool foreground=regional &&
        (!nested || dir_frame(b,cpu->sp,2,jp ? 0x5648 : 0x55ce)) &&
        (!inner || nested || dir_frame(b,cpu->sp,0,(uint16_t)(base+13u))) &&
        dir_tail_frame(b,cpu->sp,foreground_tail,jp) &&
        dir_callback_parent_frame(b,cpu->sp,foreground_tail,jp) &&
        dir_frame(b,cpu->sp,foreground_tail+8u+foreground_extra,jp ? 0x559a : 0x5520) &&
        dir_frame(b,cpu->sp,foreground_tail+10u+foreground_extra,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,cpu->sp,foreground_tail+12u+foreground_extra,jp);
    if (foreground) {
        /* Foreground callback dispatch and saved source arguments. */
    } else if (regional) {
        unsigned tail=nested ? 8u : depth;
        unsigned extra=dir_tail_extra(b,cpu->sp,tail,jp);
        if ((nested && !dir_frame(b,cpu->sp,2,jp ? 0x5648 : 0x55ce)) ||
            (!nested && inner && !dir_frame(b,cpu->sp,0,(uint16_t)(base+13u))) ||
            !dir_tail_frame(b,cpu->sp,tail,jp) ||
            !dir_callback_parent_frame(b,cpu->sp,tail,jp) ||
            !dir_frame(b,cpu->sp,tail+8u+extra,jp ? 0x559a : 0x5520) ||
            !dir_frame(b,cpu->sp,tail+10u+extra,jp ? 0x555b : 0x54e1) ||
            !dir_frame(b,cpu->sp,tail+12u+extra,jp ? 0x58f1 : 0x5877) ||
            !dir_frame(b,cpu->sp,tail+16u+extra,jp ? 0x585d : 0x57e3) ||
            !dir_frame(b,cpu->sp,tail+22u+extra,jp ? 0x575a : 0x56e0) ||
            !loaded_loop_outer(b,cpu->sp,tail+26u+extra,jp ? 0x5729 : 0x56af))
            return THERON_LOADED_ENTRY_INVALID;
    } else if (nested) {
        if (!dir_frame(b,cpu->sp,2,jp ? 0x5648 : 0x55ce) ||
            !dir_tail_frame(b,cpu->sp,8,jp) ||
            !dir_callback_parent_frame(b,cpu->sp,8,jp) ||
            !dir_frame(b,cpu->sp,16u+dir_tail_extra(b,cpu->sp,8,jp),jp ? 0x559a : 0x5520))
            return THERON_LOADED_ENTRY_INVALID;
    } else if ((inner && !dir_frame(b,cpu->sp,0,(uint16_t)(base+13u))) ||
        !dir_tail_frame(b,cpu->sp,depth,jp) ||
        !dir_callback_parent_frame(b,cpu->sp,depth,jp) ||
        !dir_frame(b,cpu->sp,depth+8u+dir_tail_extra(b,cpu->sp,depth,jp),jp ? 0x559a : 0x5520))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (inner) {
        if (c.pc==sub) {
            if (!theron_v1_scene_cold_bus_read(b,0x205a,&v)) return THERON_LOADED_ENTRY_INVALID;
            --v;
            if (!theron_v1_scene_cold_bus_write(b,0x205a,v)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,v); c.pc+=2; n=6;
        } else {
            if (!push(b,&c,(uint8_t)((sub+4u)>>8)) || !push(b,&c,(uint8_t)(sub+4u)))
                return THERON_LOADED_ENTRY_INVALID;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(sub+3u),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(sub+4u),&hi))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7;
        }
    } else switch (off) {
    case 0: case 3: case 6: case 9:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u+
            (off==0 ? 6u : off==3 ? 7u : off==6 ? 14u : 15u)),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: case 5: case 8: case 11:
        if (!push(b,&c,c.a)) return THERON_LOADED_ENTRY_INVALID;
        ++c.pc; n=3; break;
    case 12:
        if (!push(b,&c,(uint8_t)((base+13u)>>8)) || !push(b,&c,(uint8_t)(base+13u)))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=sub; n=8; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* $5672/$55F8 calls the VDC address writer. ST0 uses the
 * dedicated VDC port, while the two absolute stores use the mapped bus. */
static TheronV1LoadedEntryResult loaded_item_vdc_callback(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0x03,0x00,0xa5,0x0e,0x8d,0x02,0x00,
        0xa5,0x0f,0x8d,0x03,0x00,0x03,0x02,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !b->storage.write_other ||
        !((dir_frame(b,cpu->sp,0,jp ? 0x5502 : 0x5488) &&
           dir_frame(b,cpu->sp,3,jp ? 0x54f5 : 0x547b) &&
           loaded_item_graphics_frame(b,cpu->sp,7,jp)) ||
          dir_frame(b,cpu->sp,0,jp ? 0x5674 : 0x55fa) ||
          (dir_frame(b,cpu->sp,0,jp ? 0x529d : 0x5251) &&
           dir_frame(b,cpu->sp,2,jp ? 0x528f : 0x524a) &&
           dir_frame(b,cpu->sp,4,jp ? 0x5103 : 0x50d1) &&
           dir_frame(b,cpu->sp,10,jp ? 0x505c : 0x5052) &&
           loaded_loop_record_parent(b,cpu->sp,12,jp))))
        return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x551a : 0x54a0;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0: case 12:
        if (!b->storage.write_other(b->storage.other_context,0x1fe000u,
                (uint16_t)(c.pc-base)==0 ? 0 : 2))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 2: case 7:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)((uint16_t)0x2000u|
                ((uint16_t)(c.pc-base)==2 ? 0x0eu : 0x0fu)),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 4: case 9:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)((uint16_t)(c.pc-base)==4 ? 2 : 3),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        /* Absolute VDC stores steal one HuC6280 I/O cycle. */
        c.pc+=3; n=6; break;
    case 14:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
            return THERON_LOADED_ENTRY_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* Return from the VDC callback to the BSR at $5675/$55FB.
 * The following helper writes the saved VRAM address to the data ports. */
static TheronV1LoadedEntryResult loaded_item_vdc_tail(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0x44,0x03,0x64,0x5a,0x60,0xa5,0x06,
        0x8d,0x02,0x00,0xa5,0x07,0x8d,0x03,0x00,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    uint16_t base=jp ? 0x5675 : 0x55fb;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base),n=0;
    bool inner=off>=5u;
    bool record=inner && dir_frame(b,c.sp,0,jp ? 0x52a2 : 0x5254) &&
        dir_frame(b,c.sp,2,jp ? 0x528f : 0x524a) &&
        dir_frame(b,c.sp,4,jp ? 0x5103 : 0x50d1) &&
        dir_frame(b,c.sp,10,jp ? 0x505c : 0x5052) &&
        loaded_loop_record_parent(b,c.sp,12,jp);
    if (!record && ((inner && !dir_frame(b,c.sp,0,(uint16_t)(base+1u))) ||
        !(dir_frame(b,c.sp,inner ? 2u : 0u,jp ? 0x563d : 0x55c3) ||
          dir_frame(b,c.sp,inner ? 2u : 0u,jp ? 0x564c : 0x55d2) ||
          dir_frame(b,c.sp,inner ? 2u : 0u,jp ? 0x565b : 0x55e1))))
        return THERON_LOADED_ENTRY_INVALID;
    switch (off) {
    case 0:
        if (!push(b,&c,(uint8_t)((base+1u)>>8)) || !push(b,&c,(uint8_t)(base+1u)))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=base+5u; n=8; break;
    case 2:
        if (!theron_v1_scene_cold_bus_write(b,0x205a,0)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 5: case 10:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(off==5 ? 0x2006 : 0x2007),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 7: case 12:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(off==7 ? 2 : 3),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        /* Absolute VDC stores steal one HuC6280 I/O cycle. */
        c.pc+=3; n=6; break;
    case 4: case 15:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
            return THERON_LOADED_ENTRY_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* First row advance after the nested tile/VDC callback returns. */
static TheronV1LoadedEntryResult loaded_item_row_advance(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x560b : 0x5591, row=jp ? 0x5251 : 0x5213;
    uint16_t inc=(uint16_t)(base+25u);
    uint8_t v,lo,hi;
    static const uint8_t row_code[]={0x18,0xa5,0x0e,0x69,0x40,0x85,0x0e,0x90,0x02,0xe6,0x0f,0x60};
    static const uint8_t inc_code[]={0x18,0xa5,0x06,0x69,0x03,0x85,0x06,0x90,0x02,0xe6,0x07,0x60};
    uint8_t main_code[]={0x20,(uint8_t)row,(uint8_t)(row>>8),0x44,0x14,
        0xae,0x8e,0x4f,0xca,0xca,0xda,0x44,0x18,0x20,(uint8_t)row,
        (uint8_t)(row>>8),0xfa,0xca,0xd0,0xf6,0x44,0x03,0x44,0x0d,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof main_code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=main_code[j])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof row_code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(row+j),&v) || v!=row_code[j])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof inc_code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(inc+j),&v) || v!=inc_code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n,depth=0;
    if (c.pc>=row && c.pc<=row+11u) {
        if (dir_frame(b,c.sp,0,(uint16_t)(base+2u))) depth=2;
        else if (dir_frame(b,c.sp,0,(uint16_t)(base+15u))) depth=3;
        else return THERON_LOADED_ENTRY_INVALID;
    } else if (c.pc>=inc && c.pc<=inc+11u) {
        if (!dir_frame(b,c.sp,0,(uint16_t)(base+4u))) return THERON_LOADED_ENTRY_INVALID;
        depth=2;
    } else if (c.pc<base || c.pc>base+19u) return THERON_LOADED_ENTRY_INVALID;
    else if (c.pc==base+11u || c.pc==base+13u || c.pc==base+16u) depth=1;
    bool resumed=dir_frame(b,c.sp,depth,jp ? 0x5605 : 0x558b);
    unsigned shift=resumed ? (unsigned)-4 : 0u;
    bool foreground=b->mpr[3]==0x68 &&
        dir_frame(b,c.sp,depth+8u+shift,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,c.sp,depth+10u+shift,jp);
    if ((!resumed && !dir_frame(b,c.sp,depth,jp ? 0x55d1 : 0x5557)) ||
        !dir_frame(b,c.sp,depth+6u+shift,jp ? 0x559a : 0x5520) ||
        (b->mpr[3]==0x68 && !foreground && (!dir_frame(b,c.sp,depth+8u+shift,jp ? 0x555b : 0x54e1) ||
         !dir_frame(b,c.sp,depth+10u+shift,jp ? 0x58f1 : 0x5877) ||
         !dir_frame(b,c.sp,depth+14u+shift,jp ? 0x585d : 0x57e3) ||
         !dir_frame(b,c.sp,depth+20u+shift,jp ? 0x575a : 0x56e0) ||
         !loaded_loop_outer(b,c.sp,depth+24u+shift,jp ? 0x5729 : 0x56af))))
        return THERON_LOADED_ENTRY_INVALID;
    if ((c.pc>=row && c.pc<=row+11u) || (c.pc>=inc && c.pc<=inc+11u)) {
        uint16_t f=c.pc>=row && c.pc<=row+11u ? row : inc;
        uint16_t zp=f==row ? 0x200e : 0x2006;
        switch ((unsigned)(c.pc-f)) {
        case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 1:
            if (!theron_v1_scene_cold_bus_read(b,zp,&c.a)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 3: adc(&c,f==row ? 0x40 : 3); c.pc+=2; n=2; break;
        case 5:
            if (!theron_v1_scene_cold_bus_write(b,zp,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=4; break;
        case 7: c.pc+=(c.p&1u) ? 2u : 4u; n=(c.p&1u) ? 2 : 4; break;
        case 9:
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(zp+1u),&v))
                return THERON_LOADED_ENTRY_INVALID;
            ++v;
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(zp+1u),v))
                return THERON_LOADED_ENTRY_INVALID;
            nz(&c,v); c.pc+=2; n=6; break;
        case 11:
            if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
    } else switch ((unsigned)(c.pc-base)) {
    case 0: case 3: case 11: case 13: {
        uint16_t ret=(uint16_t)(c.pc+(c.pc==base || c.pc==base+13u ? 2u : 1u));
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=c.pc==base || c.pc==base+13u ? row : c.pc==base+3u ? inc : (uint16_t)(base+37u);
        n=cpu->pc==base || cpu->pc==base+13u ? 7 : 8; break;
    }
    case 5:
        if (!theron_v1_scene_cold_bus_read(b,0x4f8e,&c.x)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.x); c.pc+=3; n=5; break;
    case 8: case 9: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 10:
        if (!push(b,&c,c.x)) return THERON_LOADED_ENTRY_INVALID;
        ++c.pc; n=3; break;
    case 16:
        if (!dir_pop(b,&c,&c.x)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.x); ++c.pc; n=4; break;
    case 17: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 18: c.pc=(uint16_t)((c.p&2u) ? base+20u : base+10u);
        n=(c.p&2u) ? 2 : 4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* Match the foreground selector's saved callback and outer service frame. */
static bool loaded_item_foreground_tail(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    unsigned extra=dir_tail_extra(b,sp,depth,jp);
    return dir_tail_frame(b,sp,depth,jp) &&
        dir_callback_parent_frame(b,sp,depth,jp) &&
        dir_frame(b,sp,depth+8u+extra,jp ? 0x559a : 0x5520) &&
        dir_frame(b,sp,depth+10u+extra,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,sp,depth+12u+extra,jp);
}
/* Complete the saved-register tail after the nested tile/VDC loop. */
static TheronV1LoadedEntryResult loaded_item_tail_restore(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5649 : 0x55cf, inc=jp ? 0x5669 : 0x55ef;
    uint16_t vdc=jp ? 0x5670 : 0x55f6;
    static const uint8_t code[]={0x44,0x1e,0x44,0x23,0x68,0x85,0x0f,0x68,
        0x85,0x0e,0x68,0x85,0x07,0x68,0x85,0x06,0x60};
    static const uint8_t incr[]={0xe6,0x06,0xd0,0x02,0xe6,0x07,0x60};
    uint8_t v,lo,hi;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof incr;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(inc+j),&v) || v!=incr[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned depth, n;
    if (c.pc>=inc && c.pc<=inc+6u) {
        if (!dir_frame(b,c.sp,0,(uint16_t)(base+1u))) return THERON_LOADED_ENTRY_INVALID;
        depth=6;
    } else if (c.pc==vdc || c.pc==vdc+2u) {
        if (!dir_frame(b,c.sp,0,(uint16_t)(base+3u))) return THERON_LOADED_ENTRY_INVALID;
        depth=6;
    } else {
        unsigned off=(uint16_t)(c.pc-base);
        if (off>16u) return THERON_LOADED_ENTRY_INVALID;
        depth=off<=4u ? 4u : off<=7u ? 3u : off<=10u ? 2u : off<=13u ? 1u : 0u;
    }
    if (!dir_tail_frame(b,c.sp,depth,jp) ||
        !dir_callback_parent_frame(b,c.sp,depth,jp) ||
        !dir_frame(b,c.sp,depth+8u+dir_tail_extra(b,c.sp,depth,jp),jp ? 0x559a : 0x5520) ||
        (b->mpr[3]==0x68 && !loaded_item_foreground_tail(b,c.sp,depth,jp) && (!dir_frame(b,c.sp,depth+10u+dir_tail_extra(b,c.sp,depth,jp),jp ? 0x555b : 0x54e1) ||
         !dir_frame(b,c.sp,depth+12u+dir_tail_extra(b,c.sp,depth,jp),jp ? 0x58f1 : 0x5877) ||
         !dir_frame(b,c.sp,depth+16u+dir_tail_extra(b,c.sp,depth,jp),jp ? 0x585d : 0x57e3) ||
         !dir_frame(b,c.sp,depth+22u+dir_tail_extra(b,c.sp,depth,jp),jp ? 0x575a : 0x56e0) ||
         !loaded_loop_outer(b,c.sp,depth+26u+dir_tail_extra(b,c.sp,depth,jp),jp ? 0x5729 : 0x56af))))
        return THERON_LOADED_ENTRY_INVALID;
    if (c.pc>=inc && c.pc<=inc+6u) {
        switch ((unsigned)(c.pc-inc)) {
        case 0: case 4:
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(c.pc==inc ? 0x2006 : 0x2007),&v))
                return THERON_LOADED_ENTRY_INVALID;
            ++v;
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(c.pc==inc ? 0x2006 : 0x2007),v))
                return THERON_LOADED_ENTRY_INVALID;
            nz(&c,v); c.pc+=2; n=6; break;
        case 2: c.pc+=(c.p&2u) ? 2u : 4u; n=(c.p&2u) ? 2 : 4; break;
        case 6:
            if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
    } else if (c.pc==vdc || c.pc==vdc+2u) {
        if (c.pc==vdc) {
            if (!theron_v1_scene_cold_bus_read(b,0x205a,&v)) return THERON_LOADED_ENTRY_INVALID;
            --v;
            if (!theron_v1_scene_cold_bus_write(b,0x205a,v)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,v); c.pc+=2; n=6;
        } else {
            if (!push(b,&c,(uint8_t)((vdc+4u)>>8)) || !push(b,&c,(uint8_t)(vdc+4u)))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=jp ? 0x551a : 0x54a0; n=7;
        }
    } else switch ((unsigned)(c.pc-base)) {
    case 0: case 2: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=c.pc==base ? inc : vdc; n=8; break;
    }
    case 4: case 7: case 10: case 13:
        if (!dir_pop(b,&c,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 5: case 8: case 11: case 14:
        v=(uint8_t)((c.pc-base)==5 ? 15 : (c.pc-base)==8 ? 14 : (c.pc-base)==11 ? 7 : 6);
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|v),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 16:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* Advance the source counters through the first two nested helpers. */
static TheronV1LoadedEntryResult loaded_item_tail_loop(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint8_t region,v,lo,hi;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    bool regional=b->mpr[3]==0x68;
    bool jp=(cpu->pc>=0x563eu && cpu->pc<=0x566fu);
    if (!regional) {
        if (!loaded_item_region(b,&region) ||
            (region!=0x57 && region!=0x27)) return THERON_LOADED_ENTRY_INVALID;
        jp=region==0x57;
    }
    uint16_t base=jp ? 0x563e : 0x55c4, one=jp ? 0x5669 : 0x55ef;
    uint16_t two=jp ? 0x5662 : 0x55e8;
    static const uint8_t code[]={0xae,0x8d,0x4f,0xca,0xca,0x44,0x24,0x44,0x1b};
    static const uint8_t first[]={0xe6,0x06,0xd0,0x02,0xe6,0x07,0x60};
    static const uint8_t second[]={0xe6,0x0e,0xd0,0x02,0xe6,0x0f,0x60};
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof first;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(one+j),&v) || v!=first[j] ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(two+j),&v) || v!=second[j])
            return THERON_LOADED_ENTRY_INVALID;
    bool a=cpu->pc>=one && cpu->pc<one+7u, d=cpu->pc>=two && cpu->pc<two+7u;
    unsigned depth=(a || d) ? 6u : 4u;
    if ((a && !dir_frame(b,cpu->sp,0,(uint16_t)(base+6u))) ||
        (d && !dir_frame(b,cpu->sp,0,(uint16_t)(base+8u))) ||
        !dir_tail_frame(b,cpu->sp,depth,jp) ||
        !dir_callback_parent_frame(b,cpu->sp,depth,jp) ||
        !dir_frame(b,cpu->sp,depth+8u+dir_tail_extra(b,cpu->sp,depth,jp),jp ? 0x559a : 0x5520) ||
        (regional && !loaded_item_foreground_tail(b,cpu->sp,depth,jp) && (!dir_frame(b,cpu->sp,depth+10u+dir_tail_extra(b,cpu->sp,depth,jp),jp ? 0x555b : 0x54e1) ||
         !dir_frame(b,cpu->sp,depth+12u+dir_tail_extra(b,cpu->sp,depth,jp),jp ? 0x58f1 : 0x5877) ||
         !dir_frame(b,cpu->sp,depth+16u+dir_tail_extra(b,cpu->sp,depth,jp),jp ? 0x585d : 0x57e3) ||
         !dir_frame(b,cpu->sp,depth+22u+dir_tail_extra(b,cpu->sp,depth,jp),jp ? 0x575a : 0x56e0) ||
         !loaded_loop_outer(b,cpu->sp,depth+26u+dir_tail_extra(b,cpu->sp,depth,jp),jp ? 0x5729 : 0x56af))))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (a || d) {
        uint16_t sub=a ? one : two, zp=a ? 0x2006 : 0x200e;
        switch ((uint16_t)(c.pc-sub)) {
        case 0: case 4:
            if (c.pc==sub+4u) ++zp;
            if (!theron_v1_scene_cold_bus_read(b,zp,&v)) return THERON_LOADED_ENTRY_INVALID;
            ++v;
            if (!theron_v1_scene_cold_bus_write(b,zp,v)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,v); c.pc+=2; n=6; break;
        case 2: c.pc=(uint16_t)(sub+((c.p&2u) ? 4u : 6u)); n=(c.p&2u) ? 2 : 4; break;
        case 6:
            if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
    } else switch ((uint16_t)(c.pc-base)) {
    case 0:
        if (!theron_v1_scene_cold_bus_read(b,0x4f8d,&c.x)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.x); c.pc+=3; n=5; break;
    case 3: case 4: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 5: case 7: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=c.pc==base+5u ? one : two; n=8; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Enter the nested VDC service through the two source BSRs. */
static TheronV1LoadedEntryResult loaded_item_tail_nested(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint8_t region,op,disp;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    bool regional=b->mpr[3]==0x68;
    bool jp=cpu->pc==0x5647u || cpu->pc==0x565au;
    if (!regional) {
        if (!loaded_item_region(b,&region) ||
            (region!=0x57 && region!=0x27)) return THERON_LOADED_ENTRY_INVALID;
        jp=region==0x57;
    }
    uint16_t first=jp ? 0x5647 : 0x55cd, second=jp ? 0x565a : 0x55e0;
    bool nested=cpu->pc==second;
    if ((!nested && cpu->pc!=first) ||
        (nested && !dir_frame(b,cpu->sp,0,(uint16_t)(first+1u))) ||
        !dir_tail_frame(b,cpu->sp,nested ? 6u : 4u,jp) ||
        !dir_callback_parent_frame(b,cpu->sp,nested ? 6u : 4u,jp) ||
        !dir_frame(b,cpu->sp,(nested ? 14u : 12u)+dir_tail_extra(b,cpu->sp,nested ? 6u : 4u,jp),jp ? 0x559a : 0x5520) ||
        (regional && !loaded_item_foreground_tail(b,cpu->sp,nested ? 6u : 4u,jp) && (!dir_frame(b,cpu->sp,(nested ? 16u : 14u)+dir_tail_extra(b,cpu->sp,nested ? 6u : 4u,jp),jp ? 0x555b : 0x54e1) ||
         !dir_frame(b,cpu->sp,(nested ? 18u : 16u)+dir_tail_extra(b,cpu->sp,nested ? 6u : 4u,jp),jp ? 0x58f1 : 0x5877) ||
         !dir_frame(b,cpu->sp,(nested ? 22u : 20u)+dir_tail_extra(b,cpu->sp,nested ? 6u : 4u,jp),jp ? 0x585d : 0x57e3) ||
         !dir_frame(b,cpu->sp,(nested ? 28u : 26u)+dir_tail_extra(b,cpu->sp,nested ? 6u : 4u,jp),jp ? 0x575a : 0x56e0) ||
         !loaded_loop_outer(b,cpu->sp,(nested ? 32u : 30u)+dir_tail_extra(b,cpu->sp,nested ? 6u : 4u,jp),jp ? 0x5729 : 0x56af))) ||
        !theron_v1_scene_cold_bus_read(b,cpu->pc,&op) || op!=0x44 ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(cpu->pc+1u),&disp) ||
        disp!=(nested ? 0x14 : 0x11)) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint16_t ret=(uint16_t)(c.pc+1u);
    if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
        return THERON_LOADED_ENTRY_INVALID;
    c.pc=(uint16_t)(ret+1u+disp);
    *cpu=c; *cycles=8; return THERON_LOADED_ENTRY_STEP;
}
/* Continue the nested VDC loop and its live byte increment. */
static TheronV1LoadedEntryResult loaded_item_tail_repeat(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint8_t region,v,lo,hi;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    bool regional=b->mpr[3]==0x68;
    bool jp=(cpu->pc>=0x565cu && cpu->pc<=0x5668u);
    if (!regional) {
        if (!loaded_item_region(b,&region) ||
            (region!=0x57 && region!=0x27)) return THERON_LOADED_ENTRY_INVALID;
        jp=region==0x57;
    }
    uint16_t base=jp ? 0x565c : 0x55e2, sub=jp ? 0x5662 : 0x55e8;
    static const uint8_t code[]={0x44,0x04,0xca,0xd0,0xf9,0x60};
    static const uint8_t inc[]={0xe6,0x0e,0xd0,0x02,0xe6,0x0f,0x60};
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof inc;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(sub+j),&v) || v!=inc[j])
            return THERON_LOADED_ENTRY_INVALID;
    bool inner=cpu->pc>=sub && cpu->pc<sub+sizeof inc;
    unsigned depth=inner ? 2u : 0u;
    if ((inner && !dir_frame(b,cpu->sp,0,(uint16_t)(base+1u))) ||
        !dir_frame(b,cpu->sp,depth,jp ? 0x5648 : 0x55ce) ||
        !dir_tail_frame(b,cpu->sp,depth+6u,jp) ||
        !dir_callback_parent_frame(b,cpu->sp,depth+6u,jp) ||
        !dir_frame(b,cpu->sp,depth+14u+dir_tail_extra(b,cpu->sp,depth+6u,jp),jp ? 0x559a : 0x5520) ||
        (regional && !loaded_item_foreground_tail(b,cpu->sp,depth+6u,jp) && (!dir_frame(b,cpu->sp,depth+16u+dir_tail_extra(b,cpu->sp,depth+6u,jp),jp ? 0x555b : 0x54e1) ||
         !dir_frame(b,cpu->sp,depth+18u+dir_tail_extra(b,cpu->sp,depth+6u,jp),jp ? 0x58f1 : 0x5877) ||
         !dir_frame(b,cpu->sp,depth+22u+dir_tail_extra(b,cpu->sp,depth+6u,jp),jp ? 0x585d : 0x57e3) ||
         !dir_frame(b,cpu->sp,depth+28u+dir_tail_extra(b,cpu->sp,depth+6u,jp),jp ? 0x575a : 0x56e0) ||
         !loaded_loop_outer(b,cpu->sp,depth+32u+dir_tail_extra(b,cpu->sp,depth+6u,jp),jp ? 0x5729 : 0x56af))))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (inner) switch ((uint16_t)(c.pc-sub)) {
    case 0: case 4: {
        uint16_t a=(uint16_t)(0x200eu+(c.pc==sub+4u));
        if (!theron_v1_scene_cold_bus_read(b,a,&v)) return THERON_LOADED_ENTRY_INVALID;
        ++v;
        if (!theron_v1_scene_cold_bus_write(b,a,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=2; n=6; break;
    }
    case 2: c.pc=(uint16_t)(sub+((c.p&2u) ? 4u : 6u)); n=(c.p&2u) ? 2 : 4; break;
    case 6:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    } else switch ((uint16_t)(c.pc-base)) {
    case 0:
        if (!push(b,&c,(uint8_t)((base+1u)>>8)) || !push(b,&c,(uint8_t)(base+1u)))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=sub; n=8; break;
    case 2: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 3: c.pc=(uint16_t)(base+((c.p&2u) ? 5u : (uint16_t)-2)); n=(c.p&2u) ? 2 : 4; break;
    case 5:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
static TheronV1LoadedEntryResult loaded_item_row_increment(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t caller[]={0x44,0x03,0x44,0x0d,0x60};
    static const uint8_t code[]={0x18,0xa5,0x06,0x69,0x03,0x85,0x06,0x90,0x02,0xe6,0x07,0x60};
    uint16_t call=jp ? 0x561f : 0x55a5, sub=jp ? 0x5624 : 0x55aa;
    uint8_t v,lo,hi;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof caller;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(call+j),&v) || v!=caller[j])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(sub+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    bool inner=c.pc>=sub && c.pc<=sub+11u;
    unsigned depth=inner ? 2u : 0u;
    bool resumed=dir_frame(b,c.sp,depth,jp ? 0x5605 : 0x558b);
    unsigned shift=resumed ? (unsigned)-4 : 0u;
    bool foreground=b->mpr[3]==0x68 &&
        dir_frame(b,c.sp,depth+8u+shift,jp ? 0x555b : 0x54e1) &&
        loaded_item_11_service_frame(b,c.sp,depth+10u+shift,jp);
    if ((inner && !dir_frame(b,c.sp,0,(uint16_t)(call+1u))) ||
        (!resumed && !dir_frame(b,c.sp,depth,jp ? 0x55d1 : 0x5557)) ||
        !dir_frame(b,c.sp,depth+6u+shift,jp ? 0x559a : 0x5520) ||
        (b->mpr[3]==0x68 && !foreground && (!dir_frame(b,c.sp,depth+8u+shift,jp ? 0x555b : 0x54e1) ||
         !dir_frame(b,c.sp,depth+10u+shift,jp ? 0x58f1 : 0x5877) ||
         !dir_frame(b,c.sp,depth+14u+shift,jp ? 0x585d : 0x57e3) ||
         !dir_frame(b,c.sp,depth+20u+shift,jp ? 0x575a : 0x56e0) ||
         !loaded_loop_outer(b,c.sp,depth+24u+shift,jp ? 0x5729 : 0x56af))))
        return THERON_LOADED_ENTRY_INVALID;
    unsigned n;
    if (inner) switch ((unsigned)(c.pc-sub)) {
    case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 1:
        if (!theron_v1_scene_cold_bus_read(b,0x2006,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 3: {
        unsigned sum=(unsigned)c.a+3u+(c.p&1u);
        uint8_t old=c.a; c.a=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
            ((~(old^3u)&(old^c.a)&0x80u) ? 0x40u : 0u));
        nz(&c,c.a); c.pc+=2; n=2; break;
    }
    case 5:
        if (!theron_v1_scene_cold_bus_write(b,0x2006,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 7: c.pc+=(c.p&1u) ? 2u : 4u; n=(c.p&1u) ? 2 : 4; break;
    case 9:
        if (!theron_v1_scene_cold_bus_read(b,0x2007,&v)) return THERON_LOADED_ENTRY_INVALID;
        ++v;
        if (!theron_v1_scene_cold_bus_write(b,0x2007,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=2; n=6; break;
    case 11:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    } else if (c.pc==call || c.pc==call+2u) {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=c.pc==call ? sub : jp ? 0x5630 : 0x55b6; n=8;
    } else if (c.pc==call+4u) {
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* Restore the row cursor and follow the source's self-modified bounds.
 * The two comparison operands point to the bytes patched by the callback.
 */
static TheronV1LoadedEntryResult loaded_item_callback_resume(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={
        0x68,0x85,0x07,0x68,0x85,0x06,0x68,0x85,0x0f,0x68,0x85,0x0e,
        0xad,0x8d,0x4f,0xcd,0x07,0x56,0xf0,0x03,0xee,0x8d,0x4f,
        0xad,0x8e,0x4f,0xcd,0x08,0x56,0xf0,0x03,0xee,0x8e,0x4f,
        0xad,0x8d,0x4f,0xcd,0x07,0x56,0xd0,0xc5,
        0xad,0x8e,0x4f,0xcd,0x08,0x56,0xd0,0xbd,0x44,0x03,0x60};
    uint16_t base=jp ? 0x55d2 : 0x5558, delta=jp ? 0 : 0x7a;
    uint8_t v,lo,hi;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t expected=code[j];
        if (!jp) {
            if (j==17 || j==28 || j==39 || j==47) expected=0x55;
            if (j==16 || j==38) expected=0x8d;
            if (j==27 || j==46) expected=0x8e;
        }
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=expected)
            return THERON_LOADED_ENTRY_INVALID;
    }
    unsigned off=(uint16_t)(cpu->pc-base);
    if (off>=sizeof code) return THERON_LOADED_ENTRY_INVALID;
    unsigned depth=off==0 ? 4u : off<=3u ? 3u : off<=6u ? 2u : off<=9u ? 1u : 0u;
    if (!dir_frame(b,cpu->sp,depth,jp ? 0x559a : 0x5520) ||
        !dir_frame(b,cpu->sp,depth+2u,jp ? 0x555b : 0x54e1) ||
        (b->mpr[3]!=0x68 && !dir_frame(b,cpu->sp,depth+4u,jp ? 0x5950 : 0x58d6)) ||
        (b->mpr[3]==0x68 ? (!loaded_item_11_service_frame(b,cpu->sp,depth+4u,jp) &&
         (!dir_frame(b,cpu->sp,depth+4u,jp ? 0x58f1 : 0x5877) ||
         !dir_frame(b,cpu->sp,depth+8u,jp ? 0x585d : 0x57e3) ||
         !dir_frame(b,cpu->sp,depth+14u,jp ? 0x575a : 0x56e0) ||
         !loaded_loop_outer(b,cpu->sp,depth+18u,jp ? 0x5729 : 0x56af))) :
         !dir_frame(b,cpu->sp,depth+6u,jp ? 0x5918 : 0x589e)))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (off) {
    case 0: case 3: case 6: case 9:
        if (!dir_pop(b,&c,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 1: case 4: case 7: case 10:
        v=(uint8_t)(off==1 ? 7 : off==4 ? 6 : off==7 ? 15 : 14);
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|v),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 12: case 23: case 34: case 42:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)((off==12 || off==34) ? 0x4f8d : 0x4f8e),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 15: case 26: case 37: case 45: {
        uint16_t target=(uint16_t)(0x5607u-delta+((off==26 || off==45) ? 1u : 0u));
        if (!theron_v1_scene_cold_bus_read(b,target,&v)) return THERON_LOADED_ENTRY_INVALID;
        uint8_t result=(uint8_t)(c.a-v);
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
        nz(&c,result); c.pc+=3; n=5; break;
    }
    case 18: case 29:
        c.pc+=(c.p&2u) ? 5u : 2u; n=(c.p&2u) ? 4 : 2; break;
    case 20: case 31:
        lo=(uint8_t)(off==20 ? 0x8d : 0x8e);
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4f00u|lo),&v))
            return THERON_LOADED_ENTRY_INVALID;
        ++v;
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x4f00u|lo),v))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=3; n=7; break;
    case 40: case 48:
        c.pc=(uint16_t)((c.p&2u) ? c.pc+2u : (uint16_t)(base-17u));
        /* Both source branches return to $55C1/$5547. */
        n=(c.p&2u) ? 2 : 4; break;
    case 50: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)(0x5609u-delta); n=8; break;
    }
    case 52:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* The loaded $3B16 trampoline calls System Card 3 $E05D -> $F034.
 * The firmware routine installs an indirect vector in live RAM. Its
 * instructions are translated here; no firmware bytes are loaded at runtime.
 * Each result is one instruction boundary for the caller's IRQ/clock owner. */
/* The CD load replaces the original fade continuation at $4014.
 * Restore the saved bank, map the following bank, and call $40B7. */
static TheronV1LoadedEntryResult loaded_bank_return(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x68,0x1a,0x53,0x20,0x1a,0x53,0x40,0x20,0xb7,0x40};
    uint8_t v;
    if (!b || !b->bound || !cpu || !cycles || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x80 || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4014u+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x4014:
        if (!dir_pop(b,&c,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0x4015: case 0x4018:
        ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4016: case 0x4019:
        if (!theron_v1_scene_cold_bus_set_mpr(b,c.pc==0x4016 ? 5u : 6u,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=5; break;
    case 0x401b:
        if (!push(b,&c,0x40) || !push(b,&c,0x1d)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x40b7; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

static TheronV1LoadedEntryResult loaded_vector_install(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t call[]={0x20,0x16,0x3b};
    static const uint8_t trampoline[]={
        0x08,0x78,0xa9,0x01,0xa2,0x36,0xa0,0x3b,
        0x20,0x5d,0xe0,0x97,0xf5,0x28,0x60};
    if (!b || !b->bound || !cpu || !cycles ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x8027u+i),&v) ||
            v!=call[i]) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof trampoline;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b16u+i),&v) ||
            v!=trampoline[i]) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define REQUIRE_VECTOR(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define VECTOR_READ(a,p) theron_v1_scene_cold_bus_read(b,(a),(p))
#define VECTOR_WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    switch (c.pc) {
    case 0x802a:
        REQUIRE_VECTOR(VECTOR_READ(0x802a,&v) && v==0x60 &&
            dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi) && lo==0x13 && hi==0x40);
        c.pc=0x4014; n=7; break;
    case 0x8027:
        REQUIRE_VECTOR(push(b,&c,0x80) && push(b,&c,0x29));
        c.pc=0x3b16; n=7; break;
    case 0x3b16: case 0xf034:
        /* PHP clears T before pushing P with the B bit set. */
        c.p&=(uint8_t)~0x20u;
        REQUIRE_VECTOR(push(b,&c,(uint8_t)(c.p|0x10u)));
        ++c.pc; n=3; break;
    case 0x3b17: case 0xf035:
        c.p|=4u; ++c.pc; n=2; break;
    case 0x3b18: c.a=1; nz(&c,c.a); c.pc=0x3b1a; n=2; break;
    case 0x3b1a: c.x=0x36; nz(&c,c.x); c.pc=0x3b1c; n=2; break;
    case 0x3b1c: c.y=0x3b; nz(&c,c.y); c.pc=0x3b1e; n=2; break;
    case 0x3b1e:
        REQUIRE_VECTOR(push(b,&c,0x3b) && push(b,&c,0x20));
        c.pc=0xe05d; n=7; break;
    case 0xe05d: c.pc=0xf034; n=4; break;
    case 0xf036: compare(&c,6); c.pc=0xf038; n=2; break;
    case 0xf038:
        c.pc=(c.p&2u) ? 0xf03a : 0xf042;
        n=(c.p&2u) ? 2 : 4; break;
    case 0xf03a:
        REQUIRE_VECTOR(VECTOR_WRITE(0x2284,c.x)); c.pc=0xf03d; n=5; break;
    case 0xf03d:
        REQUIRE_VECTOR(VECTOR_WRITE(0x2285,c.y)); c.pc=0xf040; n=5; break;
    case 0xf040: c.pc=0xf051; n=4; break;
    case 0xf042: case 0xf043: case 0xf044:
        v=c.pc==0xf042 ? c.a : c.pc==0xf043 ? c.y : c.x;
        REQUIRE_VECTOR(push(b,&c,v)); ++c.pc; n=3; break;
    case 0xf045:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0xf046: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xf047: case 0xf04c: case 0xf050:
        REQUIRE_VECTOR(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0xf048: case 0xf04d:
        REQUIRE_VECTOR(VECTOR_WRITE((uint16_t)(0x2200u+c.x),c.a));
        c.pc+=3; n=5; break;
    case 0xf04b: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xf051: case 0x3b23:
        REQUIRE_VECTOR(dir_pop(b,&c,&c.p)); ++c.pc; n=4; break;
    case 0xf052: case 0x3b24:
        REQUIRE_VECTOR(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        if (c.pc==0xf052) REQUIRE_VECTOR(lo==0x20 && hi==0x3b);
        else REQUIRE_VECTOR(lo==0x29 && hi==0x80);
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0x3b21:
        REQUIRE_VECTOR(VECTOR_READ(0x20f5,&v) && VECTOR_WRITE(0x20f5,v|2u));
        c.pc=0x3b23; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef REQUIRE_VECTOR
#undef VECTOR_READ
#undef VECTOR_WRITE
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $49BB reads the stage stream before calling $4F5E. This invocation
 * retains the stage caller's $42BC/$429C frames and a saved stream pointer. */
static TheronV1LoadedEntryResult loaded_stage_stream_49bb(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0x44,0x24,0xc8,0xb1,0x1c,0x8d,0xc3,0x4e,0xc8,0xb1,0x1c,0x8d,
        0xc4,0x4e,0x9c,0xc5,0x4e,0xa9,0x07,0x20,0x5e,0x4f};
    static const uint8_t reader[]={0xc8,0xb1,0x1c,0x8d,0xc2,0x4e,0x60};
    uint8_t lo,hi,v;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
      b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x80 &&
      b->mpr[3]==0x81 && b->mpr[4]==0x69 && b->mpr[5]==0x6a &&
      b->mpr[6]==0x6b && b->mpr[7]==0);
    bool sub=cpu->pc>=0x49e1u && cpu->pc<=0x49e7u;
    G(dir_frame(b,cpu->sp,sub ? 2u : 0u,0x42bc) &&
      dir_frame(b,cpu->sp,sub ? 4u : 2u,0x429c) &&
      (!sub || dir_frame(b,cpu->sp,0,0x49bc)) &&
      theron_v1_native_stage_root_frame(b,cpu->sp,sub ? 8u : 6u));
    for (unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x49bbu+i),&v) && v==code[i]);
    for (unsigned i=0;i<sizeof reader;i++) G(R((uint16_t)(0x49e1u+i),&v) && v==reader[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x49bb:
        G(push(b,&c,0x49) && push(b,&c,0xbc)); c.pc=0x49e1; n=8; break;
    case 0x49bd: case 0x49c3: case 0x49e1:
        ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x49be: case 0x49c4: case 0x49e2:
        G(R(0x201c,&lo) && R(0x201d,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x49c0: case 0x49c6: case 0x49e4:
        G(W(c.pc==0x49c0 ? 0x4ec3 : c.pc==0x49c6 ? 0x4ec4 : 0x4ec2,c.a));
        c.pc+=3; n=5; break;
    case 0x49c9: G(W(0x4ec5,0)); c.pc+=3; n=5; break;
    case 0x49cc: c.a=7; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x49ce:
        G(push(b,&c,0x49) && push(b,&c,0xd0)); c.pc=0x4f5e; n=7; break;
    case 0x49e7:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi) && lo==0xbc && hi==0x49);
        c.pc=0x49bd; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $35F6 prepares a stage record. $3A2C resets the record cursor and
 * scans the live list before the caller selects the next operation. */
/* $3C59 applies the bank values recorded by $3565. */
static TheronV1LoadedEntryResult loaded_stage_record_3558(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t call[]={0x20,0x59,0x3c};
    static const uint8_t code[]={0xad,0x7e,0x3b,0x53,0x08,0xad,0x7f,0x3b,0x53,0x10,
        0xad,0x80,0x3b,0x53,0x20,0xad,0x81,0x3b,0x53,0x40,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    bool sub=cpu->pc>=0x3c59u && cpu->pc<=0x3c6du;
    unsigned caller=sub ? 2u : 0u, off=caller+2u;
    bool mapped_caller=dir_frame(b,cpu->sp,caller,0x3655);
    if ((sub && !dir_frame(b,cpu->sp,0,0x355a)) ||
        (!mapped_caller && !dir_frame(b,cpu->sp,caller,0x3548)) ||
        !dir_frame(b,cpu->sp,off,0x3141) ||
        !dir_frame(b,cpu->sp,off+4u,0x3117) || !dir_frame(b,cpu->sp,off+6u,0x4f64) ||
        !dir_frame(b,cpu->sp,off+8u,mapped_caller ? 0x4a38 : 0x4c29) ||
        (!mapped_caller && !dir_frame(b,cpu->sp,off+10u,0x4a18)) ||
        !dir_frame(b,cpu->sp,off+(mapped_caller ? 10u : 12u),0x42bc) ||
        !dir_frame(b,cpu->sp,off+(mapped_caller ? 12u : 14u),0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off+(mapped_caller ? 10u : 12u)))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+off+3u)),&v) ||
        v!=0x80) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<4;j++) {
        /* During $3C59 the earlier MPRs have already been restored.
         * The $3653 caller saved the incoming banks at $3B82..$3B85. */
        static const uint16_t changed[]={0x3c5e,0x3c63,0x3c68,0x3c6d};
        unsigned addr=0x3b7e + j + (mapped_caller && cpu->pc<changed[j] ? 4u : 0u);
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)addr,&v) ||
            b->mpr[3+j]!=v) return THERON_LOADED_ENTRY_INVALID;
    }
    const uint8_t *bytes=sub ? code : call;
    unsigned size=sub ? sizeof code : sizeof call;
    uint16_t base=sub ? 0x3c59 : 0x3558;
    for (unsigned j=0;j<size;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=bytes[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch(c.pc) {
    case 0x3558:
        if (!push(b,&c,0x35) || !push(b,&c,0x5a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3c59; n=7; break;
    case 0x3c59: case 0x3c5e: case 0x3c63: case 0x3c68:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b7e + (c.pc-0x3c59)/5),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3c5c: case 0x3c61: case 0x3c66: case 0x3c6b:
        if (!theron_v1_scene_cold_bus_set_mpr(b,3+(c.pc-0x3c5c)/5,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=5; break;
    case 0x3c6d:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=0x5a || hi!=0x35)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x355b; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $354E initializes the stage cursor after the CD bank remap. */
static bool stage_record_saved_bank(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off);

/* $355B calls the shared transfer helper with a different return frame.
 * Track that frame through the AD_READ poll before returning to $355E. */
static TheronV1LoadedEntryResult loaded_stage_record_355b(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t entry[]={0x20,0x5f,0x38,0x20,0x86,0x3b,0x20,0x7f,0x36,0x60};
    static const uint8_t transfer[]={0x44,0x08,0x20,0x36,0xe0,0xc9,0x00,
        0xd0,0xf7,0x60,0xa9,0x26,0x8d,0x37,0x38,0xa9,0x20,0x8d,0x38,0x38,0x44,0xc1};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
    uint16_t pc=cpu->pc;
    bool entry_pc=pc==0x355bu;
    bool inner=pc>=0x3869u && pc<=0x3875u;
    bool alternate=!entry_pc && dir_frame(b,cpu->sp,inner ? 2u : 0u,0x3510);
    unsigned off=alternate ? (inner ? 4u : 2u) : entry_pc ? 2u : inner ? 6u : 4u;
    bool mapped=!alternate && dir_frame(b,cpu->sp,off-2u,0x3655);
    if (!alternate && !mapped && !dir_frame(b,cpu->sp,off-2u,0x3548))
        return THERON_LOADED_ENTRY_INVALID;
    if ((!entry_pc && !inner && !(pc>=0x385fu && pc<=0x3868u)) ||
        (inner && !dir_frame(b,cpu->sp,0,0x3860)) ||
        (!entry_pc && !dir_frame(b,cpu->sp,inner ? 2u : 0u,alternate ? 0x3510 : 0x355d)) ||
        !dir_frame(b,cpu->sp,off,0x3141) ||
        !stage_record_saved_bank(b,cpu->sp,off) ||
        !dir_frame(b,cpu->sp,off+4u,0x3117) || !dir_frame(b,cpu->sp,off+6u,0x4f64) ||
        !dir_frame(b,cpu->sp,off+8u,mapped ? 0x4a38 : alternate ? 0x4c10 : 0x4c29) ||
        (!mapped && !dir_frame(b,cpu->sp,off+10u,alternate ? 0x49b8 : 0x4a18)) ||
        !dir_frame(b,cpu->sp,off+(mapped ? 10u : 12u),0x42bc) ||
        !dir_frame(b,cpu->sp,off+(mapped ? 12u : 14u),0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off+(mapped ? 10u : 12u)))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    for (unsigned j=0;j<4;j++)
        if (alternate ? b->mpr[3+j]!=(uint8_t)(0x68u+j) :
            (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b7eu+j),&v) ||
             b->mpr[3+j]!=v)) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof entry;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x355bu+j),&v) || v!=entry[j])
            return THERON_LOADED_ENTRY_INVALID;
    if (!entry_pc) for (unsigned j=0;j<sizeof transfer;j++) {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x385fu+j),&v) ||
            (j==11 ? (v!=0x1e && v!=0x26) : v!=transfer[j]))
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(pc) {
    case 0x355b:
        if (!push(b,&c,0x35) || !push(b,&c,0x5d)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x385f; n=7; break;
    case 0x385f:
        if (!push(b,&c,0x38) || !push(b,&c,0x60)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3869; n=8; break;
    case 0x3869: c.a=0x26; nz(&c,c.a); c.pc=0x386b; n=2; break;
    case 0x386e: c.a=0x20; nz(&c,c.a); c.pc=0x3870; n=2; break;
    case 0x386b: case 0x3870:
        if (!theron_v1_scene_cold_bus_write(b,pc==0x386b ? 0x3837 : 0x3838,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0x3873:
        if (!push(b,&c,0x38) || !push(b,&c,0x74)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3836; n=8; break;
    case 0x3875:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=0x60 || hi!=0x38)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3861; n=7; break;
    case 0x3861:
        if (!push(b,&c,0x38) || !push(b,&c,0x63)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0xe036; n=7; break;
    case 0x3864:
        c.p=(uint8_t)(c.p|1u); nz(&c,c.a); c.pc=0x3866; n=2; break;
    case 0x3866:
        c.pc=(c.p&2u) ? 0x3868 : 0x385f; n=(c.p&2u) ? 2u : 4u; break;
    case 0x3868:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=(alternate ? 0x10 : 0x5d) || hi!=0x35)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=alternate ? 0x3511 : 0x355e; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3561 publishes the record cursor to the CD transfer registers. */
/* $3549 resumes the record initializer after publishing its cursor. */
static TheronV1LoadedEntryResult loaded_stage_record_3549(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x20,0x9b,0x32,0x18,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x3141) || !stage_record_saved_bank(b,cpu->sp,0) ||
        !dir_frame(b,cpu->sp,4,0x3117) || !dir_frame(b,cpu->sp,6,0x4f64) ||
        !dir_frame(b,cpu->sp,8,0x4c29) || !dir_frame(b,cpu->sp,10,0x4a18) ||
        !dir_frame(b,cpu->sp,12,0x42bc) || !dir_frame(b,cpu->sp,14,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,12))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b7eu+j),&v) ||
            (b->mpr[3+j]!=v && !(cpu->pc>=0x354cu && b->mpr[3]>=0x68 &&
             b->mpr[3]<=0x84 && b->mpr[3+j]==b->mpr[3]+j)))
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3549u+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x3549:
        if (!push(b,&c,0x35) || !push(b,&c,0x4b)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x329b; n=7; break;
    case 0x354c: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x354d:
        if (!dir_pop(b,&c,&v) || v!=0x41 || !dir_pop(b,&c,&v) || v!=0x31)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3142; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

static bool stage_record_decode_frame(TheronV1SceneColdMappedBus *,uint8_t,unsigned);

/* $366F calls the stream transfer setup. $36FC preserves the live
 * cursor and output address, then clears the VBlank wait flag. */
static TheronV1LoadedEntryResult loaded_stage_record_36fc(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t call[]={0x20,0xfc,0x36};
    static const uint8_t code[]={0xad,0x02,0x30,0x8d,0x2f,0x37,
        0xad,0x03,0x30,0x8d,0x30,0x37,0xad,0x06,0x30,0x8d,0x33,0x37,
        0xad,0x07,0x30,0x8d,0x34,0x37,0xc6,0x5a,0x9c,0x33,0x3b};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    bool sub=cpu->pc!=0x366fu;
    unsigned off=sub ? 2u : 0u;
    if ((sub && !dir_frame(b,cpu->sp,0,0x3671)) ||
        !dir_frame(b,cpu->sp,off,0x3141) || !stage_record_saved_bank(b,cpu->sp,off) ||
        !dir_frame(b,cpu->sp,off+4u,0x3117) || !dir_frame(b,cpu->sp,off+6u,0x4f64) ||
        !dir_frame(b,cpu->sp,off+8u,0x4a38) || !dir_frame(b,cpu->sp,off+10u,0x42bc) ||
        !dir_frame(b,cpu->sp,off+12u,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off+10u))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b82u+j),&v) || b->mpr[3+j]!=v)
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof call;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x366fu+j),&v) || v!=call[j])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x36fcu+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define R(a,v) do { if (!theron_v1_scene_cold_bus_read(b,(a),&(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define W(a,v) do { if (!theron_v1_scene_cold_bus_write(b,(a),(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch (c.pc) {
    case 0x366f:
        if (!push(b,&c,0x36) || !push(b,&c,0x71)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x36fc; n=7; break;
    case 0x36fc: case 0x3702: case 0x3708: case 0x370e:
        R(c.pc==0x36fc ? 0x3002 : c.pc==0x3702 ? 0x3003 : c.pc==0x3708 ? 0x3006 : 0x3007,c.a);
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x36ff: case 0x3705: case 0x370b: case 0x3711:
        W(c.pc==0x36ff ? 0x372f : c.pc==0x3705 ? 0x3730 : c.pc==0x370b ? 0x3733 : 0x3734,c.a);
        c.pc+=3; n=5; break;
    case 0x3714:
        R(0x205a,v); --v; W(0x205a,v); nz(&c,v); c.pc+=2; n=6; break;
    case 0x3716: W(0x3b33,0); c.pc+=3; n=5; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3672 publishes the new cursor and remaps it through $329B.
 * The return keeps the enclosing $3141 bank-save frame live. */
static TheronV1LoadedEntryResult loaded_stage_record_3672(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0x7a,0x30,0x8d,0x00,0x30,0x20,0x9b,0x32,0x18,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x3141) || !stage_record_saved_bank(b,cpu->sp,0) ||
        !dir_frame(b,cpu->sp,4,0x3117) || !dir_frame(b,cpu->sp,6,0x4f64) ||
        !dir_frame(b,cpu->sp,8,0x4a38) || !dir_frame(b,cpu->sp,10,0x42bc) ||
        !dir_frame(b,cpu->sp,12,0x429c) || !theron_v1_native_stage_root_frame(b,cpu->sp,10))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3672u+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    if (cpu->pc<=0x3678u) {
        for (unsigned j=0;j<4;j++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b82u+j),&v) || b->mpr[3+j]!=v)
                return THERON_LOADED_ENTRY_INVALID;
    } else for (unsigned j=0;j<4;j++)
        if (b->mpr[3+j]<0x68 || b->mpr[3+j]>0x87) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x3672:
        if (!theron_v1_scene_cold_bus_read(b,0x307a,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3675:
        if (!theron_v1_scene_cold_bus_write(b,0x3000,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0x3678:
        if (!push(b,&c,0x36) || !push(b,&c,0x7a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x329b; n=7; break;
    case 0x367b: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x367c:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=0x41 || hi!=0x31)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3142; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3656 maps the destination banks before publishing the old cursor.
 * $3C6E changes each MPR in source order. The caller retains its live
 * $3141 bank-save frame and the $4A38 stage return. */
static TheronV1LoadedEntryResult loaded_stage_record_3656(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t call[]={0x20,0x4e,0x35,0x20,0x6e,0x3c,0xad,0x02,0x30,
        0x8d,0x04,0x30,0xad,0x03,0x30,0x8d,0x05,0x30,0xa9,0x00,0x8d,0x02,
        0x30,0xa9,0x60,0x8d,0x03,0x30,0x20,0xfc,0x36};
    static const uint8_t banks[]={0xad,0x82,0x3b,0x53,0x08,0xad,0x83,0x3b,0x53,
        0x10,0xad,0x84,0x3b,0x53,0x20,0xad,0x85,0x3b,0x53,0x40,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    bool sub=cpu->pc>=0x3c6eu && cpu->pc<=0x3c82u;
    unsigned off=sub ? 2u : 0u;
    if ((sub && !dir_frame(b,cpu->sp,0,0x3658)) ||
        !dir_frame(b,cpu->sp,off,0x3141) || !stage_record_saved_bank(b,cpu->sp,off) ||
        !dir_frame(b,cpu->sp,off+4u,0x3117) || !dir_frame(b,cpu->sp,off+6u,0x4f64) ||
        !dir_frame(b,cpu->sp,off+8u,0x4a38) || !dir_frame(b,cpu->sp,off+10u,0x42bc) ||
        !dir_frame(b,cpu->sp,off+12u,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off+10u))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    for (unsigned j=0;j<sizeof call;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3653u+j),&v) || v!=call[j])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof banks;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3c6eu+j),&v) || v!=banks[j])
            return THERON_LOADED_ENTRY_INVALID;
    unsigned changed=cpu->pc>=0x3659u && !sub ? 4u : 0u;
    if (sub) {
        static const uint16_t done[]={0x3c73,0x3c78,0x3c7d,0x3c82};
        for (unsigned j=0;j<4;j++) if (cpu->pc>=done[j]) ++changed;
    }
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)((j<changed ? 0x3b82u : 0x3b7eu)+j),&v) ||
            b->mpr[3+j]!=v) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define R(a,v) do { if (!theron_v1_scene_cold_bus_read(b,(a),&(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define W(a,v) do { if (!theron_v1_scene_cold_bus_write(b,(a),(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch(c.pc) {
    case 0x3656:
        if (!push(b,&c,0x36) || !push(b,&c,0x58)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3c6e; n=7; break;
    case 0x3c6e: case 0x3c73: case 0x3c78: case 0x3c7d:
        R((uint16_t)(0x3b82u+(c.pc-0x3c6eu)/5u),c.a); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3c71: case 0x3c76: case 0x3c7b: case 0x3c80:
        if (!theron_v1_scene_cold_bus_set_mpr(b,3+(c.pc-0x3c71u)/5u,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=5; break;
    case 0x3c82:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=0x58 || hi!=0x36)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3659; n=7; break;
    case 0x3659: case 0x365f:
        R(c.pc==0x3659 ? 0x3002 : 0x3003,c.a); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x365c: case 0x3662: case 0x3667: case 0x366c:
        W(c.pc==0x365c ? 0x3004 : c.pc==0x3662 ? 0x3005 : c.pc==0x3667 ? 0x3002 : 0x3003,c.a);
        c.pc+=3; n=5; break;
    case 0x3665: case 0x366a:
        c.a=c.pc==0x3665 ? 0 : 0x60; nz(&c,c.a); c.pc+=2; n=2; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $36FC patches the source and length operands of the VDC transfer.
 * The VBlank flag at $3B33 belongs to the live game IRQ. The polling
 * instructions retain their clock and IRQ boundaries. */
static bool stage_record_3719_valid(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *cpu)
{
    static const uint8_t code[]={
        0xad,0x33,0x3b,0xf0,0xfb,0x03,0x00,0xad,0x04,0x30,0x8d,0x02,0x00,
        0xad,0x05,0x30,0x8d,0x03,0x00,0x03,0x02,0xe3,0,0,0x02,0x00,0,0,
        0x64,0x5a,0x18,0x60};
    if (!b || !b->bound || !cpu || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x3671) || !dir_frame(b,cpu->sp,2,0x3141) ||
        !stage_record_saved_bank(b,cpu->sp,2) || !dir_frame(b,cpu->sp,6,0x3117) ||
        !dir_frame(b,cpu->sp,8,0x4f64) || !dir_frame(b,cpu->sp,10,0x4a38) ||
        !dir_frame(b,cpu->sp,12,0x42bc) || !dir_frame(b,cpu->sp,14,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,12))
        return false;
    uint8_t v;
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b82u+j),&v) ||
            b->mpr[3+j]!=v) return false;
    for (unsigned j=0;j<sizeof code;j++) {
        if (j==22 || j==23 || j==26 || j==27) continue; /* live TIA operands */
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3719u+j),&v) || v!=code[j])
            return false;
    }
    return true;
}

static TheronV1LoadedEntryResult loaded_stage_record_3719(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!cycles || !stage_record_3719_valid(b,cpu)) return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define R(a,v) do { if (!theron_v1_scene_cold_bus_read(b,(a),&(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define W(a,v) do { if (!theron_v1_scene_cold_bus_write(b,(a),(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch (c.pc) {
    case 0x3719: R(0x3b33,c.a); nz(&c,c.a); c.pc=0x371c; n=5; break;
    case 0x371c: c.pc=(c.p&2u) ? 0x3719 : 0x371e; n=(c.p&2u) ? 4u : 2u; break;
    case 0x371e: case 0x372c:
        W(0x0000,c.pc==0x371e ? 0 : 2); c.pc+=2; n=4; break;
    case 0x3720: case 0x3726:
        R(c.pc==0x3720 ? 0x3004 : 0x3005,c.a); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3723: case 0x3729:
        W(c.pc==0x3723 ? 0x0002 : 0x0003,c.a); c.pc+=3; n=6; break;
    case 0x372e: {
        /* HuC6280 TIA alternates the destination and increments the source.
         * The block transfer is indivisible for IRQ sampling. */
        uint8_t sh,lh;
        R(0x372f,lo); R(0x3730,sh); R(0x3733,hi); R(0x3734,lh);
        uint16_t src=(uint16_t)(lo|((uint16_t)sh<<8));
        unsigned len=(unsigned)(hi|((uint16_t)lh<<8));
        if (!len) len=65536u;
        /* This owner supports memory-backed sources. Hardware reads can
         * have device side effects and additional wait cycles. Check the
         * entire source before committing the block transfer. */
        for (unsigned j=0;j<len;j++) {
            uint16_t a=(uint16_t)(src+j);
            unsigned bank=b->mpr[a>>13];
            if (!(bank<0x40u || (bank>=0x68u && bank<=0x87u) ||
                  (bank>=0xf7u && bank<=0xfbu)) || !theron_v1_scene_cold_bus_read(b,a,&v))
                return THERON_LOADED_ENTRY_INVALID;
        }
        if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x))
            return THERON_LOADED_ENTRY_INVALID;
        for (unsigned j=0;j<len;j++) {
            R((uint16_t)(src+j),v); W((uint16_t)(0x0002u+(j&1u)),v);
        }
        if (!dir_pop(b,&c,&c.x) || !dir_pop(b,&c,&c.a) || !dir_pop(b,&c,&c.y))
            return THERON_LOADED_ENTRY_INVALID;
        /* Each alternating VDC data write incurs one additional master
         * CPU cycle with MPR0 mapped to hardware. */
        c.pc+=7; n=17u+7u*len; break;
    }
    case 0x3735: W(0x205a,0); c.pc+=2; n=4; break;
    case 0x3737: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x3738:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=0x71 || hi!=0x36)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3672; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* TIA is one CPU instruction. Its bus cycles may cross any number of host
 * frames, but IRQ acceptance is deferred until the final register restore.
 * PCE Fast charges 17 base cycles, then six per byte plus the VDC steal.
 * The source read precedes the destination steal/write. */
bool theron_v1_native_loaded_tia_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu,unsigned master_per_cycle)
{
    uint8_t lo,hi,v;
    if (!t || t->active || !cpu || cpu->pc!=0x372eu ||
        (master_per_cycle!=3u && master_per_cycle!=12u) ||
        !stage_record_3719_valid(b,cpu) ||
        !theron_v1_scene_cold_bus_read(b,0x372f,&lo) ||
        !theron_v1_scene_cold_bus_read(b,0x3730,&hi)) return false;
    uint16_t src=(uint16_t)(lo|((uint16_t)hi<<8));
    if (!theron_v1_scene_cold_bus_read(b,0x3733,&lo) ||
        !theron_v1_scene_cold_bus_read(b,0x3734,&hi)) return false;
    unsigned len=(unsigned)(lo|((unsigned)hi<<8));
    if (!len) len=65536u;
    /* Reject device-backed sources before any clock, stack or VDC effects. */
    for (unsigned j=0;j<len;j++) {
        uint16_t a=(uint16_t)(src+j);
        unsigned bank=b->mpr[a>>13];
        if (!(bank<0x40u || (bank>=0x68u && bank<=0x87u) ||
              (bank>=0xf7u && bank<=0xfbu)) || !theron_v1_scene_cold_bus_read(b,a,&v))
            return false;
    }
    *t=(TheronV1NativeLoadedTia){.src=src,.len=len,.ratio=master_per_cycle,
        .left=17u*master_per_cycle,.cpu=*cpu,.active=true};
    memcpy(t->mpr,b->mpr,sizeof t->mpr);
    return true;
}

TheronV1NativeTiaResult theron_v1_native_loaded_tia_step(
    TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    TheronV1HostAudioClockBridge *clock,uint64_t budget)
{
    if (!t || !t->active || t->phase>2u || !t->len || t->len>65536u ||
        t->index>=t->len || (t->ratio!=3u && t->ratio!=12u) ||
        t->left>(uint64_t)(t->phase==0 ? 17u : t->phase==1 ? 6u : 1u)*t->ratio ||
        !b || !cpu || !clock ||
        memcmp(t->mpr,b->mpr,sizeof t->mpr) || cpu->pc!=t->cpu.pc ||
        cpu->a!=t->cpu.a || cpu->x!=t->cpu.x || cpu->y!=t->cpu.y ||
        cpu->p!=t->cpu.p || cpu->sp!=(uint8_t)(t->cpu.sp-(t->phase ? 3u : 0u)))
        return THERON_NATIVE_TIA_ERROR;
    uint64_t used=0;
    TheronV1HostAudioClockResult z=theron_v1_host_audio_clock_advance(clock,t->left,budget,&used);
    if (used>t->left) return THERON_NATIVE_TIA_ERROR;
    t->left-=used;
    if (z==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_NATIVE_TIA_FRAME;
    if (z!=THERON_V1_CLOCK_BRIDGE_ADVANCED || t->left) return THERON_NATIVE_TIA_ERROR;
    if (t->phase==0) {
        if (!push(b,cpu,cpu->y) || !push(b,cpu,cpu->a) || !push(b,cpu,cpu->x))
            return THERON_NATIVE_TIA_ERROR;
        t->phase=1; t->left=6u*t->ratio;
    } else if (t->phase==1) {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(t->src+t->index),&t->byte))
            return THERON_NATIVE_TIA_ERROR;
        t->phase=2; t->left=t->ratio;
    } else if (t->phase==2) {
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(2u+(t->index&1u)),t->byte))
            return THERON_NATIVE_TIA_ERROR;
        if (++t->index==t->len) {
            if (!dir_pop(b,cpu,&cpu->x) || !dir_pop(b,cpu,&cpu->a) ||
                !dir_pop(b,cpu,&cpu->y)) return THERON_NATIVE_TIA_ERROR;
            cpu->pc=0x3735; t->active=false;
            return THERON_NATIVE_TIA_DONE;
        }
        t->phase=1; t->left=6u*t->ratio;
    } else return THERON_NATIVE_TIA_ERROR;
    return THERON_NATIVE_TIA_STEP;
}

static TheronV1LoadedEntryResult loaded_stage_record_3561(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t entry[]={0x20,0x7f,0x36,0x60};
    static const uint8_t code[]={0xad,0x7c,0x3b,0x8d,0x06,0x30,0x8d,0xd0,0x37,
        0xad,0x7d,0x3b,0x8d,0x07,0x30,0x8d,0xd1,0x37,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    bool sub=cpu->pc>=0x367fu && cpu->pc<=0x3691u;
    unsigned off=sub ? 2u : 0u;
    if ((sub && !dir_frame(b,cpu->sp,0,0x3563)) ||
        !stage_record_decode_frame(b,cpu->sp,off))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b7eu+j),&v) || b->mpr[3+j]!=v)
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof entry;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3561u+j),&v) || v!=entry[j])
            return THERON_LOADED_ENTRY_INVALID;
    if (sub) for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x367fu+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x3561:
        if (!push(b,&c,0x35) || !push(b,&c,0x63)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x367f; n=7; break;
    case 0x367f: case 0x3688:
        if (!theron_v1_scene_cold_bus_read(b,c.pc==0x367f ? 0x3b7c : 0x3b7d,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3682: case 0x3685: case 0x368b: case 0x368e:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0x3682 ? 0x3006 : c.pc==0x3685 ? 0x37d0 :
            c.pc==0x368b ? 0x3007 : 0x37d1,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0x3564:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) ||
            !((lo==0x48 && hi==0x35) || (lo==0x55 && hi==0x36)))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=hi==0x35 ? 0x3549 : 0x3656; n=7; break;
    case 0x3691:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=0x63 || hi!=0x35)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3564; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $355E calls the stream cursor adjustment. Its nested $3BAD operation
 * updates the live cursor before the subtraction at $3B92. */
static TheronV1LoadedEntryResult loaded_stage_record_355e(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t entry[]={0x20,0x86,0x3b,0x20,0x7f,0x36,0x60};
    static const uint8_t code[]={0xa5,0x30,0x8d,0x7c,0x3b,0xa5,0x31,0x8d,0x7d,0x3b,
        0x44,0x1b,0x38,0xa5,0x30,0xed,0x7c,0x3b,0x8d,0x7c,0x3b,
        0xa5,0x31,0xed,0x7d,0x3b,0x8d,0x7d,0x3b,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    bool sub=cpu->pc!=0x355eu;
    unsigned off=sub ? 4u : 2u;
    bool mapped=dir_frame(b,cpu->sp,off-2u,0x3655);
    if ((sub && !dir_frame(b,cpu->sp,0,0x3560)) ||
        (!mapped && !dir_frame(b,cpu->sp,off-2u,0x3548)) ||
        !dir_frame(b,cpu->sp,off,0x3141) || !stage_record_saved_bank(b,cpu->sp,off) ||
        !dir_frame(b,cpu->sp,off+4u,0x3117) || !dir_frame(b,cpu->sp,off+6u,0x4f64) ||
        !dir_frame(b,cpu->sp,off+8u,mapped ? 0x4a38 : 0x4c29) ||
        (!mapped && !dir_frame(b,cpu->sp,off+10u,0x4a18)) ||
        !dir_frame(b,cpu->sp,off+(mapped ? 10u : 12u),0x42bc) ||
        !dir_frame(b,cpu->sp,off+(mapped ? 12u : 14u),0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off+(mapped ? 10u : 12u)))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b7eu+j),&v) ||
            b->mpr[3+j]!=v) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof entry;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x355eu+j),&v) || v!=entry[j])
            return THERON_LOADED_ENTRY_INVALID;
    if (sub) for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b86u+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x355e:
        if (!push(b,&c,0x35) || !push(b,&c,0x60)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3b86; n=7; break;
    case 0x3b86: case 0x3b8b:
        if (!theron_v1_scene_cold_bus_read(b,c.pc==0x3b86 ? 0x2030 : 0x2031,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x3b88: case 0x3b8d:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0x3b88 ? 0x3b7c : 0x3b7d,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0x3b90:
        if (!push(b,&c,0x3b) || !push(b,&c,0x91)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3bad; n=8; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3BAD reads the record header through the live stream pointer.
 * $3BA4 initializes the bit reader before the remaining decode. */
/* $3548 and $3655 publish the same decoder, with distinct caller
 * frames. Keep each complete source call chain together. */
static bool stage_record_decode_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    if (!dir_frame(b,sp,off+2u,0x3141) || !stage_record_saved_bank(b,sp,off+2u) ||
        !dir_frame(b,sp,off+6u,0x3117) || !dir_frame(b,sp,off+8u,0x4f64))
        return false;
    if (dir_frame(b,sp,off,0x3548) && dir_frame(b,sp,off+10u,0x4c29) &&
        dir_frame(b,sp,off+12u,0x4a18))
        off+=14u;
    else if (dir_frame(b,sp,off,0x3655) && dir_frame(b,sp,off+10u,0x4a38))
        off+=12u;
    else return false;
    return dir_frame(b,sp,off,0x42bc) && dir_frame(b,sp,off+2u,0x429c) &&
        theron_v1_native_stage_root_frame(b,sp,off);
}

static TheronV1LoadedEntryResult loaded_stage_record_3bad(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x2e,0x85,0x32,0x85,0x34,0xa5,0x2f,0x85,0x33,
        0x85,0x35,0xa0,0x02,0xb1,0x2e,0x85,0x00,0xc8,0xb1,0x2e,0x85,0x01,
        0x38,0xa5,0x00,0xe9,0x05,0x85,0x12,0xa5,0x01,0xe9,0x00,0x85,0x13,
        0x18,0xa5,0x2e,0x69,0x06,0x85,0x2e,0x90,0x02,0xe6,0x2f,0x44,0xc6};
    static const uint8_t init[]={0xa9,0x01,0x85,0x0f,0xa9,0x09,0x85,0x14,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    bool sub=cpu->pc>=0x3ba4u && cpu->pc<=0x3bacu;
    unsigned off=sub ? 4u : 2u;
    if ((sub && !dir_frame(b,cpu->sp,0,0x3bdd)) ||
        !dir_frame(b,cpu->sp,off-2u,0x3b91) ||
        !dir_frame(b,cpu->sp,off,0x3560) || !stage_record_decode_frame(b,cpu->sp,off+2u))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b7eu+j),&v) ||
            b->mpr[3+j]!=v) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3badu+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    if (sub) for (unsigned j=0;j<sizeof init;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3ba4u+j),&v) || v!=init[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define R(a,v) do { if (!theron_v1_scene_cold_bus_read(b,(a),&(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define W(a,v) do { if (!theron_v1_scene_cold_bus_write(b,(a),(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch(c.pc) {
    case 0x3bad: case 0x3bb3: case 0x3bc5: case 0x3bcb: case 0x3bd2:
        R((uint16_t)(0x2000u|((c.pc==0x3bad || c.pc==0x3bd2) ? 0x2e :
          c.pc==0x3bb3 ? 0x2f : c.pc==0x3bc5 ? 0 : 1)),c.a);
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x3baf: case 0x3bb1: case 0x3bb5: case 0x3bb7: case 0x3bbd:
    case 0x3bc2: case 0x3bc9: case 0x3bcf: case 0x3bd6: {
        uint8_t dst=c.pc==0x3baf ? 0x32 : c.pc==0x3bb1 ? 0x34 :
            c.pc==0x3bb5 ? 0x33 : c.pc==0x3bb7 ? 0x35 : c.pc==0x3bbd ? 0 :
            c.pc==0x3bc2 ? 1 : c.pc==0x3bc9 ? 0x12 : c.pc==0x3bcf ? 0x13 : 0x2e;
        W((uint16_t)(0x2000u|dst),c.a); c.pc+=2; n=4; break;
    }
    case 0x3bb9: c.y=2; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x3bbb: case 0x3bc0:
        R(0x202e,lo); R(0x202f,hi);
        R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a);
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x3bbf: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x3bc4: c.p|=1u; ++c.pc; n=2; break;
    case 0x3bc7: case 0x3bcd: adc(&c,(uint8_t)~(c.pc==0x3bc7 ? 5u : 0u));
        c.pc+=2; n=2; break;
    case 0x3bd1: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x3bd4: adc(&c,6); c.pc+=2; n=2; break;
    case 0x3bd8: c.pc=(c.p&1u) ? 0x3bda : 0x3bdc; n=(c.p&1u) ? 2u : 4u; break;
    case 0x3bda: R(0x202f,v); ++v; W(0x202f,v); nz(&c,v); c.pc+=2; n=6; break;
    case 0x3bdc:
        if (!push(b,&c,0x3b) || !push(b,&c,0xdd)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3ba4; n=8; break;
    case 0x3ba4: case 0x3ba8:
        c.a=c.pc==0x3ba4 ? 1 : 9; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x3ba6: case 0x3baa:
        W(c.pc==0x3ba6 ? 0x200f : 0x2014,c.a); c.pc+=2; n=4; break;
    case 0x3bac:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=0xdd || hi!=0x3b)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3bde; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3BDE stores two bytes through the live destination pointer and
 * advances it before calling the bit reader at $3C2A. */
static TheronV1LoadedEntryResult loaded_stage_record_3bde(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xc2,0xa5,0x30,0x91,0x34,0xc8,0xa5,0x31,0x91,0x34,
        0x18,0xa5,0x34,0x69,0x02,0x85,0x34,0x90,0x02,0xe6,0x35,0x44,0x35};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x3b91) || !dir_frame(b,cpu->sp,2,0x3560) ||
        !stage_record_decode_frame(b,cpu->sp,4))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b7eu+j),&v) ||
            b->mpr[3+j]!=v) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3bdeu+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define R(a,v) do { if (!theron_v1_scene_cold_bus_read(b,(a),&(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define W(a,v) do { if (!theron_v1_scene_cold_bus_write(b,(a),(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch(c.pc) {
    case 0x3bde: c.y=0; ++c.pc; n=2; break;
    case 0x3bdf: case 0x3be4: case 0x3be9: R(c.pc==0x3bdf ? 0x2030 :
        c.pc==0x3be4 ? 0x2031 : 0x2034,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x3be1: case 0x3be6:
        R(0x2034,lo); R(0x2035,hi);
        W((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a); c.pc+=2; n=7; break;
    case 0x3be3: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x3be8: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x3beb: adc(&c,2); c.pc+=2; n=2; break;
    case 0x3bed: W(0x2034,c.a); c.pc+=2; n=4; break;
    case 0x3bef: c.pc=(c.p&1u) ? 0x3bf1 : 0x3bf3; n=(c.p&1u) ? 2u : 4u; break;
    case 0x3bf1: R(0x2035,v); ++v; W(0x2035,v); nz(&c,v); c.pc+=2; n=6; break;
    case 0x3bf3:
        if (!push(b,&c,0x3b) || !push(b,&c,0xf4)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3c2a; n=8; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3C2A reads the next bit group from the live compressed stream.
 * Each rotate and branch remains separately timed for IRQ arbitration. */
static TheronV1LoadedEntryResult loaded_stage_record_3c2a(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x64,0x10,0xa4,0x14,0xa2,0x08,0xc6,0x0f,0xf0,0x0a,
        0x26,0x0e,0x26,0x10,0x26,0x11,0x88,0xd0,0xf3,0x60,
        0xb2,0x2e,0x85,0x0e,0xe6,0x2e,0xd0,0x02,0xe6,0x2f,0x86,0x0f,
        0xa5,0x12,0xd0,0x02,0xc6,0x13,0xc6,0x12,0xd0,0xe0,0xa5,0x13,0xd0,0xdc,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        (!dir_frame(b,cpu->sp,0,0x3bf4) && !dir_frame(b,cpu->sp,0,0x3c0e)) || !dir_frame(b,cpu->sp,2,0x3b91) ||
        !dir_frame(b,cpu->sp,4,0x3560) || !stage_record_decode_frame(b,cpu->sp,6))
        return THERON_LOADED_ENTRY_INVALID;
    bool copy=dir_frame(b,cpu->sp,0,0x3c0e);
    uint8_t v,lo,hi;
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b7eu+j),&v) ||
            b->mpr[3+j]!=v) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3c2au+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define R(a,v) do { if (!theron_v1_scene_cold_bus_read(b,(a),&(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define W(a,v) do { if (!theron_v1_scene_cold_bus_write(b,(a),(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch(c.pc) {
    case 0x3c2a: W(0x2010,0); c.pc+=2; n=4; break;
    case 0x3c2c: R(0x2014,c.y); nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x3c2e: c.x=8; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x3c30: case 0x3c46: case 0x3c4e: case 0x3c50:
        R((uint16_t)(0x2000u|(c.pc==0x3c30 ? 0x0fu : c.pc==0x3c46 ? 0x2fu :
            c.pc==0x3c4e ? 0x13u : 0x12u)),v);
        if (c.pc==0x3c46) ++v; else --v;
        W((uint16_t)(0x2000u|(c.pc==0x3c30 ? 0x0fu : c.pc==0x3c46 ? 0x2fu :
            c.pc==0x3c4e ? 0x13u : 0x12u)),v);
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x3c32: c.pc=(c.p&2u) ? 0x3c3e : 0x3c34; n=(c.p&2u) ? 4u : 2u; break;
    case 0x3c34: case 0x3c36: case 0x3c38: {
        uint16_t a=(uint16_t)(0x2000u|(c.pc==0x3c34 ? 0x0eu : c.pc==0x3c36 ? 0x10u : 0x11u));
        R(a,v);
        unsigned shifted=((unsigned)v<<1)|(c.p&1u);
        c.p=(uint8_t)((c.p&~1u)|((shifted>>8)&1u)); v=(uint8_t)shifted;
        W(a,v); nz(&c,v); c.pc+=2; n=6; break;
    }
    case 0x3c3a: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x3c3b: c.pc=(c.p&2u) ? 0x3c3d : 0x3c30; n=(c.p&2u) ? 2u : 4u; break;
    case 0x3c3e:
        R(0x202e,lo); R(0x202f,hi); R((uint16_t)(lo|((uint16_t)hi<<8)),c.a);
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x3c40: W(0x200e,c.a); c.pc+=2; n=4; break;
    case 0x3c42: R(0x202e,v); ++v; W(0x202e,v); nz(&c,v); c.pc+=2; n=6; break;
    case 0x3c44: c.pc=(c.p&2u) ? 0x3c46 : 0x3c48; n=(c.p&2u) ? 2u : 4u; break;
    case 0x3c48: W(0x200f,c.x); c.pc+=2; n=4; break;
    case 0x3c4a: case 0x3c54:
        R(c.pc==0x3c4a ? 0x2012 : 0x2013,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x3c4c: c.pc=(c.p&2u) ? 0x3c4e : 0x3c50; n=(c.p&2u) ? 2u : 4u; break;
    case 0x3c52: case 0x3c56:
        c.pc=(c.p&2u) ? (c.pc==0x3c52 ? 0x3c54 : 0x3c58) : 0x3c34;
        n=(c.p&2u) ? 2u : 4u; break;
    case 0x3c3d: case 0x3c58:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=(copy ? 0x0e : 0xf4) || hi!=(copy ? 0x3c : 0x3b))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=copy ? 0x3c0f : 0x3bf5; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3BF5 selects the next stream operation. The empty path returns
 * through $3B91 and computes the consumed byte count at $3B92. */
static TheronV1LoadedEntryResult loaded_stage_record_3bf5(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t branch[]={0xa5,0x10,0xd0,0x0a,0xa5,0x11,0xc9,0x01,
        0xd0,0x04,0xe6,0x14,0x80,0xf0,0xa5,0x12,0x05,0x13,0xf0,0x20};
    static const uint8_t tail[]={0x38,0xa5,0x30,0xed,0x7c,0x3b,0x8d,0x7c,0x3b,
        0xa5,0x31,0xed,0x7d,0x3b,0x8d,0x7d,0x3b,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    bool end=cpu->pc>=0x3b92u && cpu->pc<=0x3ba3u;
    unsigned off=end ? 0u : 2u;
    if ((end && !dir_frame(b,cpu->sp,0,0x3560)) ||
        (!end && (!dir_frame(b,cpu->sp,0,0x3b91) || !dir_frame(b,cpu->sp,2,0x3560))) ||
        !stage_record_decode_frame(b,cpu->sp,off+2u))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b7eu+j),&v) ||
            b->mpr[3+j]!=v) return THERON_LOADED_ENTRY_INVALID;
    const uint8_t *code=end ? tail : branch;
    unsigned len=end ? sizeof tail : sizeof branch;
    uint16_t base=end ? 0x3b92 : 0x3bf5;
    for (unsigned j=0;j<len;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define R(a,v) do { if (!theron_v1_scene_cold_bus_read(b,(a),&(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define W(a,v) do { if (!theron_v1_scene_cold_bus_write(b,(a),(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch(c.pc) {
    case 0x3bf5: case 0x3bf9: case 0x3c03:
        R(c.pc==0x3bf5 ? 0x2010 : c.pc==0x3bf9 ? 0x2011 : 0x2012,c.a);
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x3bf7: c.pc=(c.p&2u) ? 0x3bf9 : 0x3c03; n=(c.p&2u) ? 2u : 4u; break;
    case 0x3bfb: compare(&c,1); c.pc+=2; n=2; break;
    case 0x3bfd: c.pc=(c.p&2u) ? 0x3bff : 0x3c03; n=(c.p&2u) ? 2u : 4u; break;
    case 0x3bff: R(0x2014,v); ++v; W(0x2014,v); nz(&c,v); c.pc=0x3c01; n=6; break;
    case 0x3c01: c.pc=0x3bf3; n=4; break;
    case 0x3c05: R(0x2013,v); c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x3c07: c.pc=(c.p&2u) ? 0x3c29 : 0x3c09; n=(c.p&2u) ? 4u : 2u; break;
    case 0x3c09:
        if (!push(b,&c,0x3c) || !push(b,&c,0x0a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3c83; n=8; break;
    case 0x3c29:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=0x91 || hi!=0x3b)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3b92; n=7; break;
    case 0x3b92: c.p|=1u; ++c.pc; n=2; break;
    case 0x3b93: case 0x3b9b:
        R(c.pc==0x3b93 ? 0x2030 : 0x2031,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x3b95: case 0x3b9d:
        R(c.pc==0x3b95 ? 0x3b7c : 0x3b7d,v);
        adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
    case 0x3b98: case 0x3ba0:
        W(c.pc==0x3b98 ? 0x3b7c : 0x3b7d,c.a); c.pc+=3; n=5; break;
    case 0x3ba3:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=0x60 || hi!=0x35)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3561; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3C83 emits one stream byte, temporarily selecting the destination
 * banks when the destination address requires them. */
static TheronV1LoadedEntryResult loaded_stage_record_3c83(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t emit[]={0xa5,0x11,0xf0,0x02,0x10,0x0d,0x44,0xe3,
        0xa5,0x10,0x92,0x30,0xe6,0x30,0xd0,0x02,0xe6,0x31,0x60};
    static const uint8_t banks[]={0xad,0x82,0x3b,0x53,0x08,0xad,0x83,0x3b,0x53,0x10,
        0xad,0x84,0x3b,0x53,0x20,0xad,0x85,0x3b,0x53,0x40,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    bool sub=cpu->pc>=0x3c6eu && cpu->pc<=0x3c82u;
    unsigned off=sub ? 4u : 2u;
    bool backref=sub && dir_frame(b,cpu->sp,0,0x3cde);
    bool copy=dir_frame(b,cpu->sp,sub ? 2u : 0u,0x3c24);
    if ((sub && !backref && !dir_frame(b,cpu->sp,0,0x3c8a)) ||
        !dir_frame(b,cpu->sp,off-2u,copy ? 0x3c24 : 0x3c0a) || !dir_frame(b,cpu->sp,off,0x3b91) ||
        !dir_frame(b,cpu->sp,off+2u,0x3560) || !stage_record_decode_frame(b,cpu->sp,off+4u))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    for (unsigned j=0;j<sizeof emit;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3c83u+j),&v) || v!=emit[j])
            return THERON_LOADED_ENTRY_INVALID;
    if (sub) for (unsigned j=0;j<sizeof banks;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3c6eu+j),&v) || v!=banks[j])
            return THERON_LOADED_ENTRY_INVALID;
    /* Before each TAM, only earlier windows have changed. */
    unsigned changed=0;
    if (sub) {
        static const uint16_t done[]={0x3c73,0x3c78,0x3c7d,0x3c82};
        for (unsigned j=0;j<4;j++) if (cpu->pc>=done[j]) ++changed;
    } else if (cpu->pc>=0x3c8bu) changed=4;
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)((j<changed ? 0x3b82u : 0x3b7eu)+j),&v) ||
            b->mpr[3+j]!=v) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define R(a,v) do { if (!theron_v1_scene_cold_bus_read(b,(a),&(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define W(a,v) do { if (!theron_v1_scene_cold_bus_write(b,(a),(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch(c.pc) {
    case 0x3c83: case 0x3c8b:
        R(c.pc==0x3c83 ? 0x2011 : 0x2010,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x3c85: c.pc=(c.p&2u) ? 0x3c89 : 0x3c87; n=(c.p&2u) ? 4u : 2u; break;
    case 0x3c87:
        c.pc=(c.p&0x80u) ? 0x3c89 : 0x3c96; n=(c.p&0x80u) ? 2u : 4u; break;
    case 0x3c89:
        if (!push(b,&c,0x3c) || !push(b,&c,0x8a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3c6e; n=8; break;
    case 0x3c6e: case 0x3c73: case 0x3c78: case 0x3c7d:
        R((uint16_t)(0x3b82u+(c.pc-0x3c6eu)/5u),c.a); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3c71: case 0x3c76: case 0x3c7b: case 0x3c80:
        if (!theron_v1_scene_cold_bus_set_mpr(b,3+(c.pc-0x3c71u)/5u,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=5; break;
    case 0x3c8d: R(0x2030,lo); R(0x2031,hi); W((uint16_t)(lo|((uint16_t)hi<<8)),c.a);
        c.pc+=2; n=7; break;
    case 0x3c8f: case 0x3c93:
        R(c.pc==0x3c8f ? 0x2030 : 0x2031,v); ++v;
        W(c.pc==0x3c8f ? 0x2030 : 0x2031,v); nz(&c,v); c.pc+=2; n=6; break;
    case 0x3c91: c.pc=(c.p&2u) ? 0x3c93 : 0x3c95; n=(c.p&2u) ? 2u : 4u; break;
    case 0x3c82: case 0x3c95:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) ||
            (c.pc==0x3c82 ? (lo!=(backref ? 0xde : 0x8a) || hi!=0x3c) : (lo!=(copy ? 0x24 : 0x0a) || hi!=0x3c)))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=c.pc==0x3c82 ? (backref ? 0x3cdf : 0x3c8b) : copy ? 0x3c25 : 0x3c0b; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3C0B restores the stream banks before reading the next group. */
static TheronV1LoadedEntryResult loaded_stage_record_3c0b(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t entry[]={0x44,0x4c,0x44,0x1b};
    static const uint8_t banks[]={0xad,0x7e,0x3b,0x53,0x08,0xad,0x7f,0x3b,0x53,0x10,
        0xad,0x80,0x3b,0x53,0x20,0xad,0x81,0x3b,0x53,0x40,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    bool sub=cpu->pc>=0x3c59u && cpu->pc<=0x3c6du;
    bool backref=sub && dir_frame(b,cpu->sp,0,0x3cbb);
    unsigned off=backref ? 4u : sub ? 2u : 0u;
    bool copy=sub && dir_frame(b,cpu->sp,0,0x3c26);
    if ((backref && !dir_frame(b,cpu->sp,2,0x3c0a) && !dir_frame(b,cpu->sp,2,0x3c24)) ||
        (sub && !copy && !backref && !dir_frame(b,cpu->sp,0,0x3c0c)) ||
        !dir_frame(b,cpu->sp,off,0x3b91) || !dir_frame(b,cpu->sp,off+2u,0x3560) ||
        !stage_record_decode_frame(b,cpu->sp,off+4u))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    for (unsigned j=0;j<sizeof entry;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3c0bu+j),&v) || v!=entry[j])
            return THERON_LOADED_ENTRY_INVALID;
    if (sub) for (unsigned j=0;j<sizeof banks;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3c59u+j),&v) || v!=banks[j])
            return THERON_LOADED_ENTRY_INVALID;
    unsigned changed=cpu->pc==0x3c0du ? 4u : 0u;
    if (sub) {
        static const uint16_t done[]={0x3c5e,0x3c63,0x3c68,0x3c6d};
        for (unsigned j=0;j<4;j++) if (cpu->pc>=done[j]) ++changed;
    }
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)((backref || j<changed ? 0x3b7eu : 0x3b82u)+j),&v) ||
            b->mpr[3+j]!=v) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x3c0b:
        if (!push(b,&c,0x3c) || !push(b,&c,0x0c)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3c59; n=8; break;
    case 0x3c0d:
        if (!push(b,&c,0x3c) || !push(b,&c,0x0e)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3c2a; n=8; break;
    case 0x3c59: case 0x3c5e: case 0x3c63: case 0x3c68:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b7eu+(c.pc-0x3c59u)/5u),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3c5c: case 0x3c61: case 0x3c66: case 0x3c6b:
        if (!theron_v1_scene_cold_bus_set_mpr(b,3+(c.pc-0x3c5cu)/5u,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=5; break;
    case 0x3c6d:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=(backref ? 0xbb : copy ? 0x26 : 0x0c) || hi!=0x3c)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=backref ? 0x3cbc : copy ? 0x3c27 : 0x3c0d; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3C0F selects another output group before repeating the record loop. */
static TheronV1LoadedEntryResult loaded_stage_record_3c0f(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x10,0xd0,0x0a,0xa5,0x11,0xc9,0x01,
        0xd0,0x04,0xe6,0x14,0x80,0xf0,0xa5,0x12,0x05,0x13,0xf0,0x06,
        0x44,0x5e,0x44,0x32,0x80,0xb5};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x3b91) || !dir_frame(b,cpu->sp,2,0x3560) ||
        !stage_record_decode_frame(b,cpu->sp,4))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)((cpu->pc==0x3c25u ? 0x3b82u : 0x3b7eu)+j),&v) ||
            b->mpr[3+j]!=v) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3c0fu+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define R(a,v) do { if (!theron_v1_scene_cold_bus_read(b,(a),&(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define W(a,v) do { if (!theron_v1_scene_cold_bus_write(b,(a),(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch(c.pc) {
    case 0x3c0f: case 0x3c13: case 0x3c1d:
        R(c.pc==0x3c0f ? 0x2010 : c.pc==0x3c13 ? 0x2011 : 0x2012,c.a);
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x3c11: case 0x3c17:
        c.pc=(c.p&2u) ? (c.pc==0x3c11 ? 0x3c13 : 0x3c19) : 0x3c1d;
        n=(c.p&2u) ? 2u : 4u; break;
    case 0x3c15: compare(&c,1); c.pc+=2; n=2; break;
    case 0x3c19: R(0x2014,v); ++v; W(0x2014,v); nz(&c,v); c.pc+=2; n=6; break;
    case 0x3c1b: c.pc=0x3c0d; n=4; break;
    case 0x3c1f: R(0x2013,v); c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x3c21: c.pc=(c.p&2u) ? 0x3c29 : 0x3c23; n=(c.p&2u) ? 4u : 2u; break;
    case 0x3c23: case 0x3c25:
        if (!push(b,&c,0x3c) || !push(b,&c,c.pc==0x3c23 ? 0x24 : 0x26))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=c.pc==0x3c23 ? 0x3c83 : 0x3c59; n=8; break;
    case 0x3c27: c.pc=0x3bde; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3C96 resolves a back-reference using the live bit reader. */
static TheronV1LoadedEntryResult loaded_stage_record_3c96(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x38,0xa5,0x10,0xe9,0x01,0x85,0x10,0xa5,0x11,
        0xe9,0x01,0x85,0x11,0x06,0x10,0x26,0x11,0x18,0xa5,0x10,0x65,0x32,
        0x85,0x10,0xa5,0x11,0x65,0x33,0x85,0x11,0x85,0x37,0xa5,0x10,0x85,
        0x36,0x44,0x9d};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        (!dir_frame(b,cpu->sp,0,0x3c0a) && !dir_frame(b,cpu->sp,0,0x3c24)) || !dir_frame(b,cpu->sp,2,0x3b91) ||
        !dir_frame(b,cpu->sp,4,0x3560) || !stage_record_decode_frame(b,cpu->sp,6))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b7eu+j),&v) ||
            b->mpr[3+j]!=v) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3c96u+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define R(a,v) do { if (!theron_v1_scene_cold_bus_read(b,(a),&(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define W(a,v) do { if (!theron_v1_scene_cold_bus_write(b,(a),(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch(c.pc) {
    case 0x3c96: c.p|=1u; ++c.pc; n=2; break;
    case 0x3c97: case 0x3c9d: case 0x3ca8: case 0x3cae: case 0x3cb6:
        R(c.pc==0x3c97 || c.pc==0x3ca8 || c.pc==0x3cb6 ? 0x2010 : 0x2011,c.a);
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x3c99: case 0x3c9f: adc(&c,0xfe); c.pc+=2; n=2; break;
    case 0x3c9b: case 0x3ca1: case 0x3cac: case 0x3cb2: case 0x3cb4: case 0x3cb8:
        W((uint16_t)(0x2000u|(c.pc==0x3c9b || c.pc==0x3cac ? 0x10 :
          c.pc==0x3ca1 || c.pc==0x3cb2 ? 0x11 : c.pc==0x3cb4 ? 0x37 : 0x36)),c.a);
        c.pc+=2; n=4; break;
    case 0x3ca3: case 0x3ca5: {
        uint16_t a=c.pc==0x3ca3 ? 0x2010 : 0x2011;
        R(a,v); unsigned t=((unsigned)v<<1)|(c.pc==0x3ca5 ? c.p&1u : 0u);
        c.p=(uint8_t)((c.p&~1u)|((t>>8)&1u)); v=(uint8_t)t; W(a,v); nz(&c,v); c.pc+=2; n=6; break;
    }
    case 0x3ca7: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x3caa: case 0x3cb0:
        R(c.pc==0x3caa ? 0x2032 : 0x2033,v); adc(&c,v); c.pc+=2; n=4; break;
    case 0x3cba:
        if (!push(b,&c,0x3c) || !push(b,&c,0xbb)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3c59; n=8; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3CBC reads a back-reference and copies through the selected banks.
 * The loop uses live source bytes so overlapping copies retain source order. */
static TheronV1LoadedEntryResult loaded_stage_record_3cbc(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xc2,0xb1,0x36,0x85,0x02,0xc8,0xb1,0x36,0x85,0x03,0x38,0xc8,0xb1,0x36,0xe5,0x02,0x85,0x04,0xc8,0xb1,0x36,0xe5,0x03,0x85,0x05,0xa5,0x02,0x85,0x36,0xa5,0x03,0x85,0x37,0x44,0x8f,0xa6,0x04,0xf0,0x1f,0xc2,0xb1,0x36,0x91,0x30,0xc8,0xca,0xd0,0xf8,0x18,0xa5,0x36,0x65,0x04,0x85,0x36,0x90,0x02,0xe6,0x37,0x18,0xa5,0x30,0x65,0x04,0x85,0x30,0x90,0x02,0xe6,0x31};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    if ((!dir_frame(b,cpu->sp,0,0x3c0a) && !dir_frame(b,cpu->sp,0,0x3c24)) ||
        !dir_frame(b,cpu->sp,2,0x3b91) || !dir_frame(b,cpu->sp,4,0x3560) ||
        !stage_record_decode_frame(b,cpu->sp,6))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)((cpu->pc>=0x3cdfu ? 0x3b82u : 0x3b7eu)+j),&v) ||
            b->mpr[3+j]!=v) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3cbcu+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define R(a,v) do { if (!theron_v1_scene_cold_bus_read(b,(a),&(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define W(a,v) do { if (!theron_v1_scene_cold_bus_write(b,(a),(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define IND(z,y) do { R((uint16_t)(0x2000u|(z)),lo); R((uint16_t)(0x2000u|((z)+1u)),hi); v=(uint8_t)0; } while (0)
    switch(c.pc) {
    case 0x3cbd: case 0x3cc2: case 0x3cc8: case 0x3ccf: case 0x3ce4:
        IND(0x36,c.y);
        R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x3cbf: case 0x3cc4: case 0x3ccc: case 0x3cd3: case 0x3cd7: case 0x3cdb:
        W((uint16_t)(0x2000u|(c.pc==0x3cbf ? 2 : c.pc==0x3cc4 ? 3 : c.pc==0x3ccc ? 4 :
          c.pc==0x3cd3 ? 5 : c.pc==0x3cd7 ? 0x36 : 0x37)),c.a);
        c.pc+=2; n=4; break;
    case 0x3cc1: case 0x3cc7: case 0x3cce: case 0x3ce8:
        ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x3cc6: case 0x3cec: case 0x3cf7:
        if (c.pc==0x3cc6) c.p|=1u; else c.p&=(uint8_t)~1u;
        ++c.pc; n=2; break;
    case 0x3cca: case 0x3cd1:
        R(c.pc==0x3cca ? 0x2002 : 0x2003,v); adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
    case 0x3cd5: case 0x3cd9: case 0x3ced: case 0x3cf8:
        R(c.pc==0x3cd5 ? 0x2002 : c.pc==0x3cd9 ? 0x2003 : c.pc==0x3ced ? 0x2036 : 0x2030,c.a);
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x3cdd:
        if (!push(b,&c,0x3c) || !push(b,&c,0xde)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3c6e; n=8; break;
    case 0x3cbc: case 0x3ce3: c.y=0; ++c.pc; n=2; break;
    case 0x3cdf:
        R(0x2004,c.x); nz(&c,c.x); c.pc+=2; n=4; break;
    case 0x3ce1: c.pc=(c.p&2u) ? 0x3d02 : 0x3ce3; n=(c.p&2u) ? 4u : 2u; break;
    case 0x3ce6:
        IND(0x30,c.y);
        W((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a); c.pc+=2; n=7; break;
    case 0x3ce9: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x3cea: c.pc=(c.p&2u) ? 0x3cec : 0x3ce4; n=(c.p&2u) ? 2u : 4u; break;
    case 0x3cef: case 0x3cfa:
        R(0x2004,v); adc(&c,v); c.pc+=2; n=4; break;
    case 0x3cf1: case 0x3cfc:
        W(c.pc==0x3cf1 ? 0x2036 : 0x2030,c.a); c.pc+=2; n=4; break;
    case 0x3cf3: case 0x3cfe: {
        bool carry=(c.p&1u)!=0;
        c.pc=c.pc==0x3cf3 ? (carry ? 0x3cf5 : 0x3cf7) : (carry ? 0x3d00 : 0x3d02);
        n=carry ? 2u : 4u; break;
    }
    case 0x3cf5: case 0x3d00:
        R(c.pc==0x3cf5 ? 0x2037 : 0x2031,v); ++v;
        W(c.pc==0x3cf5 ? 0x2037 : 0x2031,v); nz(&c,v); c.pc+=2; n=6; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef W
#undef IND
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3D02 transfers the whole-page part of a back-reference. The TII
 * instruction copies in address order and blocks IRQ sampling until done. */
static TheronV1LoadedEntryResult loaded_stage_record_3d02(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t head[]={0xa6,0x05,0xf0,0x24,0xa5,0x36,0x8d,0x1e,0x3d,
        0xa5,0x37,0x8d,0x1f,0x3d,0xa5,0x30,0x8d,0x20,0x3d,0xa5,0x31,0x8d,
        0x21,0x3d,0x8e,0x23,0x3d,0x73};
    static const uint8_t tail[]={0x18,0x8a,0x65,0x31,0x85,0x31,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        (!dir_frame(b,cpu->sp,0,0x3c0a) && !dir_frame(b,cpu->sp,0,0x3c24)) ||
        !dir_frame(b,cpu->sp,2,0x3b91) || !dir_frame(b,cpu->sp,4,0x3560) ||
        !stage_record_decode_frame(b,cpu->sp,6))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi,dl,dh,ll,lh;
    for (unsigned j=0;j<4;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b82u+j),&v) ||
            b->mpr[3+j]!=v) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof head;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3d02u+j),&v) || v!=head[j])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof tail;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3d24u+j),&v) || v!=tail[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define R(a,v) do { if (!theron_v1_scene_cold_bus_read(b,(a),&(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define W(a,v) do { if (!theron_v1_scene_cold_bus_write(b,(a),(v))) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch(c.pc) {
    case 0x3d02: R(0x2005,c.x); nz(&c,c.x); c.pc+=2; n=4; break;
    case 0x3d04: c.pc=(c.p&2u) ? 0x3d2a : 0x3d06; n=(c.p&2u) ? 4u : 2u; break;
    case 0x3d06: case 0x3d0b: case 0x3d10: case 0x3d15:
        R(c.pc==0x3d06 ? 0x2036 : c.pc==0x3d0b ? 0x2037 : c.pc==0x3d10 ? 0x2030 : 0x2031,c.a);
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x3d08: case 0x3d0d: case 0x3d12: case 0x3d17:
        W(c.pc==0x3d08 ? 0x3d1e : c.pc==0x3d0d ? 0x3d1f : c.pc==0x3d12 ? 0x3d20 : 0x3d21,c.a);
        c.pc+=3; n=5; break;
    case 0x3d1a: W(0x3d23,c.x); c.pc+=3; n=5; break;
    case 0x3d1d: {
        R(0x3d1e,lo); R(0x3d1f,hi); R(0x3d20,dl); R(0x3d21,dh);
        R(0x3d22,ll); R(0x3d23,lh);
        if (ll!=0 || lh!=c.x || !lh) return THERON_LOADED_ENTRY_INVALID;
        uint16_t src=(uint16_t)(lo|((uint16_t)hi<<8));
        uint16_t dst=(uint16_t)(dl|((uint16_t)dh<<8));
        unsigned len=(unsigned)lh<<8;
        /* Preflight only CD RAM. Bytes written earlier by this same TII can
         * be read even when the original destination was uninitialized. */
        uint8_t written[THERON_COLD_BUS_CD_BYTES/8u]={0};
        for (unsigned j=0;j<len;j++) {
            uint16_t sa=(uint16_t)(src+j),da=(uint16_t)(dst+j);
            unsigned sb=b->mpr[sa>>13],db=b->mpr[da>>13];
            if (sb<0x68u || sb>0x87u || db<0x68u || db>0x87u)
                return THERON_LOADED_ENTRY_INVALID;
            unsigned si=(sb-0x68u)*8192u+(sa&0x1fffu);
            unsigned di=(db-0x68u)*8192u+(da&0x1fffu);
            if (!(written[si>>3]&(1u<<(si&7u)))) R(sa,v);
            written[di>>3]|=(uint8_t)(1u<<(di&7u));
        }
        for (unsigned j=0;j<len;j++) {
            R((uint16_t)(src+j),v); W((uint16_t)(dst+j),v);
        }
        c.pc=0x3d24; n=17u+6u*len; break;
    }
    case 0x3d24: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x3d25: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x3d26: R(0x2031,v); adc(&c,v); c.pc+=2; n=4; break;
    case 0x3d28: W(0x2031,c.a); c.pc+=2; n=4; break;
    case 0x3d2a:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) ||
            (lo!=0x0a && lo!=0x24) || hi!=0x3c) return THERON_LOADED_ENTRY_INVALID;
        c.pc=lo==0x24 ? 0x3c25 : 0x3c0b; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

static TheronV1LoadedEntryResult loaded_stage_record_3547(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t call[]={0x44,0x05};
    static const uint8_t code[]={0x64,0x2d,0xa9,0x00,0x85,0x28,0xa9,0x60,0x85,0x29,0x20,0x59,0x3c};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    bool sub=cpu->pc>=0x354eu && cpu->pc<=0x3556u;
    unsigned off=sub ? 2u : 0u;
    bool mapped_caller=sub && dir_frame(b,cpu->sp,0,0x3655);
    if ((sub && !mapped_caller && !dir_frame(b,cpu->sp,0,0x3548)) ||
        !dir_frame(b,cpu->sp,off,0x3141) ||
        !dir_frame(b,cpu->sp,off+4u,0x3117) || !dir_frame(b,cpu->sp,off+6u,0x4f64) ||
        !dir_frame(b,cpu->sp,off+8u,mapped_caller ? 0x4a38 : 0x4c29) ||
        (!mapped_caller && !dir_frame(b,cpu->sp,off+10u,0x4a18)) ||
        !dir_frame(b,cpu->sp,off+(mapped_caller ? 10u : 12u),0x42bc) ||
        !dir_frame(b,cpu->sp,off+(mapped_caller ? 12u : 14u),0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off+(mapped_caller ? 10u : 12u)))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+off+3u)),&v) ||
        v!=0x80) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<4;j++) {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b7eu + j +
            (mapped_caller ? 4u : 0u)),&v) || b->mpr[3+j]!=v)
            return THERON_LOADED_ENTRY_INVALID;
    }
    const uint8_t *bytes=sub ? code : call;
    unsigned size=sub ? sizeof code : sizeof call;
    uint16_t base=sub ? 0x354e : 0x3547;
    for (unsigned j=0;j<size;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=bytes[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x3547:
        if (!push(b,&c,0x35) || !push(b,&c,0x48)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x354e; n=8; break;
    case 0x354e: case 0x3552: case 0x3556:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0x354e ? 0x202d :
            c.pc==0x3552 ? 0x2028 : 0x2029,c.pc==0x354e ? 0 : c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 0x3550: case 0x3554:
        c.a=c.pc==0x3550 ? 0 : 0x60; nz(&c,c.a); c.pc+=2; n=2; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3565 remaps the four CD windows and records each live bank. */
static TheronV1LoadedEntryResult loaded_stage_record_3545(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t call[]={0x44,0x1e};
    static const uint8_t code[]={0x18,0xa9,0x14,0x6d,0x08,0x30,0x8d,0x7e,0x3b,
        0x53,0x08,0x1a,0x8d,0x7f,0x3b,0x53,0x10,0x1a,0x8d,0x80,0x3b,
        0x53,0x20,0x1a,0x8d,0x81,0x3b,0x53,0x40,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    bool sub=cpu->pc>=0x3565u && cpu->pc<=0x3582u;
    unsigned off=sub ? 2u : 0u;
    if ((sub && !dir_frame(b,cpu->sp,0,0x3546)) ||
        !dir_frame(b,cpu->sp,off,0x3141) ||
        !dir_frame(b,cpu->sp,off+4u,0x3117) || !dir_frame(b,cpu->sp,off+6u,0x4f64) ||
        !dir_frame(b,cpu->sp,off+8u,0x4c29) || !dir_frame(b,cpu->sp,off+10u,0x4a18) ||
        !dir_frame(b,cpu->sp,off+12u,0x42bc) || !dir_frame(b,cpu->sp,off+14u,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off+12u))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+off+3u)),&v) ||
        v!=0x80) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<4;j++) {
        static const uint16_t done[]={0x3570,0x3576,0x357c,0x3582};
        uint8_t expected=(uint8_t)(0x68u+j);
        if (sub && cpu->pc>=done[j] &&
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3b7e + j),&expected))
            return THERON_LOADED_ENTRY_INVALID;
        if (b->mpr[3+j]!=expected) return THERON_LOADED_ENTRY_INVALID;
    }
    const uint8_t *bytes=sub ? code : call;
    unsigned size=sub ? sizeof code : sizeof call;
    uint16_t base=sub ? 0x3565 : 0x3545;
    for (unsigned j=0;j<size;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=bytes[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch(c.pc) {
    case 0x3545:
        if (!push(b,&c,0x35) || !push(b,&c,0x46)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3565; n=8; break;
    case 0x3565: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x3566: c.a=0x14; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x3568:
        if (!theron_v1_scene_cold_bus_read(b,0x3008,&v)) return THERON_LOADED_ENTRY_INVALID;
        adc(&c,v); c.pc+=3; n=5; break;
    case 0x356b: case 0x3571: case 0x3577: case 0x357d:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x3b7e + (c.pc-0x356b)/6),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0x356e: case 0x3574: case 0x357a: case 0x3580: {
        unsigned page=3+(c.pc-0x356e)/6;
        if (!theron_v1_scene_cold_bus_set_mpr(b,page,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=5; break;
    }
    case 0x3570: case 0x3576: case 0x357c:
        ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x3582:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=0x46 || hi!=0x35)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3547; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $34CC saves the four live CD RAM mappings before the stage setup. */
static TheronV1LoadedEntryResult loaded_stage_record_3530(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t maincode[]={0x20,0xcc,0x34,0xa9,0x00,0x85,0x2e,
        0xa9,0x60,0x85,0x2f,0xad,0x02,0x30,0x85,0x30,0xad,0x03,0x30,0x85,0x31};
    static const uint8_t save[]={0x43,0x08,0x8d,0x82,0x3b,0x43,0x10,0x8d,0x83,0x3b,
        0x43,0x20,0x8d,0x84,0x3b,0x43,0x40,0x8d,0x85,0x3b,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x68 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
    bool sub=cpu->pc>=0x34ccu && cpu->pc<=0x34e0u;
    unsigned off=sub ? 2u : 0u;
    uint8_t bank;
    if ((sub && !dir_frame(b,cpu->sp,0,0x3532)) ||
        !dir_frame(b,cpu->sp,off,0x3141) ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+off+3u)),&bank) ||
        bank!=0x80 || !dir_frame(b,cpu->sp,off+4u,0x3117) ||
        !dir_frame(b,cpu->sp,off+6u,0x4f64) || !dir_frame(b,cpu->sp,off+8u,0x4c29) ||
        !dir_frame(b,cpu->sp,off+10u,0x4a18) || !dir_frame(b,cpu->sp,off+12u,0x42bc) ||
        !dir_frame(b,cpu->sp,off+14u,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off+12u))
        return THERON_LOADED_ENTRY_INVALID;
    const uint8_t *code=sub ? save : maincode;
    unsigned size=sub ? sizeof save : sizeof maincode;
    uint16_t base=sub ? 0x34cc : 0x3530;
    for (unsigned j=0;j<size;j++) {
        uint8_t v;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch(c.pc) {
    case 0x3530:
        if (!push(b,&c,0x35) || !push(b,&c,0x32)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x34cc; n=7; break;
    case 0x34cc: case 0x34d1: case 0x34d6: case 0x34db:
        c.a=b->mpr[3+(c.pc-0x34cc)/5]; c.pc+=2; n=4; break;
    case 0x34ce: case 0x34d3: case 0x34d8: case 0x34dd:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x3b82+(c.pc-0x34ce)/5),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0x34e0:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=0x32 || hi!=0x35)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3533; n=7; break;
    case 0x3533: case 0x3537:
        c.a=c.pc==0x3533 ? 0 : 0x60; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x3535: case 0x3539: case 0x353e: case 0x3543:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0x3535 ? 0x202e :
            c.pc==0x3539 ? 0x202f : c.pc==0x353e ? 0x2030 : 0x2031,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 0x353b: case 0x3540:
        if (!theron_v1_scene_cold_bus_read(b,c.pc==0x353b ? 0x3002 : 0x3003,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

static bool stage_record_saved_bank(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    uint8_t bank;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+3u)),&bank) &&
        bank==0x80;
}

/* $3518 prepares the descriptor and calls the shared stream initializer. */
static TheronV1LoadedEntryResult loaded_stage_record_3518(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0x02,0x30,0x85,0x02,0xad,0x03,0x30,
        0x85,0x03,0xad,0x00,0x30,0x8d,0x7a,0x30,0x20,0x15,0x33,0x90,0xe9,0x20,0x9b,0x32};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
        !stage_record_saved_bank(b,cpu->sp,0) ||
        !dir_frame(b,cpu->sp,0,0x3141) || !dir_frame(b,cpu->sp,4,0x3117) ||
        !dir_frame(b,cpu->sp,6,0x4f64) || !stage_record_parent(b,cpu->sp,8) || !dir_frame(b,cpu->sp,12,0x42bc) ||
        !dir_frame(b,cpu->sp,14,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,12))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t v;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3518u+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v;
    switch(c.pc) {
    case 0x3518: case 0x351d: case 0x3522:
        if (!theron_v1_scene_cold_bus_read(b,c.pc==0x3518 ? 0x3002 :
                c.pc==0x351d ? 0x3003 : 0x3000,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x351b: case 0x3520: case 0x3525:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0x351b ? 0x2002 :
                c.pc==0x3520 ? 0x2003 : 0x307a,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=c.pc==0x3525 ? 3 : 2; n=c.pc==0x3528 ? 5 : 4; break;
    case 0x3528:
        if (!push(b,&c,0x35) || !push(b,&c,0x2a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3315; n=7; break;
    case 0x352b: c.pc=(c.p&1u) ? 0x352d : 0x3516; n=(c.p&1u) ? 2 : 4; break;
    case 0x352d:
        if (!push(b,&c,0x35) || !push(b,&c,0x2f)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x329b; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    (void)v;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $45EB calls $4483 directly, with its own return frame. */
static TheronV1LoadedEntryResult loaded_stage_record_45eb(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x42bc) || !dir_frame(b,cpu->sp,2,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,0))
        return THERON_LOADED_ENTRY_INVALID;
    static const uint8_t code[]={0x20,0x83,0x44,0x80,0xe7};
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t v;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x45ebu+j),&v) ||
            v!=code[j]) return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    if (c.pc==0x45eb) {
        if (!push(b,&c,0x45) || !push(b,&c,0xed)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x4483; *cycles=7;
    } else if (c.pc==0x45ee) {
        c.pc=0x45d7; *cycles=4;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; return THERON_LOADED_ENTRY_STEP;
}

/* $448C copies the live $4EC3/$4EC4 pointer before returning
 * through the $447F BSR frame. $4481 branches to $443F. */
static TheronV1LoadedEntryResult loaded_stage_record_448c(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x80,0xbc,0xc8,0xb1,0x1c,0x8d,0xc2,0x4e,
        0x20,0xc9,0x4e,0xad,0xc3,0x4e,0x85,0x00,0xad,0xc4,0x4e,0x85,0x01,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
    bool branch=cpu->pc==0x4481;
    unsigned off=branch ? 0u : 2u;
    if ((!branch && !dir_frame(b,cpu->sp,0,0x4480) && !dir_frame(b,cpu->sp,0,0x45ed)) ||
        !dir_frame(b,cpu->sp,off,0x42bc) ||
        !dir_frame(b,cpu->sp,off+2u,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t v;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4481u+j),&v) ||
            v!=code[j]) return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x448c: case 0x4491:
        if (!theron_v1_scene_cold_bus_read(b,c.pc==0x448c ? 0x4ec3 : 0x4ec4,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x448f: case 0x4494: {
        uint16_t zp=c.pc==0x448f ? 0x2000u : 0x2001u;
        if (!theron_v1_scene_cold_bus_write(b,zp,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    }
    case 0x4496:
        if (dir_frame(b,c.sp,0,0x4480)) {
            if (!pull_frame(b,&c,0x80,0x44)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0x4481;
        } else {
            if (!pull_frame(b,&c,0xed,0x45)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0x45ee;
        }
        n=7; break;
    case 0x4481: c.pc=0x443f; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $447F enters the selected stage record reader through a BSR. */
static TheronV1LoadedEntryResult loaded_stage_record_447f(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x44,0x02,0x80,0xbc,0xc8,0xb1,0x1c,
        0x8d,0xc2,0x4e,0x20,0xc9,0x4e};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
    unsigned off=cpu->pc==0x447f ? 0u : 2u;
    if ((off && !dir_frame(b,cpu->sp,0,0x4480) && !dir_frame(b,cpu->sp,0,0x45ed)) ||
        !dir_frame(b,cpu->sp,off,0x42bc) || !dir_frame(b,cpu->sp,off+2u,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t v;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x447fu+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi,v;
    switch(c.pc) {
    case 0x447f:
        if (!push(b,&c,0x44) || !push(b,&c,0x80)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x4483; n=8; break;
    case 0x4483: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4484:
        if (!theron_v1_scene_cold_bus_read(b,0x201c,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x201d,&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4486:
        if (!theron_v1_scene_cold_bus_write(b,0x4ec2,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0x4489:
        v=0x8b;
        if (!push(b,&c,0x44) || !push(b,&c,v)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x4ec9; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3511 restores the descriptor's CD registers and returns with C clear. */
static TheronV1LoadedEntryResult loaded_stage_record_3511(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x20,0x92,0x36,0x18,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x3141) || !stage_record_saved_bank(b,cpu->sp,0) ||
        !dir_frame(b,cpu->sp,4,0x3117) || !dir_frame(b,cpu->sp,6,0x4f64) ||
        !stage_record_parent(b,cpu->sp,8) ||
        !dir_frame(b,cpu->sp,12,0x42bc) || !dir_frame(b,cpu->sp,14,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,12)) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<4;j++) if (b->mpr[3+j]!=(uint8_t)(0x68u+j))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t v;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x3511u+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch(c.pc) {
    case 0x3511:
        if (!push(b,&c,0x35) || !push(b,&c,0x13)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3692; n=7; break;
    case 0x3514: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x3515:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=0x41 || hi!=0x31)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3142; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $34FF resolves the selected record before initializing its stream. */
static TheronV1LoadedEntryResult loaded_stage_record_34ff(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x20,0x9b,0x32,0x64,0x2d,0xad,0x02,0x30,
        0x85,0x28,0xad,0x03,0x30,0x85,0x29,0x20,0x5f,0x38,0x20,0x92,0x36};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=(cpu->pc==0x34ffu ? 0x81 : 0x68) || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x3141) || !stage_record_saved_bank(b,cpu->sp,0) ||
        !dir_frame(b,cpu->sp,4,0x3117) || !dir_frame(b,cpu->sp,6,0x4f64) ||
        !stage_record_parent(b,cpu->sp,8) ||
        !dir_frame(b,cpu->sp,12,0x42bc) || !dir_frame(b,cpu->sp,14,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,12))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x34ffu+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x34ff:
        if (!push(b,&c,0x35) || !push(b,&c,0x01)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x329b; n=7; break;
    case 0x3502:
        if (!theron_v1_scene_cold_bus_write(b,0x202d,0)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 0x3504: case 0x3509:
        if (!theron_v1_scene_cold_bus_read(b,c.pc==0x3504 ? 0x3002 : 0x3003,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3507: case 0x350c:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0x3507 ? 0x2028 : 0x2029,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 0x350e:
        if (!push(b,&c,0x35) || !push(b,&c,0x10)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x385f; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $34F4 continues the record setup and calls the live $3300 table scan. */
static TheronV1LoadedEntryResult loaded_stage_record_34f4(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0x00,0x30,0x8d,0x7a,0x30,
        0x20,0x00,0x33,0x90,0x17};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x3141) ||
        !stage_record_saved_bank(b,cpu->sp,0) ||
        !dir_frame(b,cpu->sp,4,0x3117) || !dir_frame(b,cpu->sp,6,0x4f64) ||
        !stage_record_parent(b,cpu->sp,8) ||
        !dir_frame(b,cpu->sp,12,0x42bc) || !dir_frame(b,cpu->sp,14,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,12))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x34f4u+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x34f4:
        if (!theron_v1_scene_cold_bus_read(b,0x3000,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x34f7:
        if (!theron_v1_scene_cold_bus_write(b,0x307a,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0x34fa:
        if (!push(b,&c,0x34) || !push(b,&c,0xfc)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3300; n=7; break;
    case 0x34fd: c.pc=(c.p&1u) ? 0x34ff : 0x3516; n=(c.p&1u) ? 2 : 4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $34EA resumes the stage initializer after the $3A2C record scan.
 * The $3785 field reader also has a distinct $34EE return frame. */
static TheronV1LoadedEntryResult loaded_stage_record_34ea(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xb0,0x2a,0x20,0x85,0x37,0xad,0x04,0x30,0xd0,0x24};
    static const uint8_t fields[]={0xad,0xce,0x37,0x85,0x2a,0xad,0xcf,0x37,
        0x85,0x2b,0xad,0xd0,0x37,0x85,0x26,0xad,0xd1,0x37,0x85,0x27,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
    bool field=cpu->pc>=0x3785u && cpu->pc<=0x3799u;
    unsigned off=field ? 2u : 0u;
    if (!stage_record_saved_bank(b,cpu->sp,off) ||
        (field && !dir_frame(b,cpu->sp,0,0x34ee)) ||
        !dir_frame(b,cpu->sp,off,0x3141) ||
        !dir_frame(b,cpu->sp,off+4u,0x3117) ||
        !dir_frame(b,cpu->sp,off+6u,0x4f64) ||
        !((dir_frame(b,cpu->sp,off+8u,0x4c29) && dir_frame(b,cpu->sp,off+10u,0x4a18)) ||
          (dir_frame(b,cpu->sp,off+8u,0x4c10) && dir_frame(b,cpu->sp,off+10u,0x49b8))) ||
        !dir_frame(b,cpu->sp,off+12u,0x42bc) ||
        !dir_frame(b,cpu->sp,off+14u,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off+12u))
        return THERON_LOADED_ENTRY_INVALID;
    const uint8_t *bytes=field ? fields : code;
    uint16_t base=field ? 0x3785 : 0x34ea;
    unsigned size=field ? sizeof fields : sizeof code;
    for (unsigned j=0;j<size;j++) {
        uint8_t v;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=bytes[j])
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    switch(c.pc) {
    case 0x34ea: c.pc=(c.p&1u) ? 0x3516 : 0x34ec; n=(c.p&1u) ? 4 : 2; break;
    case 0x34ec:
        if (!push(b,&c,0x34) || !push(b,&c,0xee)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x3785; n=7; break;
    case 0x34ef:
        if (!theron_v1_scene_cold_bus_read(b,0x3004,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x34f2: c.pc=(c.p&2u) ? 0x34f4 : 0x3518; n=(c.p&2u) ? 2 : 4; break;
    case 0x3785: case 0x378a: case 0x378f: case 0x3794:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x37ce + (c.pc-0x3785)/5),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3788: case 0x378d: case 0x3792: case 0x3797:
        v=c.pc==0x3788 ? 0x2a : c.pc==0x378d ? 0x2b : c.pc==0x3792 ? 0x26 : 0x27;
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|v),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 0x3799:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi) || lo!=0xee || hi!=0x34)
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x34ef; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3583 maps the next four consecutive CD RAM banks, preserving the
 * source's carry chain and saving each selected MPR in $3B82..$3B85. */
static TheronV1LoadedEntryResult loaded_stage_record_map_next(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x18,0xa9,0x14,0x6d,0x08,0x30,0x8d,0x82,0x3b,
        0x53,0x08,0x1a,0x8d,0x83,0x3b,0x53,0x10,0x1a,0x8d,0x84,0x3b,
        0x53,0x20,0x1a,0x8d,0x85,0x3b,0x53,0x40,0x60};
    static const uint8_t call[]={0x20,0x4e,0x35};
    uint16_t pc=cpu->pc;
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
      b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x80 && b->mpr[7]==0 &&
      dir_frame(b,cpu->sp,0,pc==0x3653u ? 0x3141 : 0x3652));
    unsigned off=pc==0x3653u ? 0u : 2u;
    G(R((uint16_t)(0x2100u|(uint8_t)(cpu->sp+off+3u)),&v) && v==0x80 &&
      dir_frame(b,cpu->sp,off+4u,0x3117) &&
      dir_frame(b,cpu->sp,off+6u,0x4f64) &&
      dir_frame(b,cpu->sp,off+8u,0x4a38) &&
      dir_frame(b,cpu->sp,off+10u,0x42bc) &&
      dir_frame(b,cpu->sp,off+12u,0x429c) &&
      theron_v1_native_stage_root_frame(b,cpu->sp,off+10u));
    for (unsigned j=0;j<sizeof code;j++) G(R((uint16_t)(0x3583u+j),&v) && v==code[j]);
    for (unsigned j=0;j<sizeof call;j++) G(R((uint16_t)(0x3653u+j),&v) && v==call[j]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(pc) {
    case 0x3583: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x3584: c.a=0x14; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x3586: G(R(0x3008,&v)); adc(&c,v); c.pc+=3; n=5; break;
    case 0x3589: case 0x358f: case 0x3595: case 0x359b:
        G(W((uint16_t)(0x3b82u+(pc-0x3589u)/6u),c.a)); c.pc+=3; n=5; break;
    case 0x358c: case 0x3592: case 0x3598: case 0x359e:
        G(theron_v1_scene_cold_bus_set_mpr(b,3u+(pc-0x358cu)/6u,c.a));
        c.pc+=2; n=5; break;
    case 0x358e: case 0x3594: case 0x359a: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x35a0:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi) && lo==0x52 && hi==0x36);
        c.pc=0x3653; n=7; break;
    case 0x3653: G(push(b,&c,0x36) && push(b,&c,0x55)); c.pc=0x354e; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $3625 saves the current bank before the $329B remap. Restore the
 * saved accumulator, then record the live MPRs for the following service. */
static TheronV1LoadedEntryResult loaded_stage_record_bank_swap(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0x7a,0x30,0x48,0x20,0x9b,0x32,0x68,0x8d,0x7a,0x30,
        0x43,0x08,0x8d,0x7e,0x3b,0x43,0x10,0x8d,0x7f,0x3b,
        0x43,0x20,0x8d,0x80,0x3b,0x43,0x40,0x8d,0x81,0x3b,
        0xa9,0x00,0x85,0x2e,0x85,0x30,0xa9,0x60,0x85,0x2f,0x85,0x31,0x20,0x83,0x35};
    uint16_t pc=cpu->pc;
    unsigned depth=(pc==0x3629u || pc==0x362cu) ? 1u : 0u;
    uint8_t bank;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) && b->mpr[0]==0xff &&
      b->mpr[1]==0xf8 && b->mpr[2]==0x80 && b->mpr[7]==0 &&
      dir_frame(b,cpu->sp,depth,0x3141) &&
      R((uint16_t)(0x2100u|(uint8_t)(cpu->sp+depth+3u)),&bank) && bank==0x80 &&
      dir_frame(b,cpu->sp,depth+4u,0x3117) &&
      dir_frame(b,cpu->sp,depth+6u,0x4f64) &&
      dir_frame(b,cpu->sp,depth+8u,0x4a38) &&
      dir_frame(b,cpu->sp,depth+10u,0x42bc) &&
      dir_frame(b,cpu->sp,depth+12u,0x429c) &&
      theron_v1_native_stage_root_frame(b,cpu->sp,depth+10u));
    if (pc<=0x3629u) {
        G(b->mpr[3]==0x81 && b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b);
    } else {
        for (unsigned j=0;j<4;j++) G(b->mpr[3+j]>=0x68 && b->mpr[3+j]<=0x87 &&
            b->mpr[3+j]==b->mpr[3]+j);
    }
    for (unsigned j=0;j<sizeof code;j++) G(R((uint16_t)(0x3625u+j),&bank) && bank==code[j]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(pc) {
    case 0x3625: G(R(0x307a,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3628: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 0x3629: G(push(b,&c,0x36) && push(b,&c,0x2b)); c.pc=0x329b; n=7; break;
    case 0x362c: G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0x362d: G(W(0x307a,c.a)); c.pc+=3; n=5; break;
    case 0x3630: case 0x3635: case 0x363a: case 0x363f:
        c.a=b->mpr[3+(pc-0x3630u)/5u]; c.pc+=2; n=4; break;
    case 0x3632: case 0x3637: case 0x363c: case 0x3641:
        G(W((uint16_t)(0x3b7eu+(pc-0x3632u)/5u),c.a)); c.pc+=3; n=5; break;
    case 0x3644: case 0x364a:
        c.a=pc==0x3644 ? 0 : 0x60; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x3646: case 0x3648: case 0x364c: case 0x364e:
        G(W((uint16_t)(0x2000u| (pc==0x3646 ? 0x2eu : pc==0x3648 ? 0x30u :
             pc==0x364c ? 0x2fu : 0x31u)),c.a)); c.pc+=2; n=4; break;
    case 0x3650: G(push(b,&c,0x36) && push(b,&c,0x52)); c.pc=0x3583; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

static TheronV1LoadedEntryResult loaded_stage_record_35f6(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t entry[]={0xad,0x01,0x30,0x8d,0xcc,0x37,0x20,0x2c,0x3a,0xb0,0x22,
        0x20,0x85,0x37,0xad,0x04,0x30,0xd0,0x1c,
        0xad,0x02,0x30,0x85,0x28,0xad,0x03,0x30,0x85,0x29,0xa9,0xff,
        0x85,0x2d,0xc6,0x5a,0x20,0x5f,0x38,0x64,0x5a,0x20,0x92,0x36,0x18,0x60};
    static const uint8_t restore[]={0xad,0xd0,0x37,0x8d,0x06,0x30,
        0xad,0xd1,0x37,0x8d,0x07,0x30,0x60};
    static const uint8_t transfer[]={0x44,0x08,0x20,0x36,0xe0,0xc9,0x00,
        0xd0,0xf7,0x60,0xa9,0x26,0x8d,0x37,0x38,0xa9,0x20,0x8d,0x38,0x38,0x44,0xc1,0x60};
    static const uint8_t fields[]={0xad,0xce,0x37,0x85,0x2a,0xad,0xcf,0x37,
        0x85,0x2b,0xad,0xd0,0x37,0x85,0x26,0xad,0xd1,0x37,0x85,0x27,0x60};
    static const uint8_t scan[]={0x44,0xec,0x44,0x05,0xb0,0x02,0x44,0x2b,0x60};
    static const uint8_t reset[]={0xa9,0x0b,0x85,0x00,0xa9,0x30,0x85,0x01,0x60};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    /* The stage initializer calls the same record scan from $34E7.
     * Its saved banks and stage root differ from the $35FC caller. */
    if (b && b->bound && cpu && cycles &&
        ((cpu->pc==0x3a2cu && dir_frame(b,cpu->sp,0,0x34e9)) ||
         (cpu->pc>=0x3a1au && cpu->pc<=0x3a22u &&
          dir_frame(b,cpu->sp,0,0x3a2d) && dir_frame(b,cpu->sp,2,0x34e9)))) {
        G(!(cpu->p&0x28u) && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
          b->mpr[2]==0x80 && b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
          b->mpr[5]==0x6a && b->mpr[6]==0x6b && b->mpr[7]==0);
        unsigned off=cpu->pc==0x3a2cu ? 0u : 2u;
        G(R((uint16_t)(0x2100u|(uint8_t)(cpu->sp+off+5u)),&v) && v==0x80 &&
          dir_frame(b,cpu->sp,off,0x34e9) &&
          dir_frame(b,cpu->sp,off+2u,0x3141) &&
          dir_frame(b,cpu->sp,off+6u,0x3117) &&
          dir_frame(b,cpu->sp,off+8u,0x4f64) &&
          ((dir_frame(b,cpu->sp,off+10u,0x4c29) &&
            dir_frame(b,cpu->sp,off+12u,0x4a18)) ||
           (dir_frame(b,cpu->sp,off+10u,0x4c10) &&
            dir_frame(b,cpu->sp,off+12u,0x49b8))) &&
          dir_frame(b,cpu->sp,off+14u,0x42bc) &&
          dir_frame(b,cpu->sp,off+16u,0x429c) &&
          theron_v1_native_stage_root_frame(b,cpu->sp,off+14u));
        const uint8_t call[]={0x44,0xec,0x44,0x05};
        for (unsigned j=0;j<sizeof call;j++) G(R((uint16_t)(0x3a2cu+j),&v) && v==call[j]);
        for (unsigned j=0;j<sizeof reset;j++) G(R((uint16_t)(0x3a1au+j),&v) && v==reset[j]);
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0x3a2c: G(push(b,&c,0x3a) && push(b,&c,0x2d)); c.pc=0x3a1a; n=8; break;
        case 0x3a1a: case 0x3a1e:
            c.a=c.pc==0x3a1a ? 0x0b : 0x30; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x3a1c: case 0x3a20:
            G(W(c.pc==0x3a1c ? 0x2000 : 0x2001,c.a)); c.pc+=2; n=4; break;
        case 0x3a22:
            G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi) && lo==0x2d && hi==0x3a);
            c.pc=0x3a2e; n=7; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
        *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
    }
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
      b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x80 &&
      b->mpr[3]==0x81 && b->mpr[4]==0x69 && b->mpr[5]==0x6a &&
      b->mpr[6]==0x6b && b->mpr[7]==0);
    uint16_t pc=cpu->pc;
    bool reset_pc=pc>=0x3a1au && pc<=0x3a22u;
    bool scan_pc=pc>=0x3a2cu && pc<=0x3a32u;
    bool fields_pc=pc>=0x3785u && pc<=0x3799u;
    bool transfer_pc=pc>=0x3869u && pc<=0x3875u;
    bool poll_pc=pc>=0x3864u && pc<=0x3868u;
    bool restore_pc=pc>=0x3692u && pc<=0x369eu;
    unsigned depth=reset_pc || transfer_pc ? 4u :
        (scan_pc || fields_pc || poll_pc || restore_pc || pc==0x385fu || pc==0x3861u) ? 2u : 0u;
    G((pc!=0x3861u || dir_frame(b,cpu->sp,0,0x361b)) &&
      (!poll_pc || dir_frame(b,cpu->sp,0,0x361b)) &&
      (!restore_pc || dir_frame(b,cpu->sp,0,0x3620)) &&
      (!transfer_pc || (dir_frame(b,cpu->sp,0,0x3860) &&
        dir_frame(b,cpu->sp,2,0x361b))) &&
      (!fields_pc || dir_frame(b,cpu->sp,0,0x3603)) &&
      (!reset_pc || dir_frame(b,cpu->sp,0,0x3a2d)) &&
      ((!scan_pc && !reset_pc) || dir_frame(b,cpu->sp,reset_pc ? 2u : 0u,0x35fe)) &&
      dir_frame(b,cpu->sp,depth,0x3141) && dir_frame(b,cpu->sp,depth+4u,0x3117) &&
      dir_frame(b,cpu->sp,depth+6u,0x4f64) &&
      (dir_frame(b,cpu->sp,depth+8u,0x49d0) || dir_frame(b,cpu->sp,depth+8u,0x4a38)) &&
      dir_frame(b,cpu->sp,depth+10u,0x42bc) && dir_frame(b,cpu->sp,depth+12u,0x429c) &&
      theron_v1_native_stage_root_frame(b,cpu->sp,depth+
          (dir_frame(b,cpu->sp,depth+8u,0x4a38) ? 10u : 16u)));
    for (unsigned j=0;j<sizeof entry;j++) G(R((uint16_t)(0x35f6u+j),&v) && v==entry[j]);
    for (unsigned j=0;j<sizeof scan;j++) G(R((uint16_t)(0x3a2cu+j),&v) && v==scan[j]);
    for (unsigned j=0;j<sizeof reset;j++) G(R((uint16_t)(0x3a1au+j),&v) && v==reset[j]);
    if (fields_pc)
        for (unsigned j=0;j<sizeof fields;j++) G(R((uint16_t)(0x3785u+j),&v) && v==fields[j]);
    if (restore_pc || pc==0x361eu)
        for (unsigned j=0;j<sizeof restore;j++) G(R((uint16_t)(0x3692u+j),&v) && v==restore[j]);
    if (transfer_pc || poll_pc || pc==0x3619u || pc==0x385fu || pc==0x3861u)
        for (unsigned j=0;j<sizeof transfer;j++) G(R((uint16_t)(0x385fu+j),&v) && v==transfer[j]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(pc) {
    case 0x35f6: G(R(0x3001,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x35f9: G(W(0x37cc,c.a)); c.pc+=3; n=5; break;
    case 0x35fc: G(push(b,&c,0x35) && push(b,&c,0xfe)); c.pc=0x3a2c; n=7; break;
    case 0x35ff:
        c.pc=(c.p&1u) ? 0x3623 : 0x3601; n=(c.p&1u) ? 4u : 2u; break;
    case 0x3601: G(push(b,&c,0x36) && push(b,&c,0x03)); c.pc=0x3785; n=7; break;
    case 0x3604: G(R(0x3004,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3607:
        c.pc=(c.p&2u) ? 0x3609 : 0x3625; n=(c.p&2u) ? 2u : 4u; break;
    case 0x3785: case 0x378a: case 0x378f: case 0x3794:
        G(R(pc==0x3785 ? 0x37ce : pc==0x378a ? 0x37cf : pc==0x378f ? 0x37d0 : 0x37d1,&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3788: case 0x378d: case 0x3792: case 0x3797:
        G(W((uint16_t)(0x2000u|((pc-0x3788u)/5u==0 ? 0x2au :
          (pc-0x3788u)/5u==1 ? 0x2bu : (pc-0x3788u)/5u==2 ? 0x26u : 0x27u)),c.a));
        c.pc+=2; n=4; break;
    case 0x3799:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi) && lo==0x03 && hi==0x36);
        c.pc=0x3604; n=7; break;
    case 0x3609: case 0x360e:
        G(R(pc==0x3609 ? 0x3002 : 0x3003,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x360c: case 0x3611:
        G(W(pc==0x360c ? 0x2028 : 0x2029,c.a)); c.pc+=2; n=4; break;
    case 0x3613: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x3615: G(W(0x202d,c.a)); c.pc+=2; n=4; break;
    case 0x3617:
        G(R(0x205a,&v) && W(0x205a,--v)); nz(&c,v); c.pc+=2; n=6; break;
    case 0x3619: G(push(b,&c,0x36) && push(b,&c,0x1b)); c.pc=0x385f; n=7; break;
    case 0x385f: G(push(b,&c,0x38) && push(b,&c,0x60)); c.pc=0x3869; n=8; break;
    case 0x3869: c.a=0x26; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x386b: G(W(0x3837,c.a)); c.pc+=3; n=5; break;
    case 0x386e: c.a=0x20; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x3870: G(W(0x3838,c.a)); c.pc+=3; n=5; break;
    case 0x3873: G(push(b,&c,0x38) && push(b,&c,0x74)); c.pc=0x3836; n=8; break;
    case 0x3875:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi) && lo==0x60 && hi==0x38);
        c.pc=0x3861; n=7; break;
    case 0x3861:
        G(push(b,&c,0x38) && push(b,&c,0x63)); c.pc=0xe036; n=7; break;
    case 0x3864:
        { uint8_t r=c.a; c.p=(uint8_t)(c.p|1u); nz(&c,r); c.pc+=2; n=2; break; }
    case 0x3866:
        c.pc=(c.p&2u) ? 0x3868 : 0x385f; n=(c.p&2u) ? 2u : 4u; break;
    case 0x3868:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi) && lo==0x1b && hi==0x36);
        c.pc=0x361c; n=7; break;
    case 0x361c: G(W(0x205a,0)); c.pc+=2; n=4; break;
    case 0x361e: G(push(b,&c,0x36) && push(b,&c,0x20)); c.pc=0x3692; n=7; break;
    case 0x3692: case 0x3698:
        G(R(pc==0x3692 ? 0x37d0 : 0x37d1,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3695: case 0x369b:
        G(W(pc==0x3695 ? 0x3006 : 0x3007,c.a)); c.pc+=3; n=5; break;
    case 0x369e:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi) && lo==0x20 && hi==0x36);
        c.pc=0x3621; n=7; break;
    case 0x3621: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x3622:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi) && lo==0x41 && hi==0x31);
        c.pc=0x3142; n=7; break;
    case 0x3a2c: G(push(b,&c,0x3a) && push(b,&c,0x2d)); c.pc=0x3a1a; n=8; break;
    case 0x3a1a: case 0x3a1e:
        c.a=pc==0x3a1a ? 0x0b : 0x30; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x3a1c: case 0x3a20:
        G(W(pc==0x3a1c ? 0x2000 : 0x2001,c.a)); c.pc+=2; n=4; break;
    case 0x3a22:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi) && lo==0x2d && hi==0x3a);
        c.pc=0x3a2e; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* IRQ graphics calls the $563D selector in bank $82. The same logical
 * address in bank $80 belongs to the loaded tile helper. */
static TheronV1LoadedEntryResult loaded_irq_selector(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0xc7,0x27,0xd0,0x01,0x60,
                                 0xad,0xc6,0x27,0xd0,0x1d};
    uint8_t v,lo,hi;
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x49bf))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x563du+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x563d: case 0x5643:
        if (!theron_v1_scene_cold_bus_read(b,c.pc==0x563d ? 0x27c7 : 0x27c6,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x5640: case 0x5646:
        if (c.p&2u) { c.pc+=2; n=2; }
        else { c.pc+=(c.pc==0x5640 ? 3u : 0x1fu); n=4; }
        break;
    case 0x5642:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* IRQ dispatcher $50F1 uses bank $82, unlike the loaded tile gate
 * at the same logical address in another bank. */
static TheronV1LoadedEntryResult loaded_irq_tile_gate(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t gate[]={0xad,0xd9,0x27,0xf0,0x1a,0x20,0x32,0x49,
        0x03,0x00,0xad,0xda,0x27,0x8d,0x02,0x00,0xad,0xdb,0x27,0x8d,0x03,
        0x00,0x03,0x02,0xe3,0xf1,0x4e,0x02,0x00,0x00,0x02,0x60};
    static const uint8_t port[]={0x03,0x05,0xa5,0xf3,0x8d,0x02,0x00,
        0xa5,0xf4,0x29,0x07,0x85,0xf4,0x8d,0x03,0x00,0x60};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 && b->mpr[7]==0);
    for (unsigned i=0;i<sizeof gate;i++) G(R((uint16_t)(0x50f1u+i),&v) && v==gate[i]);
    for (unsigned i=0;i<sizeof port;i++) G(R((uint16_t)(0x4932u+i),&v) && v==port[i]);
    bool nested=cpu->pc>=0x4932 && cpu->pc<=0x4942;
    bool startup=nested && dir_frame(b,cpu->sp,0,0x45e8);
    if (startup) {
        G(dir_frame(b,cpu->sp,2,0x3ad4) && dir_frame(b,cpu->sp,9,0x44b9) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,11));
    } else {
        G(dir_frame(b,cpu->sp,nested ? 2u : 0u,0x49c2) ||
            dir_frame(b,cpu->sp,nested ? 2u : 0u,0x4ced));
        if (nested) G(dir_frame(b,cpu->sp,0,0x50f8));
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x50f1: case 0x50fb: case 0x5101:
        G(R(c.pc==0x50f1 ? 0x27d9 : c.pc==0x50fb ? 0x27da : 0x27db,&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x50f4:
        c.pc+=(c.p&2u) ? 0x1cu : 2u; n=(c.p&2u) ? 4 : 2; break;
    case 0x50f6:
        G(push(b,&c,0x50) && push(b,&c,0xf8)); c.pc=0x4932; n=7; break;
    case 0x4932: case 0x50f9: case 0x5107:
        /* ST0 uses the dedicated VDC port. MPR0 is checked above. */
        G(W(0,(uint8_t)(c.pc==0x4932 ? 5 : c.pc==0x50f9 ? 0 : 2)));
        c.pc+=2; n=4; break;
    case 0x4934: case 0x4939:
        G(R(c.pc==0x4934 ? 0x20f3 : 0x20f4,&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x4936: case 0x50fe: case 0x5104: case 0x493f:
        G(W(c.pc==0x4936 || c.pc==0x50fe ? 2 : 3,c.a));
        c.pc+=3; n=6; break; /* VDC write steals one cycle. */
    case 0x493b: c.a&=7u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x493d: G(W(0x20f4,c.a)); c.pc+=2; n=4; break;
    case 0x4942: case 0x5110:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0x5109:
        /* TIA is atomic for IRQ sampling. Preserve the CPU's stacked
         * registers while alternating writes to the VDC data ports. */
        G(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
        for (unsigned i=0;i<0x200u;i++)
            G(R((uint16_t)(0x4ef1u+i),&v) && W((uint16_t)(0x0002u+(i&1u)),v));
        G(dir_pop(b,&c,&c.x) && dir_pop(b,&c,&c.a) && dir_pop(b,&c,&c.y));
        c.pc+=7; n=17+7*0x200; break; /* VDC bus steals a cycle per byte. */
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}


/* $511E falls through to this bank-$82 builder. Stop after the first
 * BSR at $5161, with the live return frame for $519F. */
static TheronV1LoadedEntryResult loaded_irq_5120(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0xa9,0xf1,0x8d,0xef,0x4e,0xa9,0x4e,0x8d,0xf0,0x4e,0xa9,0xef,
        0x85,0x48,0xa9,0x4d,0x85,0x49,0xa2,0x08,0xc2,0x5a,0xad,0xe9,
        0x4d,0x85,0x42,0xad,0xea,0x4d,0x85,0x43,0x98,0x0a,0xa8,0xb1,
        0x42,0x8d,0xed,0x4d,0xc8,0xb1,0x42,0x8d,0xee,0x4d,0xad,0xe3,
        0x4d,0x18,0x6d,0xed,0x4d,0x8d,0xed,0x4d,0xad,0xe4,0x4d,0x6d,
        0xee,0x4d,0x8d,0xee,0x4d,0x44,0x3c};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 && b->mpr[7]==0);
    G(dir_frame(b,cpu->sp,cpu->pc>=0x5136u ? 1u : 0u,0x49ce));
    for (unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x5120u+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x5120: case 0x5125: case 0x512a: case 0x512e: case 0x5168:
        c.a=c.pc==0x5120 ? 0xf1 : c.pc==0x5125 ? 0x4e :
            c.pc==0x512a ? 0xef : c.pc==0x512e ? 0x4d : 0x20;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5122: case 0x5127:
        G(W(c.pc==0x5122 ? 0x4eef : 0x4ef0,c.a)); c.pc+=3; n=5; break;
    case 0x512c: case 0x5130: case 0x5139: case 0x513e: case 0x516d:
        G(W((uint16_t)(0x2000u|(c.pc==0x512c ? 0x48u :
            c.pc==0x5130 ? 0x49u : c.pc==0x5139 ? 0x42u :
            c.pc==0x513e ? 0x43u : 0x48u)),c.a)); c.pc+=2; n=4; break;
    case 0x5132: c.x=8; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x5134: c.y=0; ++c.pc; n=2; break;
    case 0x5135: G(push(b,&c,c.y)); ++c.pc; n=3; break;
    case 0x5136: case 0x513b: case 0x514e: case 0x5158:
        G(R(c.pc==0x5136 ? 0x4de9 : c.pc==0x513b ? 0x4dea :
            c.pc==0x514e ? 0x4de3 : 0x4de4,&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x5140: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5141: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5142: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5143: case 0x5149:
        G(R(0x2042,&lo) && R(0x2043,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x5145: case 0x514b: case 0x5155: case 0x515e:
        G(W(c.pc==0x5145 ? 0x4ded : c.pc==0x514b ? 0x4dee :
            c.pc==0x5155 ? 0x4ded : 0x4dee,c.a)); c.pc+=3; n=5; break;
    case 0x5148: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5151: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5152: case 0x515b:
        G(R(c.pc==0x5152 ? 0x4ded : 0x4dee,&v));
        adc(&c,v); c.pc+=3; n=5; break;
    case 0x5161: {
        uint16_t ret=0x5162;
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=0x519f; n=8; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}


/* $519F consumes the live descriptor pointed to by $48. The nonzero
 * path either updates its counter or dispatches via a pair of bytes pushed
 * for RTS. The latter is a computed jump, leaving the $5162 frame intact. */
static TheronV1LoadedEntryResult loaded_irq_519f(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0xb2,0x48,0x29,0x02,0xf0,0x42,0xa0,0x0c,0xb1,0x48,0x85,0x4a,0xc8,0xb1,0x48,0x85,
        0x4b,0xa0,0x08,0xb1,0x48,0xf0,0x05,0x3a,0x91,0x48,0xd0,0x2c,0x64,0x3e,0x64,0x3f,
        0xa4,0x3e,0xb1,0x4a,0xe6,0x3e,0x0a,0xa8,0xa9,0xe8,0x85,0x38,0xa9,0x51,0x85,0x39,
        0xc8,0xb1,0x38,0x48,0x88,0xb1,0x38,0x48,0x60,0xa0,0x0c,0xa5,0x4a,0x18,0x65,0x3e,
        0x91,0x48,0xc8,0x62,0x65,0x4b,0x91,0x48,0x60,
    };
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
#define Z(a,v) R((uint16_t)(0x2000u|(uint8_t)(a)),(v))
#define S(a,v) W((uint16_t)(0x2000u|(uint8_t)(a)),(v))
#define PTR(z,idx,out) (Z(z,&lo) && Z((uint8_t)((z)+1u),&hi) && \
        R((uint16_t)((lo|((uint16_t)hi<<8))+(idx)),(out)))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 && b->mpr[7]==0);
    unsigned depth=cpu->pc==0x51d7 ? 2u :
        (cpu->pc==0x51d3 || cpu->pc==0x51d4 || cpu->pc==0x51d6) ? 1u : 0u;
    G(dir_frame(b,cpu->sp,depth,0x5162) && dir_frame(b,cpu->sp,depth+3u,0x49ce));
    for (unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x519fu+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x519f: G(PTR(0x48,0,&c.a)); nz(&c,c.a); c.pc=0x51a1; n=7; break;
    case 0x51a1: c.a&=2u; nz(&c,c.a); c.pc=0x51a3; n=2; break;
    case 0x51a3: c.pc=(c.p&2u) ? 0x51e7 : 0x51a5; n=(c.p&2u) ? 4 : 2; break;
    case 0x51a5: case 0x51b0:
        c.y=c.pc==0x51a5 ? 12 : 8;
        nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x51a7: case 0x51ac: case 0x51b2:
        G(PTR(0x48,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x51a9: case 0x51ae:
        G(S(c.pc==0x51a9 ? 0x4a : 0x4b,c.a)); c.pc+=2; n=4; break;
    case 0x51ab: case 0x51cf:
        ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x51b4: c.pc=(c.p&2u) ? 0x51bb : 0x51b6; n=(c.p&2u) ? 4 : 2; break;
    case 0x51b6: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x51b7: {
        G(Z(0x48,&lo) && Z(0x49,&hi) &&
          W((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a));
        c.pc=0x51b9; n=7; break;
    }
    case 0x51b9: c.pc=(c.p&2u) ? 0x51bb : 0x51e7; n=(c.p&2u) ? 2 : 4; break;
    case 0x51bb: case 0x51bd:
        G(S(c.pc==0x51bb ? 0x3e : 0x3f,0)); c.pc+=2; n=4; break;
    case 0x51bf:
        G(Z(0x3e,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x51c1:
        G(PTR(0x4a,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x51c3:
        G(Z(0x3e,&v)); ++v; G(S(0x3e,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 0x51c5:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x51c6: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x51c7: case 0x51cb:
        c.a=c.pc==0x51c7 ? 0xe8 : 0x51; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x51c9: case 0x51cd:
        G(S(c.pc==0x51c9 ? 0x38 : 0x39,c.a)); c.pc+=2; n=4; break;
    case 0x51d0: case 0x51d4:
        G(PTR(0x38,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x51d2: case 0x51d6:
        G(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 0x51d3: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x51d7: case 0x51e7:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef PTR
#undef S
#undef Z
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}


/* After the $519F RTS, $5163 calls the second descriptor service.
 * Its computed dispatch may instead enter $5206 with the $5162 frame
 * still on the stack. $55F4 is the shared live record writer. */
static TheronV1LoadedEntryResult loaded_irq_scene_next(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t prefix[]={0x20,0x3d,0x53,0x44,0x12,0xa9,0x20,0x18,0x65,0x48,0x85,0x48,0x90,0x02,0xe6,0x49,0x7a,0xc8,0xc0,0x08,0xd0,0xbc,0x60};
    static const uint8_t handler[]={0xa4,0x3e,0xb1,0x4a,0x85,0x38,0x20,0xf4,0x55,0xe6,0x3e,0x4c,0xbf,0x51};
    static const uint8_t writer[]={0xa0,0x05,0x91,0x48,0xb2,0x48,0x09,0x80,0x92,0x48,0x60};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
#define Z(a,v) R((uint16_t)(0x2000u|(uint8_t)(a)),(v))
#define S(a,v) W((uint16_t)(0x2000u|(uint8_t)(a)),(v))
#define PTR(z,idx,out) (Z(z,&lo) && Z((uint8_t)((z)+1u),&hi) && \
        R((uint16_t)((lo|((uint16_t)hi<<8))+(idx)),(out)))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 && b->mpr[7]==0);
    for (unsigned i=0;i<sizeof prefix;i++) G(R((uint16_t)(0x5163u+i),&v) && v==prefix[i]);
    for (unsigned i=0;i<sizeof handler;i++) G(R((uint16_t)(0x5206u+i),&v) && v==handler[i]);
    for (unsigned i=0;i<sizeof writer;i++) G(R((uint16_t)(0x55f4u+i),&v) && v==writer[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (c.pc>=0x5163 && c.pc<=0x5179)
        G(dir_frame(b,c.sp,c.pc>=0x5174 ? 0u : 1u,0x49ce));
    else if (c.pc>=0x5206 && c.pc<=0x5211)
        G(dir_frame(b,c.sp,0,0x5162) && dir_frame(b,c.sp,3,0x49ce));
    else if (c.pc>=0x55f4 && c.pc<=0x55fe)
        G((dir_frame(b,c.sp,0,0x520e) || dir_frame(b,c.sp,0,0x5223)) && dir_frame(b,c.sp,2,0x5162) &&
            dir_frame(b,c.sp,5,0x49ce));
    else return THERON_LOADED_ENTRY_INVALID;
    switch(c.pc) {
    case 0x5163:
        G(push(b,&c,0x51) && push(b,&c,0x65)); c.pc=0x533d; n=7; break;
    case 0x5166:
        G(push(b,&c,0x51) && push(b,&c,0x67)); c.pc=0x517a; n=8; break;
    case 0x5168: c.a=0x20; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x516a: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x516b: G(Z(0x48,&v)); adc(&c,v); c.pc+=2; n=4; break;
    case 0x516d: G(S(0x48,c.a)); c.pc+=2; n=4; break;
    case 0x516f: c.pc=(c.p&1u) ? 0x5171 : 0x5173; n=(c.p&1u) ? 2 : 4; break;
    case 0x5171: G(Z(0x49,&v)); ++v; G(S(0x49,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 0x5173: G(dir_pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
    case 0x5174: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5175: {
        uint8_t a=c.a; c.a=c.y; compare(&c,8); c.a=a; c.pc+=2; n=2; break;
    }
    case 0x5177: c.pc=(c.p&2u) ? 0x5179 : 0x5135; n=(c.p&2u) ? 2 : 4; break;
    case 0x5179: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0x5206: G(Z(0x3e,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x5208: G(PTR(0x4a,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x520a: G(S(0x38,c.a)); c.pc+=2; n=4; break;
    case 0x520c: G(push(b,&c,0x52) && push(b,&c,0x0e)); c.pc=0x55f4; n=7; break;
    case 0x520f: G(Z(0x3e,&v)); ++v; G(S(0x3e,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 0x5211: c.pc=0x51bf; n=4; break;
    case 0x55f4: c.y=5; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x55f6:
        G(Z(0x48,&lo) && Z(0x49,&hi) &&
          W((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a)); c.pc+=2; n=7; break;
    case 0x55f8: G(PTR(0x48,0,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x55fa: c.a|=0x80; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x55fc: G(Z(0x48,&lo) && Z(0x49,&hi) &&
        W((uint16_t)(lo|((uint16_t)hi<<8)),c.a)); c.pc+=2; n=7; break;
    case 0x55fe: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef PTR
#undef S
#undef Z
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* $517A checks the live record's high bit. If set, it extracts the
 * five following bytes into the shared pointer workspace, then calls
 * $555E. The caller's $5167 frame remains live until the final RTS. */
static TheronV1LoadedEntryResult loaded_irq_517a(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xb2,0x48,0x29,0x80,0xf0,0x1e,0xa0,0x01,0xb1,0x48,0xc8,0x85,0x3a,0xb1,0x48,0xc8,0x85,0x3b,0xb1,0x48,0xc8,0x85,0x3c,0xb1,0x48,0xc8,0x85,0x3d,0xb1,0x48,0xc8,0x85,0x38,0x20,0x5e,0x55,0x60};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
#define Z(a,v) R((uint16_t)(0x2000u|(uint8_t)(a)),(v))
#define S(a,v) W((uint16_t)(0x2000u|(uint8_t)(a)),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 && b->mpr[7]==0);
    G(dir_frame(b,cpu->sp,0,0x5167) && dir_frame(b,cpu->sp,3,0x49ce));
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x517au+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x517a: case 0x5182: case 0x5187: case 0x518c: case 0x5191: case 0x5196:
        G(Z(0x48,&lo) && Z(0x49,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+(c.pc==0x517a ? 0u : c.y)),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x517c: c.a&=0x80; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x517e: c.pc=(c.p&2u) ? 0x519e : 0x5180; n=(c.p&2u) ? 4 : 2; break;
    case 0x5180: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x5184: case 0x5189: case 0x518e: case 0x5193: case 0x5198:
        ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5185: case 0x518a: case 0x518f: case 0x5194: case 0x5199:
        G(S(c.pc==0x5185 ? 0x3a : c.pc==0x518a ? 0x3b :
            c.pc==0x518f ? 0x3c : c.pc==0x5194 ? 0x3d : 0x38,c.a));
        c.pc+=2; n=4; break;
    case 0x519b:
        G(push(b,&c,0x51) && push(b,&c,0x9d)); c.pc=0x555e; n=7; break;
    case 0x519e: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef S
#undef Z
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

static TheronV1LoadedEntryResult loaded_irq_555e(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0xef,0x4e,0x85,0x44,0xad,0xf0,0x4e,0x85,0x45,0xad,0xed,0x4d,0x85,0x46,0xad,0xee,0x4d,0x85,0x47,0xa5,0x38,0x0a,0x18,0x65,0x46,0x85,0x46,0x90,0x02,0xe6,0x47,0xc2,0xb1,0x46,0x85,0x42,0xc8,0xb1,0x46,0x85,0x43,0xad,0xed,0x4d,0x18,0x65,0x42,0x85,0x42,0xad,0xee,0x4d,0x65,0x43,0x85,0x43,0xa0,0x06,0xb1,0x42,0xc9,0xff,0xf0,0x4a,0xc2,0xb1,0x42,0x18,0x65,0x3c,0x91,0x44,0xc8,0xb1,0x42,0x65,0x3d,0x91,0x44,0xc8,0xb1,0x42,0x18,0x65,0x3a,0x91,0x44,0xc8,0xb1,0x42,0x65,0x3b,0x91,0x44,0xc8,0xb1,0x42,0x91,0x44,0xc8,0xb1,0x42,0x91,0x44,0xc8,0xb1,0x42,0x91,0x44,0xc8,0xb1,0x42,0x91,0x44,0xa9,0x08,0x18,0x65,0x42,0x85,0x42,0x90,0x02,0xe6,0x43,0xa9,0x08,0x18,0x65,0x44,0x85,0x44,0x90,0x02,0xe6,0x45,0x80,0xae,0xa5,0x44,0x8d,0xef,0x4e,0xa5,0x45,0x8d,0xf0,0x4e,0x60};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
#define Z(a,v) R((uint16_t)(0x2000u|(uint8_t)(a)),(v))
#define S(a,v) W((uint16_t)(0x2000u|(uint8_t)(a)),(v))
#define PTR(z,idx,out) (Z(z,&lo) && Z((uint8_t)((z)+1u),&hi) && \
        R((uint16_t)((lo|((uint16_t)hi<<8))+(idx)),(out)))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 && b->mpr[7]==0);
    G(dir_frame(b,cpu->sp,0,0x519d) && dir_frame(b,cpu->sp,2,0x5167) &&
        dir_frame(b,cpu->sp,5,0x49ce));
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x555eu+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x555e: case 0x5563: case 0x5568: case 0x556d:
    case 0x5588: case 0x5590:
        G(R(c.pc==0x555e ? 0x4eef : c.pc==0x5563 ? 0x4ef0 :
            (c.pc==0x5568 || c.pc==0x5588) ? 0x4ded : 0x4dee,&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x5561: case 0x5566: case 0x556b: case 0x5570:
    case 0x5578: case 0x5581: case 0x5586: case 0x558e:
    case 0x5595: case 0x55d6: case 0x55e1: {
        uint8_t z=c.pc==0x5561 ? 0x44 : c.pc==0x5566 ? 0x45 :
            c.pc==0x556b ? 0x46 : c.pc==0x5570 ? 0x47 :
            c.pc==0x5578 ? 0x46 : c.pc==0x5581 ? 0x42 :
            c.pc==0x5586 ? 0x43 : c.pc==0x558e ? 0x42 :
            c.pc==0x5595 ? 0x43 : c.pc==0x55d6 ? 0x42 : 0x44;
        G(S(z,c.a)); c.pc+=2; n=4; break;
    }
    case 0x5572: case 0x55e9: case 0x55ee:
        G(Z(c.pc==0x5572 ? 0x38 : c.pc==0x55e9 ? 0x44 : 0x45,&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5574:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5575: case 0x558b: case 0x55a2: case 0x55b1: case 0x55d3: case 0x55de:
        c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5576: case 0x558c: case 0x5593: case 0x55a3: case 0x55aa:
    case 0x55b2: case 0x55b9: case 0x55d4: case 0x55df: {
        uint8_t z=c.pc==0x5576 ? 0x46 : c.pc==0x558c ? 0x42 :
            c.pc==0x5593 ? 0x43 : c.pc==0x55a3 ? 0x3c :
            c.pc==0x55aa ? 0x3d : c.pc==0x55b2 ? 0x3a :
            c.pc==0x55b9 ? 0x3b : c.pc==0x55d4 ? 0x42 : 0x44;
        G(Z(z,&v)); adc(&c,v); c.pc+=2; n=4; break;
    }
    case 0x557a: case 0x55d8: case 0x55e3: {
        uint16_t skip=c.pc==0x557a ? 0x557e : c.pc==0x55d8 ? 0x55dc : 0x55e7;
        c.pc=(c.p&1u) ? (uint16_t)(c.pc+2u) : skip;
        n=(c.p&1u) ? 2 : 4; break;
    }
    case 0x557c: case 0x55da: case 0x55e5: {
        uint8_t z=c.pc==0x557c ? 0x47 : c.pc==0x55da ? 0x43 : 0x45;
        G(Z(z,&v)); ++v; G(S(z,v)); nz(&c,v); c.pc+=2; n=6; break;
    }
    case 0x557e: case 0x559f: c.y=0; ++c.pc; n=2; break; /* CLY */
    case 0x557f: case 0x5584: case 0x5599: case 0x55a0: case 0x55a8:
    case 0x55af: case 0x55b7: case 0x55be: case 0x55c3: case 0x55c8: case 0x55cd:
        G(PTR(c.pc==0x557f || c.pc==0x5584 ? 0x46 : 0x42,c.y,&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x5583: case 0x55a7: case 0x55ae: case 0x55b6:
    case 0x55bd: case 0x55c2: case 0x55c7: case 0x55cc:
        ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5597: c.y=6; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x559b: compare(&c,0xff); c.pc+=2; n=2; break;
    case 0x559d: c.pc=(c.p&2u) ? 0x55e9 : 0x559f; n=(c.p&2u) ? 4 : 2; break;
    case 0x55a5: case 0x55ac: case 0x55b4: case 0x55bb:
    case 0x55c0: case 0x55c5: case 0x55ca: case 0x55cf:
        G(Z(0x44,&lo) && Z(0x45,&hi) &&
          W((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a)); c.pc+=2; n=7; break;
    case 0x55d1: case 0x55dc: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x55e7: c.pc=0x5597; n=4; break;
    case 0x55eb: case 0x55f0:
        G(W(c.pc==0x55eb ? 0x4eef : 0x4ef0,c.a)); c.pc+=3; n=5; break;
    case 0x55f3: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef PTR
#undef S
#undef Z
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* The sprite-work initializer can branch directly here. The countdown and
 * initialization are live RAM operations. The $5D4F update and $5DDB callee
 * remain separate boundaries until their source owners are available. */
static TheronV1LoadedEntryResult loaded_sprite_init_tail(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0xad,0x26,0x5e,0xd0,0x2e,0xce,0x27,0x5e,0xd0,0x28,
        0xa9,0x01,0x8d,0x27,0x5e,0xa9,0xe0,0x85,0x5c,
        0xa9,0x58,0x85,0x5d,0xad,0x6a,0x3b,0x85,0x5e,
        0xad,0x6b,0x3b,0x85,0x5f,0x9c,0x29,0x5e,
        0xad,0x6f,0x3b,0x8d,0x2a,0x5e,0x20,0xdb,0x5d,
        0xa9,0x08,0x8d,0x26,0x5e,0x60};
    static const uint8_t lengths[]={3,2,3,2,2,3,2,2,2,2,3,2,3,2,3,3,3,3,2,3,1};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 ||
        b->mpr[7]!=0 || !dir_frame(b,cpu->sp,0,0x4983) ||
        cpu->pc<0x5d1c || cpu->pc>0x5d4e) return THERON_LOADED_ENTRY_INVALID;
    unsigned off=0,k=0;
    while (off<(unsigned)(cpu->pc-0x5d1c) && k<sizeof lengths)
        off+=lengths[k++];
    if (off!=(unsigned)(cpu->pc-0x5d1c) || k>=sizeof lengths) return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    for (unsigned i=0;i<lengths[k];i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(cpu->pc+i),&v) ||
            v!=code[off+i]) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint16_t next=(uint16_t)(c.pc+lengths[k]);
    unsigned n=0;
#define R(a,vp) theron_v1_scene_cold_bus_read(b,(a),(vp))
#define W(a,vv) theron_v1_scene_cold_bus_write(b,(a),(vv))
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch (code[off]) {
    case 0xad:
        G(R((uint16_t)(code[off+1]|((uint16_t)code[off+2]<<8)),&c.a));
        nz(&c,c.a); n=5; break;
    case 0xd0:
        if (!(c.p&2u)) { next=(uint16_t)(next+(int8_t)code[off+1]); n=4; }
        else n=2;
        break;
    case 0xce:
        G(R(0x5e27,&v)); --v; G(W(0x5e27,v)); nz(&c,v); n=7; break;
    case 0xa9: c.a=code[off+1]; nz(&c,c.a); n=2; break;
    case 0x85: G(W((uint16_t)(0x2000u|code[off+1]),c.a)); n=4; break;
    case 0x8d: G(W((uint16_t)(code[off+1]|((uint16_t)code[off+2]<<8)),c.a)); n=5; break;
    case 0x9c: G(W(0x5e29,0)); n=5; break;
    case 0x20:
        G(push(b,&c,0x5d)); G(push(b,&c,0x48)); next=0x5ddb; n=7; break;
    case 0x60:
        G(R((uint16_t)(0x2100u|++c.sp),&v));
        { uint8_t hi; G(R((uint16_t)(0x2100u|++c.sp),&hi));
          next=(uint16_t)((v|((uint16_t)hi<<8))+1u); }
        n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef W
#undef G
    c.pc=next; *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* The sprite work-area initializer. TII copies the preceding byte forward
 * through the live mapped bus as one interrupt-atomic instruction. */
static TheronV1LoadedEntryResult loaded_sprite_init(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0x2c,0x69,0x3b,0x50,0x33,0xa9,0xe0,0x85,0x5c,
        0xa9,0x58,0x85,0x5d,0x9c,0xe0,0x58,
        0x73,0xe0,0x58,0xe1,0x58,0xff,0x03,0xa2,0x07,
        0x9e,0x16,0x5e,0x9e,0x1e,0x5e,0xca,0x10,0xf7,
        0xad,0x69,0x3b,0x29,0xbf,0x8d,0x69,0x3b,
        0xa9,0x01,0x8d,0x27,0x5e,0xa9,0x08,0x8d,0x28,0x5e,
        0x9c,0x26,0x5e,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 ||
        b->mpr[7]!=0 || !dir_frame(b,cpu->sp,0,0x4983))
        return THERON_LOADED_ENTRY_INVALID;
    static const uint8_t lens[]={
        3,2,2,2,2,2,3,7,2,3,3,1,2,3,2,3,2,3,2,3,3,1};
    unsigned off=0,k=0;
    while (off<(unsigned)(cpu->pc-0x5ce4u) && k<sizeof lens) off+=lens[k++];
    if (off!=(unsigned)(cpu->pc-0x5ce4u) || k>=sizeof lens)
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    for (unsigned i=0;i<lens[k];i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(cpu->pc+i),&v) ||
            v!=code[off+i]) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint16_t next=(uint16_t)(c.pc+lens[k]);
    unsigned n=0;
#define R(a,vp) theron_v1_scene_cold_bus_read(b,(a),(vp))
#define W(a,vv) theron_v1_scene_cold_bus_write(b,(a),(vv))
    switch (code[off]) {
    case 0x2c:
        if (!R(0x3b69,&v)) return THERON_LOADED_ENTRY_INVALID;
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((c.a&v) ? 0u : 2u));
        n=5; break;
    case 0x50: if (!(c.p&0x40u)) {next=0x5d1c;n=4;} else n=2; break;
    case 0xa9: c.a=code[off+1]; nz(&c,c.a); n=2; break;
    case 0x85: if (!W((uint16_t)(0x2000u|code[off+1]),c.a)) return THERON_LOADED_ENTRY_INVALID; n=4; break;
    case 0x9c:
        if (!W((uint16_t)(code[off+1]|((uint16_t)code[off+2]<<8)),0)) return THERON_LOADED_ENTRY_INVALID;
        n=5; break;
    case 0x73:
        for (unsigned i=0;i<0x3ffu;i++)
            if (!R((uint16_t)(0x58e0u+i),&v) || !W((uint16_t)(0x58e1u+i),v))
                return THERON_LOADED_ENTRY_INVALID;
        n=17+6*0x3ff; break;
    case 0xa2: c.x=code[off+1]; nz(&c,c.x); n=2; break;
    case 0x9e:
        if (!W((uint16_t)((code[off+1]|((uint16_t)code[off+2]<<8))+c.x),0))
            return THERON_LOADED_ENTRY_INVALID;
        n=5; break;
    case 0xca: --c.x; nz(&c,c.x); n=2; break;
    case 0x10: if (!(c.p&0x80u)) {next=(uint16_t)(next+(int8_t)code[off+1]);n=4;} else n=2; break;
    case 0xad:
        if (!R(0x3b69,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); n=5; break;
    case 0x29: c.a&=code[off+1]; nz(&c,c.a); n=2; break;
    case 0x8d:
        if (!W((uint16_t)(code[off+1]|((uint16_t)code[off+2]<<8)),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        n=5; break;
    case 0x60: {
        uint8_t hi;
        if (!R((uint16_t)(0x2100u|++c.sp),&v) ||
            !R((uint16_t)(0x2100u|++c.sp),&hi)) return THERON_LOADED_ENTRY_INVALID;
        next=(uint16_t)((v|((uint16_t)hi<<8))+1u); n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef W
    c.pc=next; *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* The sprite list builder shares the $55FF pointer reader with the
 * interrupt code, but has its own live caller frame at $5280. */
static TheronV1LoadedEntryResult loaded_sprite_list(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t call[]={0x20,0xff,0x55,0xb2,0x42,0xd0,0x04,
        0xc6,0x3e,0xc6,0x3e,0x4c,0xd8,0x51};
    static const uint8_t reader[]={0xa9,0xdb,0x85,0x42,0xa9,0x4d,0x85,0x43,
        0xa4,0x3e,0xb1,0x4a,0xe6,0x3e,0x18,0x65,0x42,0x85,0x42,0x90,0x02,0xe6,0x43,0x60};
    static const uint8_t writer[]={0xa0,0x0c,0xa5,0x4a,0x18,0x65,0x3e,0x91,
        0x48,0xc8,0x62,0x65,0x4b,0x91,0x48,0x60};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
#define Z(a,v) R((uint16_t)(0x2000u|(uint8_t)(a)),(v))
#define S(a,v) W((uint16_t)(0x2000u|(uint8_t)(a)),(v))
#define PTR(z,idx,out) (Z(z,&lo) && Z((uint8_t)((z)+1u),&hi) && \
        R((uint16_t)((lo|((uint16_t)hi<<8))+(idx)),(out)))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 && b->mpr[7]==0);
    uint16_t pc=cpu->pc;
    bool sub=pc>=0x55ff && pc<=0x5616;
    G(dir_frame(b,cpu->sp,sub ? 2u : 0u,0x5162) &&
      dir_frame(b,cpu->sp,sub ? 5u : 3u,0x49ce));
    if (sub) G(dir_frame(b,cpu->sp,0,0x5282) || dir_frame(b,cpu->sp,0,0x5318));
    const uint8_t *code= sub ? reader : pc>=0x51d8 && pc<=0x51e7 ? writer : call;
    uint16_t base=sub ? 0x55ff : code==writer ? 0x51d8 : 0x5280;
    unsigned size=sub ? sizeof reader : code==writer ? sizeof writer : sizeof call;
    G(pc>=base && (unsigned)(pc-base)<size);
    for (unsigned i=0;i<size;i++) G(R((uint16_t)(base+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    switch(pc) {
    case 0x5280: G(push(b,&c,0x52) && push(b,&c,0x82)); c.pc=0x55ff; n=7; break;
    case 0x55ff: case 0x5603:
        c.a=pc==0x55ff ? 0xdb : 0x4d; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5601: case 0x5605:
        G(S(pc==0x5601 ? 0x42 : 0x43,c.a)); c.pc+=2; n=4; break;
    case 0x5607: G(Z(0x3e,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x5609: G(PTR(0x4a,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x560b: G(Z(0x3e,&v)); ++v; G(S(0x3e,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 0x560d: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x560e: case 0x51dd: case 0x51e3:
        G(Z(pc==0x560e ? 0x42 : pc==0x51dd ? 0x3e : 0x4b,&v));
        adc(&c,v); c.pc+=2; n=4; break;
    case 0x5610: G(S(0x42,c.a)); c.pc+=2; n=4; break;
    case 0x5612: c.pc=(c.p&1u) ? 0x5614 : 0x5616; n=(c.p&1u) ? 2 : 4; break;
    case 0x5614: G(Z(0x43,&v)); ++v; G(S(0x43,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 0x5283: G(PTR(0x42,0,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x5285: c.pc=(c.p&2u) ? 0x5287 : 0x528b; n=(c.p&2u) ? 2 : 4; break;
    case 0x5287: case 0x5289:
        G(Z(0x3e,&v)); --v; G(S(0x3e,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 0x528b: c.pc=0x51d8; n=4; break;
    case 0x51d8: c.y=0x0c; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x51da: G(Z(0x4a,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x51dc: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x51df: case 0x51e5:
        G(Z(0x48,&lo) && Z(0x49,&hi) &&
          W((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a)); c.pc+=2; n=7; break;
    case 0x51e1: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x51e2: c.a=0; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5616: case 0x51e7:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef PTR
#undef S
#undef Z
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* Build the next sprite record from the live descriptor, then tail-call
 * the shared $519F dispatcher. */
static TheronV1LoadedEntryResult loaded_sprite_record(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa4,0x3e,0xb1,0x4a,0x85,0x38,0xc8,0xb1,0x4a,
        0x85,0x39,0xad,0xe3,0x4d,0x18,0x65,0x38,0x85,0x38,0xad,0xe4,0x4d,
        0x65,0x39,0x85,0x39,0xa0,0x0e,0xa5,0x38,0x91,0x48,0xc8,0xa5,0x39,
        0x91,0x48,0xe6,0x3e,0xe6,0x3e,0x4c,0xbf,0x51};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
#define Z(a,v) R((uint16_t)(0x2000u|(uint8_t)(a)),(v))
#define S(a,v) W((uint16_t)(0x2000u|(uint8_t)(a)),(v))
#define PTR(z,idx,out) (Z(z,&lo) && Z((uint8_t)((z)+1u),&hi) && \
        R((uint16_t)((lo|((uint16_t)hi<<8))+(idx)),(out)))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 && b->mpr[7]==0 &&
        dir_frame(b,cpu->sp,0,0x5162) && dir_frame(b,cpu->sp,3,0x49ce));
    for (unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x5246u+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x5246: G(Z(0x3e,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x5248: case 0x524d:
        G(PTR(0x4a,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x524a: case 0x524f: case 0x5257: case 0x525e:
        G(S(c.pc==0x524a || c.pc==0x5257 ? 0x38 : 0x39,c.a)); c.pc+=2; n=4; break;
    case 0x524c: case 0x5266: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5251: case 0x5259:
        G(R(c.pc==0x5251 ? 0x4de3 : 0x4de4,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x5254: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5255: case 0x525c:
        G(Z(c.pc==0x5255 ? 0x38 : 0x39,&v)); adc(&c,v); c.pc+=2; n=4; break;
    case 0x5260: c.y=0x0e; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x5262: case 0x5267:
        G(Z(c.pc==0x5262 ? 0x38 : 0x39,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5264: case 0x5269:
        G(Z(0x48,&lo) && Z(0x49,&hi) &&
          W((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a)); c.pc+=2; n=7; break;
    case 0x526b: case 0x526d:
        G(Z(0x3e,&v)); ++v; G(S(0x3e,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 0x526f: c.pc=0x51bf; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef PTR
#undef S
#undef Z
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* The sprite list's pointer update calls the shared $55F4 writer before
 * updating its live record pointer and tail-calling $51D8. */
static TheronV1LoadedEntryResult loaded_sprite_pointer(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa0,0x0e,0xb1,0x48,0x85,0x42,0xc8,0xb1,
        0x48,0x85,0x43,0xb2,0x42,0x20,0xf4,0x55,0xa0,0x01,0xb1,0x42,
        0xa0,0x08,0x3a,0x91,0x48,0xa9,0x02,0x18,0x65,0x42,0x85,0x42,
        0x90,0x02,0xe6,0x43,0xa0,0x0e,0xa5,0x42,0x91,0x48,0xc8,0xa5,
        0x43,0x91,0x48,0x4c,0xd8,0x51};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
#define Z(a,v) R((uint16_t)(0x2000u|(uint8_t)(a)),(v))
#define S(a,v) W((uint16_t)(0x2000u|(uint8_t)(a)),(v))
#define PTR(z,idx,out) (Z(z,&lo) && Z((uint8_t)((z)+1u),&hi) && \
        R((uint16_t)((lo|((uint16_t)hi<<8))+(idx)),(out)))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 && b->mpr[7]==0 &&
        dir_frame(b,cpu->sp,0,0x5162) && dir_frame(b,cpu->sp,3,0x49ce));
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x5214u+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x5214:
        c.y=0x0e; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x5216: case 0x521b: case 0x5226:
        G(PTR(c.pc==0x5226 ? 0x42 : 0x48,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x5218: case 0x521d: case 0x5232:
        G(S(c.pc==0x5218 || c.pc==0x5232 ? 0x42 : 0x43,c.a)); c.pc+=2; n=4; break;
    case 0x521a: case 0x523e: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x521f: G(PTR(0x42,0,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x5221: G(push(b,&c,0x52) && push(b,&c,0x23)); c.pc=0x55f4; n=7; break;
    case 0x5224: case 0x5228: case 0x5238:
        c.y=c.pc==0x5224 ? 1 : c.pc==0x5228 ? 8 : 0x0e;
        nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x522a: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x522b: case 0x523c: case 0x5241:
        G(Z(0x48,&lo) && Z(0x49,&hi) &&
          W((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a)); c.pc+=2; n=7; break;
    case 0x522d: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x522f: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5230:
        G(Z(0x42,&v)); adc(&c,v); c.pc+=2; n=4; break;
    case 0x5234: c.pc=(c.p&1u) ? 0x5236 : 0x5238; n=(c.p&1u) ? 2 : 4; break;
    case 0x5236: G(Z(0x43,&v)); ++v; G(S(0x43,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 0x523a: case 0x523f:
        G(Z(c.pc==0x523a ? 0x42 : 0x43,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5243: c.pc=0x51d8; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef PTR
#undef S
#undef Z
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* Initialize the eight sprite counters through the source's indexed loop. */
static TheronV1LoadedEntryResult loaded_sprite_counters(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa2,0x07,0x9e,0x1e,0x5e,0x8a,0x18,
        0x7d,0x16,0x5e,0x89,0x08,0xf0,0x05,0x29,0x07,0xfe,0x1e,
        0x5e,0x9d,0x16,0x5e,0xca,0xd0,0xe9,0x60};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 && b->mpr[7]==0 &&
        dir_frame(b,cpu->sp,0,0x5d48) && dir_frame(b,cpu->sp,2,0x4983));
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x5ddbu+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x5ddb: c.x=7; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x5ddd: G(W((uint16_t)(0x5e1eu+c.x),0)); c.pc+=3; n=5; break;
    case 0x5de0: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5de1: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5de2: G(R((uint16_t)(0x5e16u+c.x),&v)); adc(&c,v); c.pc+=3; n=5; break;
    case 0x5de5: c.p=(uint8_t)((c.p&~2u)|((c.a&8u) ? 0u : 2u)); c.pc+=2; n=2; break;
    case 0x5de7: if (c.p&2u) {c.pc=0x5dee; n=4;} else {c.pc+=2; n=2;} break;
    case 0x5de9: c.a&=7u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5deb:
        G(R((uint16_t)(0x5e1eu+c.x),&v)); ++v;
        G(W((uint16_t)(0x5e1eu+c.x),v)); nz(&c,v); c.pc+=3; n=7; break;
    case 0x5dee: G(W((uint16_t)(0x5e16u+c.x),c.a)); c.pc+=3; n=6; break;
    case 0x5df1: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x5df2: if (!(c.p&2u)) {c.pc=0x5ddd; n=4;} else {c.pc+=2; n=2;} break;
    case 0x5df4:
        G(R((uint16_t)(0x2100u|++c.sp),&lo) && R((uint16_t)(0x2100u|++c.sp),&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* Advance the source's four sprite slots. The saved loop count remains
 * on the live stack across both source subcalls. */
static TheronV1LoadedEntryResult loaded_sprite_tick(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0xa9,0x04,0x48,0xad,0x29,0x5e,0xcd,0x6e,0x3b,0x90,0x0e,
        0xad,0x2a,0x5e,0xf0,0x09,0xce,0x2a,0x5e,0x20,0x93,0x5d,
        0x20,0xf5,0x5d,0xee,0x29,0x5e,0xa5,0x5c,0x18,0x69,0x20,
        0x85,0x5c,0x90,0x02,0xe6,0x5d,0xa5,0x5e,0x18,0x69,0x20,
        0x85,0x5e,0x90,0x02,0xe6,0x5f,0x68,0x3a,0xd0,0xcc,
        0xce,0x26,0x5e,0xd0,0x08,0xce,0x28,0x5e,0xd0,0x03,
        0x9c,0x69,0x3b,0x60};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
#define Z(a,v) R((uint16_t)(0x2000u|(a)),(v))
#define S(a,v) W((uint16_t)(0x2000u|(a)),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 && b->mpr[7]==0);
    unsigned depth=cpu->pc==0x5d4f || cpu->pc==0x5d51 ||
        (cpu->pc>=0x5d82 && cpu->pc<=0x5d92) ? 0u : 1u;
    /* $5D51 is PHA, before its write. */
    G(dir_frame(b,cpu->sp,depth,0x4983));
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x5d4fu+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x5d4f: c.a=4; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5d51: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 0x5d52: case 0x5d5a:
        G(R(c.pc==0x5d52 ? 0x5e29 : 0x5e2a,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x5d55: {
        G(R(0x3b6e,&v)); compare(&c,v); c.pc+=3; n=5; break;
    }
    case 0x5d58:
        if (!(c.p&1u)) {c.pc=0x5d68;n=4;} else {c.pc+=2;n=2;} break;
    case 0x5d5d:
        if (c.p&2u) {c.pc=0x5d68;n=4;} else {c.pc+=2;n=2;} break;
    case 0x5d5f: case 0x5d85: case 0x5d8a: {
        uint16_t a=c.pc==0x5d5f ? 0x5e2a : c.pc==0x5d85 ? 0x5e26 : 0x5e28;
        G(R(a,&v)); --v; G(W(a,v)); nz(&c,v); c.pc+=3; n=7; break;
    }
    case 0x5d62: case 0x5d65: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=c.pc==0x5d62 ? 0x5d93 : 0x5df5; n=7; break;
    }
    case 0x5d68:
        G(R(0x5e29,&v)); ++v; G(W(0x5e29,v)); nz(&c,v); c.pc+=3; n=7; break;
    case 0x5d6b: case 0x5d76:
        G(Z(c.pc==0x5d6b ? 0x5c : 0x5e,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5d6d: case 0x5d78: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5d6e: case 0x5d79: adc(&c,0x20); c.pc+=2; n=2; break;
    case 0x5d70: case 0x5d7b:
        G(S(c.pc==0x5d70 ? 0x5c : 0x5e,c.a)); c.pc+=2; n=4; break;
    case 0x5d72: case 0x5d7d:
        if (!(c.p&1u)) {c.pc=(uint16_t)(c.pc+4u);n=4;} else {c.pc+=2;n=2;} break;
    case 0x5d74: case 0x5d7f: {
        uint8_t z=c.pc==0x5d74 ? 0x5d : 0x5f;
        G(Z(z,&v)); ++v; G(S(z,v)); nz(&c,v); c.pc+=2; n=6; break;
    }
    case 0x5d81:
        G(R((uint16_t)(0x2100u|++c.sp),&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0x5d82: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5d83:
        if (!(c.p&2u)) {c.pc=0x5d51;n=4;} else {c.pc+=2;n=2;} break;
    case 0x5d88: case 0x5d8d:
        if (!(c.p&2u)) {c.pc=0x5d92;n=4;} else {c.pc+=2;n=2;} break;
    case 0x5d8f: G(W(0x3b69,0)); c.pc+=3; n=5; break;
    case 0x5d92:
        G(R((uint16_t)(0x2100u|++c.sp),&lo) && R((uint16_t)(0x2100u|++c.sp),&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef S
#undef Z
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* Expand the source sprite bits through the live lookup table. The
 * saved X and pixel byte remain on the CPU stack during each iteration. */
static TheronV1LoadedEntryResult loaded_sprite_expand(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xc2,0xa2,0x10,0xda,0x64,0x60,0xc8,0xb1,0x5e,0x4a,0x88,0xb1,0x5e,0x48,0x2a,0x2a,0x2a,0x29,0x07,0xaa,0xbd,0x1e,0x5e,0xf0,0x02,0xe7,0x60,0x68,0x48,0x4a,0x4a,0x4a,0x29,0x07,0xaa,0xbd,0x1e,0x5e,0xf0,0x02,0xb7,0x60,0x68,0x29,0x07,0xaa,0xbd,0x1e,0x5e,0xf0,0x02,0x87,0x60,0xb1,0x5c,0x18,0x65,0x60,0x91,0x5c,0x62,0xc8,0x71,0x5c,0x91,0x5c,0xc8,0xfa,0xca,0xd0,0xbc,0x60};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
#define Z(a,v) R((uint16_t)(0x2000u|(a)),(v))
#define S(a,v) W((uint16_t)(0x2000u|(a)),(v))
#define PTR(z,idx,out) (Z(z,&lo) && Z((z)+1,&hi) && \
        R((uint16_t)((lo|((uint16_t)hi<<8))+(idx)),(out)))
#define PUT(z,idx,val) (Z(z,&lo) && Z((z)+1,&hi) && \
        W((uint16_t)((lo|((uint16_t)hi<<8))+(idx)),(val)))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 && b->mpr[7]==0);
    bool frame=false;
    for(unsigned depth=0;depth<=2;depth++)
        if (dir_frame(b,cpu->sp,depth,0x5d64) &&
            dir_frame(b,cpu->sp,depth+3u,0x4983)) frame=true;
    G(frame);
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x5d93u+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x5d93: c.y=0; ++c.pc; n=2; break;
    case 0x5d94: c.x=16; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x5d96: G(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 0x5d97: G(S(0x60,0)); c.pc+=2; n=4; break;
    case 0x5d99: case 0x5dd0: case 0x5dd5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5d9a: case 0x5d9e:
        G(PTR(0x5e,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x5d9c: case 0x5db0: case 0x5db1: case 0x5db2:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5d9d: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5da0: case 0x5daf: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 0x5da1: case 0x5da2: case 0x5da3: {
        uint8_t carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
        nz(&c,c.a); ++c.pc; n=2; break;
    }
    case 0x5da4: case 0x5db3: case 0x5dbe:
        c.a&=7u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5da6: case 0x5db5: case 0x5dc0: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x5da7: case 0x5db6: case 0x5dc1:
        G(R((uint16_t)(0x5e1eu+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x5daa: case 0x5db9: case 0x5dc4:
        if (c.p&2u) {c.pc+=4;n=4;} else {c.pc+=2;n=2;} break;
    case 0x5dac: case 0x5dbb: case 0x5dc6: {
        unsigned bit=c.pc==0x5dac ? 6u : c.pc==0x5dbb ? 3u : 0u;
        G(Z(0x60,&v)); G(S(0x60,(uint8_t)(v|(1u<<bit)))); c.pc+=2; n=7; break;
    }
    case 0x5dae: case 0x5dbd:
        G(R((uint16_t)(0x2100u|++c.sp),&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0x5dc8: G(PTR(0x5c,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x5dca: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5dcb: G(Z(0x60,&v)); adc(&c,v); c.pc+=2; n=4; break;
    case 0x5dcd: case 0x5dd3: G(PUT(0x5c,c.y,c.a)); c.pc+=2; n=7; break;
    case 0x5dcf: c.a=0; ++c.pc; n=2; break;
    case 0x5dd1: G(PTR(0x5c,c.y,&v)); adc(&c,v); c.pc+=2; n=7; break;
    case 0x5dd6: G(R((uint16_t)(0x2100u|++c.sp),&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
    case 0x5dd7: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x5dd8: if (!(c.p&2u)) {c.pc=0x5d96;n=4;} else {c.pc+=2;n=2;} break;
    case 0x5dda:
        G(R((uint16_t)(0x2100u|++c.sp),&lo) && R((uint16_t)(0x2100u|++c.sp),&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef PUT
#undef PTR
#undef S
#undef Z
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* $5DF5 patches the source operand of its TIA from the live sprite
 * pointer, then transfers sixteen VCE colors. The block is IRQ-atomic. */
static TheronV1LoadedEntryResult loaded_sprite_palette(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t prefix[]={
        0xa5,0x5c,0x8d,0x0f,0x5e,0xa5,0x5d,0x8d,0x10,0x5e,
        0xad,0x29,0x5e,0x0a,0x0a,0x0a,0x0a,0x8d,0x02,0x04,
        0x62,0x2a,0x8d,0x03,0x04};
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 && b->mpr[7]==0 &&
        dir_frame(b,cpu->sp,0,0x5d67) && dir_frame(b,cpu->sp,3,0x4983));
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof prefix;i++) G(R((uint16_t)(0x5df5u+i),&v) && v==prefix[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x5df5: case 0x5dfa:
        G(R((uint16_t)(0x2000u|(c.pc==0x5df5 ? 0x5cu : 0x5du)),&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5df7: case 0x5dfc: case 0x5e06: case 0x5e0b:
        G(W(c.pc==0x5df7 ? 0x5e0f : c.pc==0x5dfc ? 0x5e10 :
            c.pc==0x5e06 ? 0x0402 : 0x0403,c.a));
        n=c.pc>=0x5e06 ? 6 : 5; c.pc+=3; break;
    case 0x5dff: G(R(0x5e29,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x5e02: case 0x5e03: case 0x5e04: case 0x5e05:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5e09: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
    case 0x5e0a: {
        uint8_t carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
        nz(&c,c.a); ++c.pc; n=2; break;
    }
    case 0x5e0e: {
        uint8_t op,d0,d1,l0,l1;
        G(R(0x5e0e,&op) && op==0xe3 && R(0x5e0f,&lo) && R(0x5e10,&hi) &&
          R(0x5e11,&d0) && R(0x5e12,&d1) && R(0x5e13,&l0) && R(0x5e14,&l1) &&
          d0==4 && d1==4 && l0==32 && !l1);
        uint16_t src=(uint16_t)(lo|((uint16_t)hi<<8));
        for (unsigned i=0;i<32u;i++)
            G(R((uint16_t)(src+i),&v) && W((uint16_t)(0x0404u+(i&1u)),v));
        c.pc+=7; n=209; break;
    }
    case 0x5e15:
        G(R(0x5e15,&v) && v==0x60 &&
          R((uint16_t)(0x2100u|++c.sp),&lo) &&
          R((uint16_t)(0x2100u|++c.sp),&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* Update the scrolling counters through the source's self-modifying
 * ADC/SBC instructions, then configure the live display registers. */
static TheronV1LoadedEntryResult loaded_sprite_scroll(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t scroll[]={0xad,0x11,0x4c,0xf0,0x57,0xad,0x10,0x4c,0x3a,0x8d,0x10,0x4c,0xd0,0x4e,0xad,0x0f,0x4c,0x8d,0x10,0x4c,0xa0,0x69,0xad,0x0d,0x4c,0xf0,0x1c,0x49,0xff,0x1a,0x8d,0x0d,0x4c,0x10,0x02,0xa0,0xe9,0x8c,0xe2,0x4b,0x18,0x6d,0x0c,0x22,0x8d,0x0c,0x22,0xad,0x0d,0x22,0x69,0x00,0x8d,0x0d,0x22,0xa0,0x69,0xf0,0x1f,0xad,0x0e,0x4c,0x49,0xff,0x1a,0x8d,0x0e,0x4c,0x10,0x02,0xa0,0xe9,0x8c,0x05,0x4c,0x18,0x6d,0x10,0x22,0x8d,0x10,0x22,0xad,0x11,0x22,0x69,0x00,0x8d,0x11,0x22,0xa9,0x01,0x60};
    static const uint8_t caller[]={0x20,0xb0,0x4b,0x09,0x00,0xd0,0x06,0xad,0xc3,0x47,0x0a,0x90,0x29,0x03,0x08,0xad,0x10,0x22,0x8d,0x02,0x00,0xad,0x11,0x22,0x8d,0x03,0x00,0xad,0x78,0x3b,0xd0,0x10,0x03,0x07,0xad,0x0c,0x22,0x8d,0x02,0x00,0xad,0x0d,0x22,0x8d,0x03,0x00,0x80,0x06,0x03,0x07,0x13,0x00,0x23,0x00,0x20,0xde,0x56,0x20};
    uint8_t v;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 && b->mpr[7]==0);
    bool sub=cpu->pc>=0x4bb0 && cpu->pc<=0x4c0c;
    if (sub) {
        G(dir_frame(b,cpu->sp,0,0x4986));
        for(unsigned i=0;i<3;i++) G(R((uint16_t)(0x4984u+i),&v) && v==caller[i]);
        for(unsigned i=0;i<sizeof scroll;i++) {
            G(R((uint16_t)(0x4bb0u+i),&v));
            if (i==0x32u || i==0x55u) G(v==0x69 || v==0xe9);
            else G(v==scroll[i]);
        }
    } else {
        G(cpu->pc>=0x4984 && cpu->pc<=0x49ba);
        { static const uint8_t prior[]={0x20,0xe4,0x5c};
          for(unsigned i=0;i<sizeof prior;i++) G(R((uint16_t)(0x4981u+i),&v) && v==prior[i]); }
        for(unsigned i=0;i<sizeof caller;i++) G(R((uint16_t)(0x4984u+i),&v) && v==caller[i]);
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x4984: G(push(b,&c,0x49) && push(b,&c,0x86)); c.pc=0x4bb0; n=7; break;
    case 0x4987: c.a|=0; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4989: if (!(c.p&2u)) {c.pc=0x4991;n=4;} else {c.pc+=2;n=2;} break;
    case 0x498b: G(R(0x47c3,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x498e: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x498f: if (!(c.p&1u)) {c.pc=0x49ba;n=4;} else {c.pc+=2;n=2;} break;
    case 0x4991: case 0x49a4: case 0x49b4:
        G(W(0,c.pc==0x4991 ? 8 : 7)); c.pc+=2; n=4; break;
    case 0x4993: case 0x4999: case 0x49a6: case 0x49ac:
        G(R(c.pc==0x4993 ? 0x2210 : c.pc==0x4999 ? 0x2211 :
            c.pc==0x49a6 ? 0x220c : 0x220d,&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x4996: case 0x499c: case 0x49a9: case 0x49af:
        G(W(c.pc==0x4996 || c.pc==0x49a9 ? 2 : 3,c.a));
        c.pc+=3; n=6; break;
    case 0x499f: G(R(0x3b78,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x49a2: if (!(c.p&2u)) {c.pc=0x49b4;n=4;} else {c.pc+=2;n=2;} break;
    case 0x49b2: c.pc=0x49ba; n=4; break;
    case 0x49b6: G(W(2,0)); c.pc+=2; n=4; break;
    case 0x49b8: G(W(3,0)); c.pc+=2; n=4; break;
    case 0x49ba: G(push(b,&c,0x49) && push(b,&c,0xbc)); c.pc=0x56de; n=7; break;
    case 0x4bb0: case 0x4bb5: case 0x4bbe: case 0x4bc6: case 0x4bdf:
    case 0x4beb: case 0x4c02:
        G(R(c.pc==0x4bb0 ? 0x4c11 : c.pc==0x4bb5 || c.pc==0x4bc1 ? 0x4c10 :
            c.pc==0x4bbe ? 0x4c0f : c.pc==0x4bc6 ? 0x4c0d :
            c.pc==0x4bdf ? 0x220d : c.pc==0x4beb ? 0x4c0e : 0x2211,&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x4bb3: case 0x4bbc: case 0x4bc9: case 0x4bd1:
    case 0x4be9: case 0x4bf4: {
        uint8_t op=scroll[c.pc-0x4bb0];
        bool take=op==0xf0 ? (c.p&2u)!=0 : op==0xd0 ? !(c.p&2u) : !(c.p&0x80u);
        uint8_t rel=scroll[c.pc-0x4bb0+1u]; c.pc+=2;
        if(take) {c.pc=(uint16_t)(c.pc+(int8_t)rel);n=4;} else n=2;
        break;
    }
    case 0x4bb8: case 0x4bcd: case 0x4bf0: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4bb9: case 0x4bc1: case 0x4bce: case 0x4bdc:
    case 0x4be4: case 0x4bf1: case 0x4bff: case 0x4c07: {
        uint16_t a=(uint16_t)(scroll[c.pc-0x4bb0+1u]|((uint16_t)scroll[c.pc-0x4bb0+2u]<<8));
        G(W(a,c.a)); c.pc+=3; n=5; break;
    }
    case 0x4bc4: case 0x4bd3: case 0x4be7: case 0x4bf6:
        c.y=scroll[c.pc-0x4bb0+1u]; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x4bcb: case 0x4bee: c.a^=0xffu; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4bd5: case 0x4bf8:
        G(W(c.pc==0x4bd5 ? 0x4be2 : 0x4c05,c.y)); c.pc+=3; n=5; break;
    case 0x4bd8: case 0x4bfb: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x4bd9: case 0x4bfc:
        G(R(c.pc==0x4bd9 ? 0x220c : 0x2210,&v)); adc(&c,v); c.pc+=3; n=5; break;
    case 0x4be2: case 0x4c05:
        G(R(c.pc,&v)); adc(&c,v==0xe9 ? 0xffu : 0u); c.pc+=2; n=2; break;
    case 0x4c0a: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4c0c:
        G(R((uint16_t)(0x2100u|++c.sp),&v));
        {uint8_t hi; G(R((uint16_t)(0x2100u|++c.sp),&hi));
         c.pc=(uint16_t)((v|((uint16_t)hi<<8))+1u);}
        n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* The mapped input loop waits for VBlank and reads the physical pad.
 * The far calls at $6E80 remain separate source boundaries. */
/* The mapped pad wrappers call the bank trampoline with the live
 * coordinate in $0E. */
/* The bank-$80 VBlank wait samples the live game IRQ counter.
 * Interrupt arbitration remains with the boot bridge between instructions. */
/* The mapped wrapper temporarily selects the game data bank to clear
 * $4DDA, then restores the caller's live MPR2. */
/* Compare the live stage stream against the indexed input table.
 * The two-byte comparison preserves the first value on the CPU stack. */
static TheronV1LoadedEntryResult loaded_stage_compare(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t branches[]={0x44,0x1e,0xd0,0xf3,0x80,0xf7,0x44,0x18,
        0x90,0xf3,0xf0,0xf1,0x80,0xe9,0x44,0x10,0xb0,0xeb,0x80,0xe3,
        0x44,0x15,0x80,0xdd,0x44,0x11,0x80,0xe6,0x44,0x0d,0x80,0xf0};
    static const uint8_t single[]={0xc8,0xb1,0x1c,0xaa,0xbd,0x80,0x27,0xc8,0xd1,0x1c,0x60};
    static const uint8_t pair[]={0xc8,0xb1,0x1c,0xaa,0xbd,0x80,0x27,0x48,
        0xc8,0xb1,0x1c,0xaa,0x68,0xdd,0x80,0x27,0x60};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
      b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x80 && b->mpr[7]==0);
    uint16_t pc=cpu->pc;
    bool sub=pc>=0x41f8 && pc<=0x4213;
    unsigned depth=pc>=0x420bu && pc<=0x420fu ? 1u : 0u;
    if (sub) {
        bool ok=pc<=0x4202u ?
            (dir_frame(b,cpu->sp,depth,0x41d9) || dir_frame(b,cpu->sp,depth,0x41df) ||
             dir_frame(b,cpu->sp,depth,0x41e7)) :
            (dir_frame(b,cpu->sp,depth,0x41ed) || dir_frame(b,cpu->sp,depth,0x41f1) ||
             dir_frame(b,cpu->sp,depth,0x41f5));
        G(ok && theron_v1_native_stage_root_frame(b,cpu->sp,depth+2u));
    } else G(theron_v1_native_stage_root_frame(b,cpu->sp,0));
    for(unsigned i=0;i<sizeof branches;i++) G(R((uint16_t)(0x41d8u+i),&v) && v==branches[i]);
    for(unsigned i=0;i<sizeof single;i++) G(R((uint16_t)(0x41f8u+i),&v) && v==single[i]);
    for(unsigned i=0;i<sizeof pair;i++) G(R((uint16_t)(0x4203u+i),&v) && v==pair[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x41d8: case 0x41de: case 0x41e6:
    case 0x41ec: case 0x41f0: case 0x41f4: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=c.pc>=0x41ec ? 0x4203 : 0x41f8; n=8; break;
    }
    case 0x41da: c.pc=(c.p&2u) ? 0x41dc : 0x41cf; n=(c.p&2u) ? 2 : 4; break;
    case 0x41dc: c.pc=0x41d5; n=4; break;
    case 0x41e0: c.pc=(c.p&1u) ? 0x41e2 : 0x41d5; n=(c.p&1u) ? 2 : 4; break;
    case 0x41e2: c.pc=(c.p&2u) ? 0x41d5 : 0x41e4; n=(c.p&2u) ? 4 : 2; break;
    case 0x41e8: c.pc=(c.p&1u) ? 0x41d5 : 0x41ea; n=(c.p&1u) ? 4 : 2; break;
    case 0x41e4: case 0x41ea: c.pc=0x41cf; n=4; break;
    case 0x41ee: c.pc=0x41cd; n=4; break;
    case 0x41f2: c.pc=0x41da; n=4; break;
    case 0x41f6: c.pc=0x41e8; n=4; break;
    case 0x41f8: case 0x41ff: case 0x4203: case 0x420b:
        ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x41f9: case 0x4200: case 0x4204: case 0x420c:
        G(R(0x201c,&lo) && R(0x201d,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&v));
        if(c.pc==0x4200) compare(&c,v); else {c.a=v; nz(&c,c.a);}
        c.pc+=2; n=7; break;
    case 0x41fb: case 0x4206: case 0x420e:
        c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x41fc: case 0x4207:
        G(R((uint16_t)(0x2780u+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x420a: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 0x420f: G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0x4210: G(R((uint16_t)(0x2780u+c.x),&v)); compare(&c,v); c.pc+=3; n=5; break;
    case 0x4202: case 0x4213:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* Stage dispatch $46B8 reads the next stream byte before selecting the
 * bank trampoline or the regional VCE upload. Both calls return here. */
static TheronV1LoadedEntryResult loaded_stage_stream_test(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint8_t region,v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
      b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x80 &&
      b->mpr[3]==0x81 && b->mpr[7]==0 && R(0x42f6,&region) &&
      (region==0x27 || region==0x57) &&
      theron_v1_native_stage_root_frame(b,cpu->sp,0));
    uint16_t palette=region==0x57 ? 0x5e7d : 0x5e4d;
    const uint8_t code[]={0xc8,0xb1,0x1c,0xd0,0x07,0xa9,0x13,
        0x20,0xb7,0x3a,0x80,0x03,0x20,(uint8_t)palette,
        (uint8_t)(palette>>8),0x4c,0xf5,0x40};
    for (unsigned j=0;j<sizeof code;j++) G(R((uint16_t)(0x46b8u+j),&v) && v==code[j]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x46b8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x46b9:
        G(R(0x201c,&lo) && R(0x201d,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x46bb: c.pc=(c.p&2u) ? 0x46bd : 0x46c4; n=(c.p&2u) ? 2 : 4; break;
    case 0x46bd: c.a=0x13; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x46bf: case 0x46c4: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=c.pc==0x46bf ? 0x3ab7 : palette; n=7; break;
    }
    case 0x46c2: c.pc=0x46c7; n=4; break;
    case 0x46c7: c.pc=0x40f5; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* Initialize the stage work area and upload the source palette through
 * the VCE. The block transfers complete atomically on the CPU clock. */
static TheronV1LoadedEntryResult loaded_stage_palette(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint8_t v,region,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
      b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x80 &&
      b->mpr[7]==0 && R(0x42f6,&region) && (region==0x27 || region==0x57));
    bool jp=region==0x57;
    uint16_t base=jp ? 0x5e57 : 0x5e27;
    uint16_t pc=cpu->pc;
    unsigned off=(uint16_t)(pc-base);
    bool inner=off>=25u && !dir_frame(b,cpu->sp,0,0x46c6);
    unsigned frame=inner ? 2u : 0u;
    if (inner) G(dir_frame(b,cpu->sp,0,(uint16_t)(base+(off>=38u ? 11u : 13u))));
    bool signal=dir_frame(b,cpu->sp,frame,0x46c6);
    G((signal || dir_frame(b,cpu->sp,frame,0x42f7)) &&
      theron_v1_native_stage_root_frame(b,cpu->sp,frame+2u));
    if (signal) {
        G(b->mpr[3]==0x81 && R(0x46c4,&v) && v==0x20 &&
          R(0x46c5,&v) && v==(uint8_t)(base+38u) &&
          R(0x46c6,&v) && v==(uint8_t)((base+38u)>>8));
    }
    uint16_t palette=(uint16_t)(base+56u);
    uint8_t code[]={0x9c,0x9c,0x4f,0x73,0x9c,0x4f,0x9d,0x4f,0x37,0x00,
        0x44,0x1a,0x44,0x0b,0xa5,0x0c,0x8d,0xd9,0x4f,0xa5,0x0d,0x8d,0xda,0x4f,0x60,
        0xad,0xdb,0x4f,0x8d,0xd5,0x4f,0xad,0xdc,0x4f,0x8d,0xd6,0x4f,0x60,
        0xa9,0xe0,0x8d,0x02,0x04,0xa9,0x00,0x8d,0x03,0x04,
        0xe3,(uint8_t)palette,(uint8_t)(palette>>8),0x04,0x04,0x40,0x00,0x60};
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(base+i),&v) && v==code[i]);
    G(R(0x42f5,&v) && v==0x20 && R(0x42f7,&v) && v==0x5e);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (pc==0x42f5) return THERON_LOADED_ENTRY_INVALID;
    switch(off) {
    case 0: G(W(0x4f9c,0)); c.pc+=3; n=5; break;
    case 3:
        for(unsigned i=0;i<55;i++) {G(R((uint16_t)(0x4f9cu+i),&v)); G(W((uint16_t)(0x4f9du+i),v));}
        c.pc+=7; n=17+6*55; break;
    case 10: case 12: {
        uint16_t ret=(uint16_t)(pc+1u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+(off==10 ? 38u : 25u)); n=8; break;
    }
    case 14: case 19:
        G(R(off==14 ? 0x200c : 0x200d,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 16: case 21:
        G(W(off==16 ? 0x4fd9 : 0x4fda,c.a)); c.pc+=3; n=5; break;
    case 25: case 31:
        G(R(off==25 ? 0x4fdb : 0x4fdc,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 28: case 34:
        G(W(off==28 ? 0x4fd5 : 0x4fd6,c.a)); c.pc+=3; n=5; break;
    case 38: case 43: c.a=off==38 ? 0xe0 : 0; nz(&c,c.a); c.pc+=2; n=2; break;
    case 40: case 45: G(W(off==40 ? 0x0402 : 0x0403,c.a)); c.pc+=3; n=6; break;
    case 48:
        for(unsigned i=0;i<64;i++) {G(R((uint16_t)(palette+i),&v)); G(W((uint16_t)(0x0404u+(i&1u)),v));}
        c.pc+=7; n=17+7*64; /* VCE write steals one cycle per byte. */ break;
    case 24: case 37: case 55:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* Read the live stage stream into the three source parameters, then
 * invoke the existing table service. */
/* Preserve the stream byte across the bank selection and VDC service.
 * The bank selector reads its live base from $3009. */
/* $4653 is the second caller of the bank selection and record-copy
 * services. Its pushed stream byte sits above the live stage frames. */
static TheronV1LoadedEntryResult loaded_stage_4653(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xc8,0xb1,0x1c,0x48,0xc8,0xb1,0x1c,0xaa,
        0x20,0x00,0x4b,0x20,0x48,0x4f,0xad,0x79,0x4d,0x8d,0xdb,0x4f,
        0xad,0x7a,0x4d,0x8d,0xdc,0x4f,0x68,0x20,0,0,0x4c,0xf9,0x40};
    uint8_t v,lo,hi;
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    if (!theron_v1_scene_cold_bus_read(b,0x466f,&lo) ||
        !theron_v1_scene_cold_bus_read(b,0x4670,&hi) ||
        !((lo==0x29 && hi==0x57) || (lo==0xaf && hi==0x56)))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof code;i++) {
        uint8_t expected=i==28 ? lo : i==29 ? hi : code[i];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4653u+i),&v) ||
            v!=expected) return THERON_LOADED_ENTRY_INVALID;
    }
    uint16_t pc=cpu->pc;
    unsigned depth=pc<=0x4656u || pc>=0x466eu ? 0u : 1u;
    if (!theron_v1_native_stage_root_frame(b,cpu->sp,depth))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    switch (pc) {
    case 0x4653: case 0x4657: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4654: case 0x4658:
        G(R(0x201c,&v) && R(0x201d,&hi) &&
          R((uint16_t)((v|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4656: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 0x465a: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x465b: case 0x465e: case 0x466e: {
        uint16_t ret=(uint16_t)(pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=pc==0x465b ? 0x4b00 : pc==0x465e ? 0x4f48 :
            (uint16_t)(lo|((uint16_t)hi<<8)); n=7; break;
    }
    case 0x4661: case 0x4667:
        G(R(pc==0x4661 ? 0x4d79 : 0x4d7a,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x4664: case 0x466a:
        G(W(pc==0x4664 ? 0x4fdb : 0x4fdc,c.a)); c.pc+=3; n=5; break;
    case 0x466d: G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0x4671: c.pc=0x40f9; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef G
#undef W
#undef R
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

static TheronV1LoadedEntryResult loaded_stage_dispatch(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t select[]={0xad,0x09,0x30,0x53,0x08,0x1a,0x53,0x10,
        0x1a,0x53,0x20,0x1a,0x53,0x40,0x60};
    static const uint8_t code[]={0xc8,0xb1,0x1c,0x48,0x20,0x00,0x4b,0x20,
        0x48,0x4f,0xad,0x79,0x4d,0x8d,0xdb,0x4f,0xad,0x7a,0x4d,0x8d,0xdc,
        0x4f,0x68,0x82,0x20};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
      b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x80 && b->mpr[7]==0);
    uint16_t pc=cpu->pc;
    bool sel=pc>=0x4b00u && pc<=0x4b0eu;
    unsigned depth=sel ? 3u : pc==0x42fb || pc==0x42fc || pc==0x42fe ||
        pc>=0x4312u ? 0u : 1u;
    if(sel) G(dir_frame(b,cpu->sp,0,0x4301) || dir_frame(b,cpu->sp,0,0x465d));
    G(theron_v1_native_stage_root_frame(b,cpu->sp,depth));
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x42fbu+i),&v) && v==code[i]);
    for(unsigned i=0;i<sizeof select;i++) G(R((uint16_t)(0x4b00u+i),&v) && v==select[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(pc) {
    case 0x42fb: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x42fc:
        G(R(0x201c,&lo) && R(0x201d,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x42fe: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 0x42ff: G(push(b,&c,0x43) && push(b,&c,0x01)); c.pc=0x4b00; n=7; break;
    case 0x4b00: G(R(0x3009,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x4b03: case 0x4b06: case 0x4b09: case 0x4b0c:
        b->mpr[(pc-0x4b03u)/3u+3u]=c.a; c.pc+=2; n=5; break;
    case 0x4b05: case 0x4b08: case 0x4b0b:
        ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4b0e:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi) &&
          ((lo==1 && hi==0x43) || (lo==0x5d && hi==0x46)));
        c.pc=lo==1 ? 0x4302 : 0x465e; n=7; break;
    case 0x4302: G(push(b,&c,0x43) && push(b,&c,0x04)); c.pc=0x4f48; n=7; break;
    case 0x4305: case 0x430b:
        G(R(pc==0x4305 ? 0x4d79 : 0x4d7a,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x4308: case 0x430e:
        G(W(pc==0x4308 ? 0x4fdb : 0x4fdc,c.a)); c.pc+=3; n=5; break;
    case 0x4311: G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0x4312: c.x=0; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x4313:
        G(R(0x4315,&v) && (v==0x57 || v==0x56) && R(0x4314,&lo) &&
          ((v==0x57 && lo==0x29) || (v==0x56 && lo==0xaf)) &&
          push(b,&c,0x43) && push(b,&c,0x15));
        c.pc=(uint16_t)(lo|((uint16_t)v<<8)); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

static TheronV1LoadedEntryResult loaded_stage_parameters(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xc8,0xb1,0x1c,0x8d,0xc2,0x4e,
        0xc8,0xb1,0x1c,0x8d,0xd7,0x4f,0xc8,0xb1,0x1c,0x8d,0xd8,0x4f,
        0x20,0x48,0x4f,0xad,0x79,0x4d,0x85,0x0c,0xad,0x7a,0x4d,
        0x85,0x0d,0x20,0xd2,0x4b};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
      b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x80 &&
      b->mpr[7]==0 && theron_v1_native_stage_root_frame(b,cpu->sp,0));
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x42d3u+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x42d3: case 0x42d9: case 0x42df: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x42d4: case 0x42da: case 0x42e0:
        G(R(0x201c,&lo) && R(0x201d,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x42d6: case 0x42dc: case 0x42e2:
        G(W(c.pc==0x42d6 ? 0x4ec2 : c.pc==0x42dc ? 0x4fd7 : 0x4fd8,c.a));
        c.pc+=3; n=5; break;
    case 0x42e5:
        G(push(b,&c,0x42) && push(b,&c,0xe7)); c.pc=0x4f48; n=7; break;
    case 0x42e8: case 0x42ed:
        G(R(c.pc==0x42e8 ? 0x4d79 : 0x4d7a,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x42eb: case 0x42f0:
        G(W(c.pc==0x42eb ? 0x200c : 0x200d,c.a)); c.pc+=2; n=4; break;
    case 0x42f2:
        G(push(b,&c,0x42) && push(b,&c,0xf4)); c.pc=0x4bd2; n=7; break;
    case 0x42f5: {
        G(R(0x42f6,&v) && (v==0x27 || v==0x57) &&
          push(b,&c,0x42) && push(b,&c,0xf7));
        c.pc=(uint16_t)(0x5e00u|v); n=7; break;
    }
    case 0x42f8:
        G(R(0x42f8,&v) && v==0x4c && R(0x42f9,&lo) && lo==0xfd &&
          R(0x42fa,&hi) && hi==0x40);
        c.pc=0x40fd; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

static TheronV1LoadedEntryResult loaded_bank_clear(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x9c,0xd9,0x27,0x43,0x04,0x48,0x18,
        0xad,0xf5,0xff,0x69,0x02,0x53,0x04,0x9c,0xda,0x4d,0x68,0x53,0x04,0x60};
    uint8_t v,region;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
      b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[3]==0x81 &&
      b->mpr[7]==0 && R(0x6e3f,&region) && (region==0x49 || region==0x4b));
    uint16_t base=region==0x4b ? 0x74f4 : 0x74f2;
    unsigned off=(uint16_t)(cpu->pc-base);
    bool saved=off>=6u && off<=17u;
    unsigned frame=saved ? 1u : 0u;
    G(b->mpr[2]==(off>=14u && off<=18u ? 0x82 : 0x80) &&
      dir_frame(b,cpu->sp,frame,0x432a) &&
      theron_v1_native_stage_root_frame(b,cpu->sp,frame+4u));
    if (saved) {
        G(R((uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&v) && v==0x80);
    }
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(base+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(off) {
    case 0: G(W(0x27d9,0)); c.pc+=3; n=5; break;
    case 3: c.a=b->mpr[2]; c.pc+=2; n=4; break;
    case 5: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 6: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 7:
        /* $FFF5 is the verified SysCard game bank base on this path. */
        c.a=b->mpr[2]; nz(&c,c.a); c.pc+=3; n=5; break;
    case 10: adc(&c,2); c.pc+=2; n=2; break;
    case 12: G(c.a==0x82); b->mpr[2]=c.a; c.pc+=2; n=5; break;
    case 14: G(W(0x4dda,0)); c.pc+=3; n=5; break;
    case 17:
        G(R((uint16_t)(0x2100u|++c.sp),&c.a));
        nz(&c,c.a); ++c.pc; n=4; break;
    case 18: G(c.a==0x80); b->mpr[2]=c.a; c.pc+=2; n=5; break;
    case 20:
        G(dir_pop(b,&c,&v) && dir_pop(b,&c,&region));
        c.pc=(uint16_t)((v|((uint16_t)region<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

static TheronV1LoadedEntryResult loaded_stage_vblank(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xc8,0xb1,0x1c,0x9c,0x33,0x3b,0xcd,0x33,
        0x3b,0xb0,0xfb,0x4c,0xf5,0x40};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
      b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x80 &&
      b->mpr[7]==0 && theron_v1_native_stage_root_frame(b,cpu->sp,0));
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x468fu+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x468f: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4690:
        G(R(0x201c,&lo) && R(0x201d,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4692: G(W(0x3b33,0)); c.pc+=3; n=5; break;
    case 0x4695: G(R(0x3b33,&v)); compare(&c,v); c.pc+=3; n=5; break;
    case 0x4698: c.pc=(c.p&1u) ? 0x4695 : 0x469a; n=(c.p&1u) ? 4 : 2; break;
    case 0x469a: c.pc=0x40f5; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* Match each pad wrapper to its source BSR return address. */
static bool loaded_pad_far_caller(TheronV1SceneColdMappedBus *b,uint8_t sp,
    uint16_t pc,bool slot)
{
    static const struct { uint16_t base,ret; bool slot; } callers[]={
        {0x6e80,0x6e5d,false},{0x6e80,0x6e6c,false},{0x6e80,0x6e76,false},
        {0x6e88,0x6e61,false},{0x6e88,0x6e70,false},{0x6e88,0x6e7e,false},
        {0x6e90,0x6e7a,false},{0x6e80,0x6db4,true},{0x6e88,0x6db9,true}
    };
    for (unsigned i=0;i<sizeof callers/sizeof callers[0];i++)
        if (callers[i].slot==slot && pc>=callers[i].base && pc<callers[i].base+8u &&
            dir_frame(b,sp,0,callers[i].ret)) return true;
    return false;
}

static TheronV1LoadedEntryResult loaded_pad_far(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x85,0x0e,0xa9,0x0c,0x20,0xb7,0x3a,0x60,
        0x85,0x0e,0xa9,0x0e,0x20,0xb7,0x3a,0x60,
        0x85,0x0e,0xa9,0x0d,0x20,0xb7,0x3a,0x60};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
      b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x80 &&
      b->mpr[3]==0x81 && b->mpr[7]==0 &&
      ( (loaded_pad_far_caller(b,cpu->sp,cpu->pc,false) && dir_frame(b,cpu->sp,2,0x432a) &&
          theron_v1_native_stage_root_frame(b,cpu->sp,6)) ||
       (loaded_pad_far_caller(b,cpu->sp,cpu->pc,true) &&
        dir_frame(b,cpu->sp,2,0x432a) &&
        dir_frame(b,cpu->sp,6,0x42bc) &&
        dir_frame(b,cpu->sp,8,0x429c) &&
        theron_v1_native_stage_root_frame(b,cpu->sp,6))));
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x6e80u+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x6e80: case 0x6e88: case 0x6e90:
        G(W(0x200e,c.a)); c.pc+=2; n=4; break;
    case 0x6e82: case 0x6e8a: case 0x6e92:
        c.a=code[c.pc-0x6e80u+1u]; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x6e84: case 0x6e8c: case 0x6e94: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=0x3ab7; n=7; break;
    }
    case 0x6e87: case 0x6e8f: case 0x6e97:
        G(R((uint16_t)(0x2100u|++c.sp),&lo) && R((uint16_t)(0x2100u|++c.sp),&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* The pad loop and wait helper share the authenticated $81 CD RAM
 * page. Compare live bytes on every step, preserving bus validity. */
static bool loaded_pad_matches(TheronV1SceneColdMappedBus *b,uint16_t address,
    const uint8_t *expected,size_t size)
{
    unsigned offset=address&0x1fffu;
    if (!b || !b->bound || b->mpr[address>>13]!=0x81u || size>8192u-offset)
        return false;
    unsigned index=(0x81u-0x68u)*8192u+offset;
    if (b->validity) {
        for (size_t i=0;i<size;i++) {
            unsigned bit=index+(unsigned)i;
            if (!(b->validity->cd_known[bit>>3]&(1u<<(bit&7u)))) return false;
        }
    }
    return !memcmp(b->storage.cd_ram+index,expected,size);
}
/* $4328 dispatches the live indirect pointer to the regional
 * $7554/$7552 wait loop. Its saved stream pointer is data, not a return. */
static bool loaded_direct_pad_caller(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned off)
{
    return dir_frame(b,sp,off,0x432a) && dir_frame(b,sp,off+4u,0x42bc) &&
        dir_frame(b,sp,off+6u,0x429c) &&
        theron_v1_native_stage_root_frame(b,sp,off+4u);
}
static bool loaded_direct_pad_code(TheronV1SceneColdMappedBus *b,uint16_t *entry)
{
    static const uint8_t code[]={0x44,0xf5,0x20,0x63,0xe0,0xad,0x2d,0x22,0xf0,0xf6,0x60};
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,0x6e3f,&v) || (v!=0x49 && v!=0x4b))
        return false;
    *entry=(uint16_t)(0x7509u+v);
    return loaded_pad_matches(b,*entry,code,sizeof code);
}
static bool loaded_direct_pad_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned off,uint16_t ret)
{
    uint16_t entry;
    return b && b->bound && b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
        b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
        loaded_direct_pad_code(b,&entry) && ret==entry+4u &&
        dir_frame(b,sp,off,ret) && loaded_direct_pad_caller(b,sp,off+2u);
}
static TheronV1LoadedEntryResult loaded_direct_pad(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint16_t entry;
    uint8_t lo,hi;
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
        !loaded_direct_pad_code(b,&entry) || !loaded_direct_pad_caller(b,cpu->sp,0))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
#define P(v) push(b,&c,(uint8_t)(v))
    if (c.pc==entry || c.pc==entry+2u) {
        uint16_t ret=(uint16_t)(c.pc+(c.pc==entry ? 1u : 2u));
        if (!P(ret>>8) || !P(ret)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=c.pc==entry ? (uint16_t)(entry-9u) : 0xe063;
        n=c.pc==0xe063 ? 7 : 8;
    } else if (c.pc==entry+5u) {
        if (!theron_v1_scene_cold_bus_read(b,0x222d,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5;
    } else if (c.pc==entry+8u) {
        if (c.p&2u) {c.pc=entry; n=4;} else {c.pc+=2; n=2;}
    } else if (c.pc==entry+10u) {
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
            return THERON_LOADED_ENTRY_INVALID;
        c.sp+=2; c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
#undef P
    *cpu=c; *cycles=n;
    return THERON_LOADED_ENTRY_STEP;
}
static TheronV1LoadedEntryResult loaded_pad_loop(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x20,0x4b,0x75,0x20,0x63,0xe0,0xad,0x28,0x22,0xc9,0x40,0xf0,0x0a,0xc9,0x10,0xf0,0x15,0xc9,0x01,0xf0,0x20,0x80,0xe9,0xa9,0x01,0x8d,0x80,0x27,0xa9,0x02,0x44,0x22,0xa9,0x02,0x44,0x26,0x80,0xda,0xa9,0x00,0x8d,0x80,0x27,0xa9,0x02,0x44,0x13,0xa9,0x02,0x44,0x17,0x80,0xcb,0xa9,0x01,0x44,0x09,0xa9,0x00,0x44,0x15,0xa9,0x01,0x44,0x09,0x60};
    static const uint8_t wait[]={0x9c,0x33,0x3b,0xad,0x33,0x3b,0xf0,0xfb,0x60};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,vp) theron_v1_scene_cold_bus_read(b,(a),(vp))
#define W(a,vv) theron_v1_scene_cold_bus_write(b,(a),(vv))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
        b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x80 &&
        b->mpr[3]==0x81 && b->mpr[7]==0);
    G(R(0x6e3f,&v) && (v==0x49 || v==0x4b));
    uint16_t wait_pc=(uint16_t)(0x7500u|v);
    bool sub=cpu->pc>=wait_pc && cpu->pc<=wait_pc+8u;
    unsigned off=sub ? 2u : 0u;
    if (sub) {
        if (!dir_frame(b,cpu->sp,0,0x6e40)) {
            uint16_t entry;
            G(loaded_direct_pad_code(b,&entry) && entry==wait_pc+9u &&
              dir_frame(b,cpu->sp,0,(uint16_t)(entry+1u)) &&
              loaded_direct_pad_caller(b,cpu->sp,2u));
        }
    }
    G(dir_frame(b,cpu->sp,off,0x432a) &&
      theron_v1_native_stage_root_frame(b,cpu->sp,off+4u));
    /* $6E3F is the regional JSR operand already checked above. */
    G(loaded_pad_matches(b,0x6e3e,code,1) &&
      loaded_pad_matches(b,0x6e40,code+2,sizeof code-2) &&
      loaded_pad_matches(b,wait_pc,wait,sizeof wait));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x6e3e: case 0x6e41: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=c.pc==0x6e3e ? wait_pc : 0xe063; n=7; break;
    }
    case 0x7549: case 0x754b: G(W(0x3b33,0)); c.pc+=3; n=5; break;
    case 0x754c: case 0x754e: G(R(0x3b33,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x754f: case 0x7551:
        if (c.pc==wait_pc+8u) goto wait_return;
        if (c.p&2u) {c.pc=(uint16_t)(wait_pc+3u);n=4;} else {c.pc+=2;n=2;} break;
    case 0x7553: case 0x6e7f:
    wait_return:
        G(R((uint16_t)(0x2100u|++c.sp),&lo) && R((uint16_t)(0x2100u|++c.sp),&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0x6e44: G(R(0x2228,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x6e47: case 0x6e4b: case 0x6e4f:
        compare(&c,c.pc==0x6e47 ? 0x40 : c.pc==0x6e4b ? 0x10 : 1);
        c.pc+=2; n=2; break;
    case 0x6e49: case 0x6e4d: case 0x6e51:
        if (c.p&2u) {c.pc=c.pc==0x6e49 ? 0x6e55 : c.pc==0x6e4d ? 0x6e64 : 0x6e73;n=4;}
        else {c.pc+=2;n=2;} break;
    case 0x6e53: case 0x6e62: case 0x6e71: c.pc=0x6e3e; n=4; break;
    case 0x6e55: case 0x6e5a: case 0x6e5e: case 0x6e64: case 0x6e69:
    case 0x6e6d: case 0x6e73: case 0x6e77: case 0x6e7b:
        c.a=code[c.pc-0x6e3e + 1u]; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x6e57: case 0x6e66: G(W(0x2780,c.a)); c.pc+=3; n=5; break;
    case 0x6e5c: case 0x6e60: case 0x6e6b: case 0x6e6f:
    case 0x6e75: case 0x6e79: case 0x6e7d: {
        uint16_t target=c.pc==0x6e5c || c.pc==0x6e6b || c.pc==0x6e75 ? 0x6e80 :
            c.pc==0x6e79 ? 0x6e90 : 0x6e88;
        uint16_t ret=(uint16_t)(c.pc+1u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=target; n=8; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* The second record builder at $528E publishes an adjusted descriptor
 * pointer, then returns to the indexed sprite-list dispatcher. */
/* Scan the live sprite list for the matching descriptor. A match
 * continues the adjusted-record builder at $5290. */
/* Clear the selected sprite-list field through the shared pointer reader. */
/* The indexed sprite handlers clear individual bits of the live
 * record flags before advancing the record pointer. */
static TheronV1LoadedEntryResult loaded_sprite_flags(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xb2,0x48,0x29,0xfe,0x92,0x48,0x4c,0xd8,0x51,
        0xb2,0x48,0x29,0xfd,0x92,0x48,0x4c,0xd8,0x51,
        0xb2,0x48,0x29,0x7f,0x92,0x48,0x4c,0xd8,0x51,
        0xb2,0x48,0x29,0x01,0xf0,0x42};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
      b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 &&
      b->mpr[7]==0 && dir_frame(b,cpu->sp,0,0x5162) &&
      dir_frame(b,cpu->sp,3,0x49ce));
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x5322u+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x5322: case 0x532b: case 0x5334: case 0x533d:
        G(R(0x2048,&lo) && R(0x2049,&hi) &&
          R((uint16_t)(lo|((uint16_t)hi<<8)),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x5324: case 0x532d: case 0x5336: case 0x533f:
        c.a&=code[c.pc-0x5322u+1u]; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5326: case 0x532f: case 0x5338:
        G(R(0x2048,&lo) && R(0x2049,&hi) &&
          W((uint16_t)(lo|((uint16_t)hi<<8)),c.a)); c.pc+=2; n=7; break;
    case 0x5328: case 0x5331: case 0x533a: c.pc=0x51d8; n=4; break;
    case 0x5341: c.pc=(c.p&2u) ? 0x5385 : 0x5343; n=(c.p&2u) ? 4 : 2; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

static TheronV1LoadedEntryResult loaded_sprite_clear(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x20,0xff,0x55,0x62,0x92,0x42,0x4c,0xd8,0x51};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
      b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 &&
      b->mpr[7]==0 && dir_frame(b,cpu->sp,0,0x5162) &&
      dir_frame(b,cpu->sp,3,0x49ce));
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x5316u+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x5316:
        G(push(b,&c,0x53) && push(b,&c,0x18)); c.pc=0x55ff; n=7; break;
    case 0x5319: c.a=0; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x531a:
        G(R(0x2042,&lo) && R(0x2043,&hi) &&
          W((uint16_t)(lo|((uint16_t)hi<<8)),c.a)); c.pc+=2; n=7; break;
    case 0x531c: c.pc=0x51d8; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

static TheronV1LoadedEntryResult loaded_sprite_search(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa4,0x3e,0xb1,0x4a,0xaa,0xbd,0x80,0x27,
        0xc8,0xd1,0x4a,0xd0,0x03,0xc8,0x80,0x8e,0x18,0xa5,0x3e,0x69,
        0x04,0x85,0x3e,0x4c,0xbf,0x51};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
#define Z(a,v) R((uint16_t)(0x2000u|(uint8_t)(a)),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
      b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 &&
      b->mpr[7]==0 && dir_frame(b,cpu->sp,0,0x5162) &&
      dir_frame(b,cpu->sp,3,0x49ce));
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x52f2u+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x52f2: G(Z(0x3e,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x52f4: case 0x52fb:
        G(Z(0x4a,&lo) && Z(0x4b,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&v));
        if(c.pc==0x52f4) {c.a=v; nz(&c,c.a);} else compare(&c,v);
        c.pc+=2; n=7; break;
    case 0x52f6: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x52f7: G(R((uint16_t)(0x2780u+c.x),&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x52fa: case 0x52ff: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x52fd: c.pc=(c.p&2u) ? 0x52ff : 0x5302; n=(c.p&2u) ? 2 : 4; break;
    case 0x5300: c.pc=0x5290; n=4; break;
    case 0x5302: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5303: G(Z(0x3e,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5305: adc(&c,4); c.pc+=2; n=2; break;
    case 0x5307: G(W(0x203e,c.a)); c.pc+=2; n=4; break;
    case 0x5309: c.pc=0x51bf; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef Z
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

static TheronV1LoadedEntryResult loaded_sprite_adjust(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa4,0x3e,0xb1,0x4a,0x85,0x38,0xc8,0xb1,
        0x4a,0x85,0x39,0x64,0x3e,0xad,0xe3,0x4d,0x18,0x65,0x38,0x85,
        0x38,0xad,0xe4,0x4d,0x65,0x39,0x85,0x39,0xa5,0x38,0x85,0x4a,
        0xa5,0x39,0x85,0x4b,0x4c,0xbf,0x51};
    uint8_t v,lo,hi;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
#define Z(a,v) R((uint16_t)(0x2000u|(uint8_t)(a)),(v))
#define S(a,v) W((uint16_t)(0x2000u|(uint8_t)(a)),(v))
    G(b && b->bound && cpu && cycles && !(cpu->p&0x28u) &&
      b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x82 &&
      b->mpr[7]==0 && dir_frame(b,cpu->sp,0,0x5162) &&
      dir_frame(b,cpu->sp,3,0x49ce));
    for(unsigned i=0;i<sizeof code;i++) G(R((uint16_t)(0x528eu+i),&v) && v==code[i]);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x528e: G(Z(0x3e,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x5290: case 0x5295:
        G(Z(0x4a,&lo) && Z(0x4b,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x5292: case 0x5297:
        G(S(c.pc==0x5292 ? 0x38 : 0x39,c.a)); c.pc+=2; n=4; break;
    case 0x5294: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5299: G(S(0x3e,0)); c.pc+=2; n=4; break;
    case 0x529b: case 0x52a3:
        G(R(c.pc==0x529b ? 0x4de3 : 0x4de4,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x529e: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x529f: case 0x52a6:
        G(Z(c.pc==0x529f ? 0x38 : 0x39,&v)); adc(&c,v); c.pc+=2; n=4; break;
    case 0x52a1: case 0x52a8:
        G(S(c.pc==0x52a1 ? 0x38 : 0x39,c.a)); c.pc+=2; n=4; break;
    case 0x52aa: case 0x52ae:
        G(Z(c.pc==0x52aa ? 0x38 : 0x39,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x52ac: case 0x52b0:
        G(S(c.pc==0x52ac ? 0x4a : 0x4b,c.a)); c.pc+=2; n=4; break;
    case 0x52b2: c.pc=0x51bf; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n;
#undef S
#undef Z
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}

/* The selected record advances its counters before the next glyph service.
 * These are distinct from the earlier record loop despite overlapping PCs. */
static TheronV1LoadedEntryResult loaded_record_advance_selected(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t jc[]={0xce,0x97,0x4f,0xd0,0x02,0x44,0x12,
        0xad,0x95,0x4f,0x85,0x04,0xee,0x8c,0x4f,0xee,0x8c,0x4f,
        0xad,0x93,0x4f,0x8d,0x8b,0x4f,0x60};
    static const uint8_t uc[]={0xce,0x97,0x4f,0xd0,0x02,0x44,0x0f,
        0xad,0x95,0x4f,0x85,0x04,0xee,0x8c,0x4f,
        0xad,0x93,0x4f,0x8d,0x8b,0x4f,0x60};
    uint16_t base=jp ? 0x5111 : 0x50df;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68 ||
        !dir_frame(b,cpu->sp,0,jp ? 0x50b0 : 0x5090) ||
        !loaded_cd_code_matches(b,base,jp ? jc : uc,jp ? sizeof jc : sizeof uc))
        return THERON_LOADED_ENTRY_INVALID;
    /* The exhausted-count retry and the earlier selected-record call
     * share this helper, but retain different outer return words. */
    bool retry=dir_frame(b,cpu->sp,2,jp ? 0x5075 : 0x5068);
    if (retry) {
        if (!loaded_loop_record_parent(b,cpu->sp,4,jp))
            return THERON_LOADED_ENTRY_INVALID;
    } else if (!dir_frame(b,cpu->sp,2,jp ? 0x5032 : 0x502b) ||
        !dir_frame(b,cpu->sp,4,jp ? 0x58d4 : 0x585a) ||
        !dir_frame(b,cpu->sp,8,jp ? 0x575a : 0x56e0) ||
        !loaded_loop_outer(b,cpu->sp,12,jp ? 0x5729 : 0x56af))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    unsigned n;
#define READ(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define WRITE(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
#define CHECK(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    unsigned off=(uint16_t)(c.pc-base);
    if (off==0u || off==12u || (jp && off==15u)) {
        uint16_t addr=off==0u ? 0x4f97 : 0x4f8c;
        CHECK(READ(addr,&v)); v=(uint8_t)(v+(off==0u ? -1 : 1));
        CHECK(WRITE(addr,v)); nz(&c,v); c.pc+=3; n=6;
    } else if (off==3u) {
        bool taken=!(c.p&2u);
        c.pc=(uint16_t)(c.pc+2u+(taken ? 2u : 0u)); n=taken ? 4 : 2;
    } else if (off==5u) {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=jp ? 0x512a : 0x50f5; n=8;
    } else if (off==7u || off==(jp ? 18u : 15u)) {
        CHECK(READ(off==7u ? 0x4f95 : 0x4f93,&c.a));
        nz(&c,c.a); c.pc+=3; n=5;
    } else if (off==10u) {
        CHECK(WRITE(0x2004,c.a)); c.pc+=2; n=4;
    } else if (off==(jp ? 21u : 18u)) {
        CHECK(WRITE(0x4f8b,c.a)); c.pc+=3; n=5;
    } else if (off==(jp ? 24u : 21u)) {
        CHECK(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
#undef CHECK
#undef WRITE
#undef READ
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Run the two indexed calls in the exhausted-count record service.
 * The following BSR remains a separate source boundary. */
static TheronV1LoadedEntryResult loaded_record_selected_nested(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x512a : 0x50f5, pair=jp ? 0x553f : 0x54c5;
    uint16_t indexed=jp ? 0x5529 : 0x54af;
    const uint8_t jc[]={0x20,0x3f,0x55,0x20,0x29,0x55,0x44,0x0f,0xad,
        0x96,0x4f,0x8d,0x97,0x4f,0xad,0x94,0x4f,0x3a,0x3a,0x8d,0x8c,0x4f,0x60};
    const uint8_t uc[]={0x20,0xc5,0x54,0x20,0xaf,0x54,0x44,0x0e,0xad,
        0x96,0x4f,0x8d,0x97,0x4f,0xad,0x94,0x4f,0x3a,0x8d,0x8c,0x4f,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68 || !dir_frame(b,cpu->sp,0,jp ? 0x5117 : 0x50e5) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x50b0 : 0x5090) ||
        !dir_frame(b,cpu->sp,4,jp ? 0x5075 : 0x5068) ||
        !loaded_loop_record_parent(b,cpu->sp,6,jp) ||
        !loaded_cd_code_matches(b,base,jp ? jc : uc,jp ? sizeof jc : sizeof uc))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base),n;
    uint8_t lo,hi;
    switch (off) {
    case 0: case 3: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=off==0 ? pair : indexed; n=7; break;
    }
    case 8: case 14:
        if (!theron_v1_scene_cold_bus_read(b,off==8 ? 0x4f96 : 0x4f94,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 11:
        if (!theron_v1_scene_cold_bus_write(b,0x4f97,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 17: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 18:
        if (jp) { --c.a; nz(&c,c.a); ++c.pc; n=2; break; }
        /* fall through */
    case 19:
        if (off!=(jp ? 19u : 18u) ||
            !theron_v1_scene_cold_bus_write(b,0x4f8c,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 21: case 22:
        if (off!=(jp ? 22u : 21u) || !dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* The selected-record tail calls a second, self-modifying index update.
 * Its return words differ from the ordinary list path. */
static TheronV1LoadedEntryResult loaded_record_selected_index_tail(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t entry=jp ? 0x5130 : 0x50fb, wrap=jp ? 0x5141 : 0x510b;
    uint16_t pair=jp ? 0x51c0 : 0x518a, toggle=jp ? 0x51a8 : 0x5172;
    uint16_t field=jp ? 0x5ca2 : 0x5c20, mode=jp ? 0x5ca4 : 0x5c22;
    static const uint8_t jp_pair[]={0xad,0x8b,0x4f,0x3a,0x8d,0xa2,0x5c,
        0xad,0x8c,0x4f,0x8d,0xa3,0x5c,0x60};
    static const uint8_t us_pair[]={0xad,0x8b,0x4f,0x3a,0x8d,0x20,0x5c,
        0xad,0x8c,0x4f,0x8d,0x21,0x5c,0x60};
    static const uint8_t jp_wrap[]={0x44,0x7d,0xad,0x8d,0x4f,0x48,0xad,0x8e,0x4f,0x48,0x44,0x5b};
    static const uint8_t us_wrap[]={0x44,0x7d,0xad,0x8d,0x4f,0x48,0xad,0x8e,0x4f,0x48,0x44,0x5b};
    uint8_t toggle_code[]={0xa9,1,0x8d,0,0x5c,0xa9,2,0x8d,0,0x5c,0x60};
    toggle_code[3]=(uint8_t)mode; toggle_code[8]=(uint8_t)(mode+1u);
    if (!jp) toggle_code[6]=1;
    const uint8_t jp_entry[]={0x44,0x0f,0xad,0x96,0x4f,0x8d,0x97,0x4f,
        0xad,0x94,0x4f,0x3a,0x3a,0x8d,0x8c,0x4f,0x60};
    const uint8_t us_entry[]={0x44,0x0e,0xad,0x96,0x4f,0x8d,0x97,0x4f,
        0xad,0x94,0x4f,0x3a,0x8d,0x8c,0x4f,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68 ||
        !loaded_cd_code_matches(b,entry,jp ? jp_entry : us_entry,jp ? sizeof jp_entry : sizeof us_entry) ||
        !loaded_cd_code_matches(b,wrap,jp ? jp_wrap : us_wrap,sizeof jp_wrap) ||
        !loaded_cd_code_matches(b,pair,jp ? jp_pair : us_pair,sizeof jp_pair) ||
        !loaded_cd_code_matches(b,toggle,toggle_code,sizeof toggle_code))
        return THERON_LOADED_ENTRY_INVALID;
    uint16_t pc=cpu->pc;
    unsigned depth, saved;
    if (pc==entry) { depth=0; saved=0; }
    else if (pc>=wrap && pc<=wrap+10u) {
        saved=pc==wrap || pc==wrap+2u || pc==wrap+5u ? 0u :
              pc==wrap+6u || pc==wrap+9u ? 1u : 2u;
        depth=saved+2u;
        if (!dir_frame(b,cpu->sp,saved,jp ? 0x5131 : 0x50fc))
            return THERON_LOADED_ENTRY_INVALID;
    } else if (pc>=pair && pc<=pair+13u) {
        depth=4; saved=0;
        if (!dir_frame(b,cpu->sp,0,(uint16_t)(wrap+1u)) ||
            !dir_frame(b,cpu->sp,2,jp ? 0x5131 : 0x50fc))
            return THERON_LOADED_ENTRY_INVALID;
    } else if (pc>=toggle && pc<=toggle+10u) {
        depth=6; saved=2;
        if (!dir_frame(b,cpu->sp,0,(uint16_t)(wrap+11u)) ||
            !dir_frame(b,cpu->sp,4,jp ? 0x5131 : 0x50fc))
            return THERON_LOADED_ENTRY_INVALID;
    } else return THERON_LOADED_ENTRY_INVALID;
    if (!dir_frame(b,cpu->sp,depth,jp ? 0x5117 : 0x50e5) ||
        !dir_frame(b,cpu->sp,depth+2u,jp ? 0x50b0 : 0x5090) ||
        !dir_frame(b,cpu->sp,depth+4u,jp ? 0x5075 : 0x5068) ||
        !loaded_loop_record_parent(b,cpu->sp,depth+6u,jp))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    if (pc==entry || pc==wrap || pc==wrap+10u) {
        uint16_t target=pc==entry ? wrap : pc==wrap ? pair : toggle;
        uint16_t ret=(uint16_t)(pc+1u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=target; n=8;
    } else if (pc==wrap+2u || pc==wrap+6u) {
        G(R(pc==wrap+2u ? 0x4f8d : 0x4f8e,&c.a)); nz(&c,c.a); c.pc+=3; n=5;
    } else if (pc==wrap+5u || pc==wrap+9u) {
        G(push(b,&c,c.a)); ++c.pc; n=3;
    } else if (pc==pair || pc==pair+7u) {
        G(R(pc==pair ? 0x4f8b : 0x4f8c,&c.a)); nz(&c,c.a); c.pc+=3; n=5;
    } else if (pc==pair+3u) {
        --c.a; nz(&c,c.a); ++c.pc; n=2;
    } else if (pc==pair+4u || pc==pair+10u) {
        G(W((uint16_t)(field+(pc==pair+10u ? 1u : 0u)),c.a)); c.pc+=3; n=5;
    } else if (pc==toggle || pc==toggle+5u) {
        c.a=pc==toggle || !jp ? 1 : 2; nz(&c,c.a); c.pc+=2; n=2;
    } else if (pc==toggle+2u || pc==toggle+7u) {
        G(W((uint16_t)(mode+(pc==toggle+2u ? 0u : 1u)),c.a)); c.pc+=3; n=5;
    } else if (pc==pair+13u || pc==toggle+10u) {
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* Resume the selected-record caller after its counter update. */
static TheronV1LoadedEntryResult loaded_record_selected_return(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    const uint8_t jc[]={0x20,0x11,0x51,0x44,0xd8,0x18,0x60};
    const uint8_t uc[]={0x20,0xdf,0x50,0x44,0xeb,0x18,0x60};
    uint16_t call=jp ? 0x50ae : 0x508e;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[3]!=0x68 ||
        !dir_frame(b,cpu->sp,0,jp ? 0x5032 : 0x502b) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x58d4 : 0x585a) ||
        !dir_frame(b,cpu->sp,6,jp ? 0x575a : 0x56e0) ||
        !loaded_loop_outer(b,cpu->sp,10,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,call,jp ? jc : uc,sizeof jc))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-call),n;
    if (off==3u) {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=jp ? 0x508b : 0x507e; n=8;
    } else if (off==5u) { c.p&=(uint8_t)~1u; ++c.pc; n=2; }
    else if (off==6u) {
        uint8_t lo,hi;
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Form the next list entry after the selected item has restored its pointer. */
static TheronV1LoadedEntryResult loaded_loop_next_list(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xc2,0xb1,0x0c,0x85,0x08,0xc8,0xb1,0x0c,
        0x85,0x09,0x18,0xa5,0x0c,0x69,0x02,0x85,0x0c,0x90,0x02,0xe6,
        0x0d,0xa5,0x08,0x48,0xa5,0x09,0x48,0x44,0x3b};
    uint16_t base=jp ? 0x5761 : 0x56e7;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned depth=off==0x1bu ? 2u : off>=0x18u ? 1u : 0u;
    G(loaded_loop_outer(b,cpu->sp,depth,jp ? 0x5729 : 0x56af));
    G(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    uint8_t lo,hi,v;
    unsigned n;
    switch(off) {
    case 0: c.y=0; ++c.pc; n=2; break;
    case 1: case 6:
        G(R(0x200c,&lo) && R(0x200d,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 3: case 8: case 15:
        G(W(off==3 ? 0x2008 : off==8 ? 0x2009 : 0x200c,c.a));
        c.pc+=2; n=4; break;
    case 5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 10: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 11: case 21: case 24:
        G(R(off==11 ? 0x200c : off==21 ? 0x2008 : 0x2009,&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 13: adc(&c,2); c.pc+=2; n=2; break;
    case 17:
        c.pc+=(c.p&1u) ? 2u : 4u; n=(c.p&1u) ? 4 : 2; break;
    case 19:
        G(R(0x200d,&v)); ++v; G(W(0x200d,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 23: case 26: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 27: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+29u+0x3bu); n=8; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Test the live list word and, when nonzero, copy the next adjusted word. */
static TheronV1LoadedEntryResult loaded_loop_list_word(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,bool nested)
{
    static const uint8_t test[]={0xc2,0xb2,0x0c,0xc8,0x11,0x0c,0xd0,0x01,0x60,0x44,0x17,0x60};
    static const uint8_t copy[]={0xc2,0x18,0xb1,0x0c,0x6d,0xd9,0x4f,0x85,0x0a,
        0xc8,0xb1,0x0c,0x6d,0xda,0x4f,0x85,0x0b,0x18,0xa5,0x0c,0x69,
        0x02,0x85,0x0c,0x90,0x02,0xe6,0x0d,0x60};
    uint16_t base=jp ? 0x57b9 : 0x573f, cb=(uint16_t)(base+34u);
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    unsigned depth=nested ? 2u : 0u;
    bool list=dir_frame(b,cpu->sp,depth,jp ? 0x577d : 0x5703) &&
        loaded_loop_outer(b,cpu->sp,depth+4u,jp ? 0x5729 : 0x56af);
    bool prefix=dir_frame(b,cpu->sp,depth,jp ? 0x574d : 0x56d3) &&
        loaded_loop_outer(b,cpu->sp,depth+2u,jp ? 0x5729 : 0x56af);
    bool resumed=dir_frame(b,cpu->sp,depth,jp ? 0x5795 : 0x571b) &&
        loaded_loop_outer(b,cpu->sp,depth+5u,jp ? 0x5729 : 0x56af);
    G(list || prefix || resumed);
    if (nested) G(dir_frame(b,cpu->sp,0,(uint16_t)(base+10u)));
    G(loaded_cd_code_matches(b,base,test,sizeof test) &&
      loaded_cd_code_matches(b,cb,copy,sizeof copy));
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-(nested ? cb : base)),n;
    uint8_t lo,hi,v;
    if (!nested) switch (off) {
    case 0: c.y=0; ++c.pc; n=2; break;
    case 1:
        G(R(0x200c,&lo) && R(0x200d,&hi) && R((uint16_t)(lo|((uint16_t)hi<<8)),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 3: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 4:
        G(R(0x200c,&lo) && R(0x200d,&hi) && R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&v));
        c.a|=v; nz(&c,c.a); c.pc+=2; n=7; break;
    case 6: c.pc+=(c.p&2u) ? 2u : 3u; n=(c.p&2u) ? 2 : 4; break;
    case 9: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); c.pc=cb; n=8; break;
    }
    case 8: case 11:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    } else switch (off) {
    case 0: c.y=0; ++c.pc; n=2; break;
    case 1: case 17: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 2: case 10:
        G(R(0x200c,&lo) && R(0x200d,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 4: case 12:
        G(R(off==4 ? 0x4fd9 : 0x4fda,&v)); adc(&c,v); c.pc+=3; n=5; break;
    case 7: case 15: case 22:
        G(W(off==7 ? 0x200a : off==15 ? 0x200b : 0x200c,c.a)); c.pc+=2; n=4; break;
    case 9: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 18: G(R(0x200c,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 20: adc(&c,2); c.pc+=2; n=2; break;
    case 24: c.pc+=(c.p&1u) ? 2u : 4u; n=(c.p&1u) ? 2 : 4; break;
    case 26: G(R(0x200d,&v)); ++v; G(W(0x200d,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 28:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Preserve the current list pointer across the next source word service. */
static TheronV1LoadedEntryResult loaded_loop_list_save(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xf0,0x13,0xa5,0x0c,0x48,0xa5,0x0d,0x48,0x44,0x1e};
    uint16_t base=jp ? 0x577e : 0x5704;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned saved=off>=8u ? 4u : off>=5u ? 3u : 2u;
    G(loaded_loop_outer(b,cpu->sp,saved,jp ? 0x5729 : 0x56af) &&
      loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(off) {
    case 0: c.pc+=(c.p&2u) ? 0x15u : 2u; n=(c.p&2u) ? 4 : 2; break;
    case 2: case 5:
        G(R(off==2 ? 0x200c : 0x200d,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 4: case 7: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 8: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+10u+0x1eu); n=8; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Exchange the two live word pointers using the source SAX operations. */
static TheronV1LoadedEntryResult loaded_loop_list_swap(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xa5,0x0a,0xa6,0x0c,0x22,0x85,0x0a,0x86,0x0c,
        0xa5,0x0b,0xa6,0x0d,0x22,0x85,0x0b,0x86,0x0d,0x60};
    uint16_t base=jp ? 0x57a6 : 0x572c;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !((dir_frame(b,cpu->sp,0,jp ? 0x5787 : 0x570d) &&
           loaded_loop_outer(b,cpu->sp,6,jp ? 0x5729 : 0x56af)) ||
          (dir_frame(b,cpu->sp,0,jp ? 0x5799 : 0x571f) &&
           loaded_loop_outer(b,cpu->sp,5,jp ? 0x5729 : 0x56af))) ||
        !loaded_cd_code_matches(b,base,code,sizeof code))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base),n;
    uint8_t v,lo,hi;
    switch(off) {
    case 0: case 9:
        G(R(off==0 ? 0x200a : 0x200b,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: case 11:
        G(R(off==2 ? 0x200c : 0x200d,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
    case 4: case 13:
        v=c.a; c.a=c.x; c.x=v; ++c.pc; n=3; break;
    case 5: case 14:
        G(W(off==5 ? 0x200a : 0x200b,c.a)); c.pc+=2; n=4; break;
    case 7: case 16:
        G(W(off==7 ? 0x200c : 0x200d,c.x)); c.pc+=2; n=4; break;
    case 18:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Authenticated Track 02 source. US listing
 * docs/source-lock/theron-disassembly/theron-us-stage2-huc6280.asm
 * lines 3496-3528, 3777-3805 and 4280-4330. JP bank $80 starts at
 * ISO offset $1F3800, as does US. CPU offsets use the low 13 bits.
 * Save the working fields before the next record service. */
static TheronV1LoadedEntryResult loaded_loop_list_service_enter(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xa5,0x08,0x48,0xa5,0x09,0x48,0x20,0,0};
    uint16_t base=jp ? 0x599e : 0x591c, caller=jp ? 0x5788 : 0x570e;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    if (cpu->pc==caller) {
        uint8_t v;
        G(loaded_loop_outer(b,cpu->sp,4,jp ? 0x5729 : 0x56af) &&
          R(caller,&v) && v==0x20 &&
          R((uint16_t)(caller+1u),&v) && v==(uint8_t)base &&
          R((uint16_t)(caller+2u),&v) && v==(uint8_t)(base>>8));
        TheronV1ColdCpu c=*cpu;
        uint16_t ret=(uint16_t)(caller+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=base; *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
    }
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned saved=off<=2u ? 0u : off<=5u ? 1u : 2u;
    G(dir_frame(b,cpu->sp,saved,(uint16_t)(caller+2u)) &&
      loaded_loop_outer(b,cpu->sp,saved+6u,jp ? 0x5729 : 0x56af));
    uint8_t v;
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t e=j==7 ? (jp ? 0x32 : 0xb0) : j==8 ? (jp ? 0x5d : 0x5c) : code[j];
        G(R((uint16_t)(base+j),&v) && v==e);
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(off) {
    case 0: case 3: G(R(off==0 ? 0x2008 : 0x2009,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: case 5: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 6: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=jp ? 0x5d32 : 0x5cb0; n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Save registers while the source waits for the live pad result to clear. */
static TheronV1LoadedEntryResult loaded_loop_list_wait(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0x48,0xda,0x5a,0x20,0x63,0xe0,0xad,0x28,0x22,
        0xd0,0xf8,0x7a,0xfa,0x68,0x60};
    uint16_t base=jp ? 0x5d32 : 0x5cb0;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned saved=off==0u || off==14u ? 0u : off==1u || off==13u ? 1u :
        off==2u || off==12u ? 2u : 3u;
    G(((dir_frame(b,cpu->sp,saved,jp ? 0x59a6 : 0x5924) &&
        dir_frame(b,cpu->sp,saved+4u,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,cpu->sp,saved+10u,jp ? 0x5729 : 0x56af)) ||
       loaded_loop_term_wait_frame(b,cpu->sp,saved,jp)) &&
      loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    switch(off) {
    case 0: case 1: case 2:
        G(push(b,&c,off==0 ? c.a : off==1 ? c.x : c.y)); ++c.pc; n=3; break;
    case 3: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); c.pc=0xe063; n=7; break;
    }
    case 6: G(theron_v1_scene_cold_bus_read(b,0x2228,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 9: c.pc+=(c.p&2u) ? 2u : (unsigned)-6; n=(c.p&2u) ? 2 : 4; break;
    case 11: case 12: case 13:
        G(dir_pop(b,&c,&v));
        if (off==11) c.y=v; else if (off==12) c.x=v; else c.a=v;
        nz(&c,v); ++c.pc; n=4; break;
    case 14:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Copy the next live list word and advance its pointer. */
static TheronV1LoadedEntryResult loaded_loop_list_copy(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xc2,0xb1,0x0c,0x85,0x0a,0xc8,0xb1,0x0c,
        0x85,0x0b,0x18,0xa5,0x0c,0x69,0x02,0x85,0x0c,0x90,0x02,0xe6,0x0d,0x60};
    uint16_t base=jp ? 0x57c5 : 0x574b, call=jp ? 0x59a7 : 0x5925;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    bool calling=cpu->pc==call;
    unsigned depth=calling ? 0u : 2u;
    if (!calling) G(dir_frame(b,cpu->sp,0,(uint16_t)(call+2u)));
    G(dir_frame(b,cpu->sp,depth+2u,jp ? 0x578a : 0x5710) &&
      loaded_loop_outer(b,cpu->sp,depth+8u,jp ? 0x5729 : 0x56af) &&
      loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    if (calling) {
        G(R(call,&v) && v==0x20 && R((uint16_t)(call+1u),&v) && v==(uint8_t)base &&
          R((uint16_t)(call+2u),&v) && v==(uint8_t)(base>>8));
        uint16_t ret=(uint16_t)(call+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); c.pc=base; n=7;
    } else switch((uint16_t)(c.pc-base)) {
    case 0: c.y=0; ++c.pc; n=2; break;
    case 1: case 6:
        G(R(0x200c,&lo) && R(0x200d,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 3: case 8: case 15:
        G(W((uint16_t)(0x2000u|code[(uint16_t)(c.pc-base)+1u]),c.a));
        c.pc+=2; n=4; break;
    case 5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 10: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 11: G(R(0x200c,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 13: adc(&c,2); c.pc+=2; n=2; break;
    case 17: c.pc+=(c.p&1u) ? 2u : 4u; n=(c.p&1u) ? 2 : 4; break;
    case 19: G(R(0x200d,&v)); ++v; G(W(0x200d,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 21:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Form the next record addresses and restore the saved list pointer. */
static TheronV1LoadedEntryResult loaded_loop_list_addresses(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xa5,0x0c,0x85,0x18,0xa5,0x0d,0x85,0x19,0x18,
        0xa5,0x0c,0x65,0x0a,0x85,0x0c,0xa5,0x0d,0x65,0x0b,0x85,0x0d,0x38,
        0xa5,0x0c,0xe9,0x02,0x85,0x1a,0xa5,0x0d,0xe9,0x00,0x85,0x1b,
        0x68,0x85,0x0d,0x68,0x85,0x0c,0x20,0,0};
    uint16_t base=jp ? 0x59aa : 0x5928, target=jp ? 0x5d7a : 0x5cf8;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned saved=off<=34u ? 2u : off<=37u ? 1u : 0u;
    G(dir_frame(b,cpu->sp,saved,jp ? 0x578a : 0x5710) &&
      loaded_loop_outer(b,cpu->sp,saved+6u,jp ? 0x5729 : 0x56af));
    uint8_t v;
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t e=j==41u ? (uint8_t)target : j==42u ? (uint8_t)(target>>8) : code[j];
        G(R((uint16_t)(base+j),&v) && v==e);
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(off) {
    case 0: case 4: case 9: case 15: case 22: case 28:
        G(R((uint16_t)(0x2000u|code[off+1u]),&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: case 6: case 13: case 19: case 26: case 32: case 35: case 38:
        G(W((uint16_t)(0x2000u|code[off+1u]),c.a)); c.pc+=2; n=4; break;
    case 8: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 11: case 17:
        G(R(off==11 ? 0x200a : 0x200b,&v)); adc(&c,v); c.pc+=2; n=4; break;
    case 21: c.p|=1u; ++c.pc; n=2; break;
    case 24: case 30: adc(&c,(uint8_t)~code[off+1u]); c.pc+=2; n=2; break;
    case 34: case 37: G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 40: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); c.pc=target; n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Stream the source words to the VDC with the live index and count. */
static TheronV1LoadedEntryResult loaded_loop_resumed_stream(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xb1,0x04,0xc8,0x8d,0x02,0x00,0xb1,0x04,0xc8,
        0x8d,0x03,0x00,0xca,0xd0,0xf1,0x60};
    uint16_t base=jp ? 0x53d8 : 0x535e;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x5505 : 0x548b) ||
        !dir_frame(b,cpu->sp,3,jp ? 0x54f5 : 0x547b) ||
        !dir_frame(b,cpu->sp,7,jp ? 0x5567 : 0x54ed) ||
        !dir_frame(b,cpu->sp,9,jp ? 0x590d : 0x5893) ||
        !dir_frame(b,cpu->sp,13,jp ? 0x579c : 0x5722) ||
        !loaded_loop_outer(b,cpu->sp,18,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch((uint16_t)(c.pc-base)) {
    case 0: case 6:
        G(R(0x2004,&lo) && R(0x2005,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 2: case 8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 3: case 9: G(W(c.pc==base+3u ? 2 : 3,c.a)); c.pc+=3; n=6; break;
    case 12: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 13: c.pc+=(c.p&2u) ? 2u : (unsigned)-13; n=(c.p&2u) ? 2 : 4; break;
    case 15: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Write the live source word through the VDC ports. */
static TheronV1LoadedEntryResult loaded_loop_resumed_vdc(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0x03,0x00,0xa5,0x0e,0x8d,0x02,0x00,0xa5,0x0f,
        0x8d,0x03,0x00,0x03,0x02,0x60};
    uint16_t base=jp ? 0x551a : 0x54a0;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x5502 : 0x5488) ||
        !dir_frame(b,cpu->sp,3,jp ? 0x54f5 : 0x547b) ||
        !dir_frame(b,cpu->sp,7,jp ? 0x5567 : 0x54ed) ||
        !dir_frame(b,cpu->sp,9,jp ? 0x590d : 0x5893) ||
        !dir_frame(b,cpu->sp,13,jp ? 0x579c : 0x5722) ||
        !loaded_loop_outer(b,cpu->sp,18,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch((uint16_t)(c.pc-base)) {
    case 0: case 12: G(W(0,code[(uint16_t)(c.pc-base)+1u])); c.pc+=2; n=4; break;
    case 2: case 7: G(R(c.pc==base+2u ? 0x200e : 0x200f,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 4: case 9: G(W(c.pc==base+4u ? 2 : 3,c.a)); c.pc+=3; n=6; break;
    case 14: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Advance the live source address by the source row stride. */
static TheronV1LoadedEntryResult loaded_loop_resumed_scale(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0x18,0xa5,0x0e,0x69,0x40,0x85,0x0e,0x90,0x02,0xe6,0x0f,0x60};
    uint16_t base=jp ? 0x5251 : 0x5213;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x5518 : 0x549e) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x550a : 0x5490) ||
        !dir_frame(b,cpu->sp,4,jp ? 0x54f5 : 0x547b) ||
        !dir_frame(b,cpu->sp,8,jp ? 0x5567 : 0x54ed) ||
        !dir_frame(b,cpu->sp,10,jp ? 0x590d : 0x5893) ||
        !dir_frame(b,cpu->sp,14,jp ? 0x579c : 0x5722) ||
        !loaded_loop_outer(b,cpu->sp,19,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    switch((uint16_t)(c.pc-base)) {
    case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 1: G(R(0x200e,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 3: adc(&c,0x40); c.pc+=2; n=2; break;
    case 5: G(W(0x200e,c.a)); c.pc+=2; n=4; break;
    case 7: c.pc+=(c.p&1u) ? 2u : 4u; n=(c.p&1u) ? 2 : 4; break;
    case 9: G(R(0x200f,&v)); ++v; G(W(0x200f,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 11: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Advance the source word and enter the next source service. */
static TheronV1LoadedEntryResult loaded_loop_resumed_word_advance(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0x0a,0x18,0x65,0x04,0x85,0x04,0x90,0x02,
        0xe6,0x05,0x20,0,0,0x60};
    uint16_t base=jp ? 0x550c : 0x5492, target=jp ? 0x5251 : 0x5213;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x550a : 0x5490) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x54f5 : 0x547b) ||
        !dir_frame(b,cpu->sp,6,jp ? 0x5567 : 0x54ed) ||
        !dir_frame(b,cpu->sp,8,jp ? 0x590d : 0x5893) ||
        !dir_frame(b,cpu->sp,12,jp ? 0x579c : 0x5722) ||
        !loaded_loop_outer(b,cpu->sp,17,jp ? 0x5729 : 0x56af))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t expected[sizeof code];
    for(unsigned i=0;i<sizeof code;i++) expected[i]=code[i];
    expected[11]=(uint8_t)target; expected[12]=(uint8_t)(target>>8);
    if (!loaded_cd_code_matches(b,base,expected,sizeof expected)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    switch((uint16_t)(c.pc-base)) {
    case 0: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 1: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 2: G(R(0x2004,&v)); adc(&c,v); c.pc+=2; n=4; break;
    case 4: G(W(0x2004,c.a)); c.pc+=2; n=4; break;
    case 6: c.pc+=(c.p&1u) ? 2u : 4u; n=(c.p&1u) ? 2 : 4; break;
    case 8: G(R(0x2005,&v)); ++v; G(W(0x2005,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 10: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); c.pc=target; n=7; break;
    }
    case 13: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Run the source delay service with the loop registers on the stack. */
static TheronV1LoadedEntryResult loaded_loop_resumed_delay(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x54fc : 0x5482;
    uint16_t first=jp ? 0x551a : 0x54a0, second=jp ? 0x53d8 : 0x535e;
    uint8_t code[]={0xda,0xc2,0xc6,0x5a,0x20,(uint8_t)first,(uint8_t)(first>>8),
        0x20,(uint8_t)second,(uint8_t)(second>>8),0x64,0x5a,0x68,0x44,0x01,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    unsigned off=(uint16_t)(cpu->pc-base), saved=off==0 ? 0u : off<=12u ? 1u : 0u;
    G(dir_frame(b,cpu->sp,saved,jp ? 0x54f5 : 0x547b) &&
      dir_frame(b,cpu->sp,saved+4u,jp ? 0x5567 : 0x54ed) &&
      dir_frame(b,cpu->sp,saved+6u,jp ? 0x590d : 0x5893) &&
      dir_frame(b,cpu->sp,saved+10u,jp ? 0x579c : 0x5722) &&
      loaded_loop_outer(b,cpu->sp,saved+15u,jp ? 0x5729 : 0x56af));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    switch(off) {
    case 0: G(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 1: c.y=0; ++c.pc; n=2; break; /* CLY preserves flags. */
    case 2: G(R(0x205a,&v)); --v; G(W(0x205a,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 4: case 7: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=off==4u ? first : second; n=7; break;
    }
    case 10: G(W(0x205a,0)); c.pc+=2; n=4; break;
    case 12: G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 13: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+16u); n=8; break;
    }
    case 15: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Save the live loop registers and call the source item callback. */
static TheronV1LoadedEntryResult loaded_loop_resumed_callback(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x54ef : 0x5475;
    static const uint8_t code[]={0x5a,0xda,0x20,0x7a,0x4f,0x44,0x06,0xfa,0x7a,0x88,0xd0,0xf4,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
    unsigned off=(uint16_t)(cpu->pc-base),saved=off==0 || off>=9u ? 0u : off==1 || off==8u ? 1u : 2u;
    if (!dir_frame(b,cpu->sp,saved,jp ? 0x5567 : 0x54ed) ||
        !dir_frame(b,cpu->sp,saved+2u,jp ? 0x590d : 0x5893) ||
        !dir_frame(b,cpu->sp,saved+6u,jp ? 0x579c : 0x5722) ||
        !loaded_loop_outer(b,cpu->sp,saved+11u,jp ? 0x5729 : 0x56af))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (off==0 || off==1) {
        if (!push(b,&c,off==0 ? c.y : c.x)) return THERON_LOADED_ENTRY_INVALID;
        ++c.pc; n=3;
    } else if (off==2) {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x4f7a; n=7;
    } else if (off==5) {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)(base+13u); n=8;
    } else if (off==7 || off==8) {
        if (!dir_pop(b,&c,off==7 ? &c.x : &c.y)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,off==7 ? c.x : c.y); ++c.pc; n=4;
    } else if (off==9) {
        --c.y; nz(&c,c.y); ++c.pc; n=2;
    } else if (off==10) {
        c.pc+=(c.p&2u) ? 2u : (unsigned)-10; n=(c.p&2u) ? 2 : 4;
    } else if (off==12) {
        uint8_t lo,hi;
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Resolve the live item index through the source table. */
static TheronV1LoadedEntryResult loaded_loop_resumed_index(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xce,0xb8,0x4f,0xad,0xb8,0x4f,0x0a,0xaa,
        0xbd,0xb9,0x4f,0x85,0x04,0xe8,0xbd,0xb9,0x4f,0x85,0x05,
        0xa5,0x04,0xd0,0x05,0xa5,0x05,0xd0,0x01,0x60,
        0xa5,0x04,0x8d,0xd5,0x4f,0xa5,0x05,0x8d,0xd6,0x4f,0xa0,0x04,
        0xb1,0x04,0x85,0x0e,0xc8,0xb1,0x04,0x85,0x0f,0xa0,0x02,
        0xb1,0x04,0xaa,0xc8,0xb1,0x04,0xa8,0x44,0xb8};
    uint16_t base=jp ? 0x54b3 : 0x5439;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x5567 : 0x54ed) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x590d : 0x5893) ||
        !dir_frame(b,cpu->sp,6,jp ? 0x579c : 0x5722) ||
        !loaded_loop_outer(b,cpu->sp,11,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    switch((uint16_t)(c.pc-base)) {
    case 0: G(R(0x4fb8,&v)); --v; G(W(0x4fb8,v)); nz(&c,v); c.pc+=3; n=7; break;
    case 3: G(R(0x4fb8,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 6: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 7: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 8: case 14:
        G(R((uint16_t)(0x4fb9u+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 11: case 17:
        G(W(c.pc==base+11u ? 0x2004 : 0x2005,c.a)); c.pc+=2; n=4; break;
    case 13: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 19: case 23:
        G(R(c.pc==base+19u ? 0x2004 : 0x2005,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 21: case 25:
        c.pc+=(c.p&2u) ? 2u : ((uint16_t)(c.pc-base)==21u ? 7u : 3u);
        n=(c.p&2u) ? 2 : 4;
        break;
    case 28: case 33:
        G(R(c.pc==base+28u ? 0x2004 : 0x2005,&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 30: case 35:
        G(W(c.pc==base+30u ? 0x4fd5 : 0x4fd6,c.a)); c.pc+=3; n=5; break;
    case 38: case 49: c.y=c.pc==base+38u ? 4 : 2; nz(&c,c.y); c.pc+=2; n=2; break;
    case 40: case 45: case 51: case 55:
        G(R(0x2004,&lo) && R(0x2005,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 42: case 47:
        G(W(c.pc==base+42u ? 0x200e : 0x200f,c.a)); c.pc+=2; n=4; break;
    case 44: case 54: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 53: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 57: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 58: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+60u-72u); n=8; break;
    }
    case 27: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Run the source counter gate for the second indexed item. */
static TheronV1LoadedEntryResult loaded_loop_resumed_gate(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x555d : 0x54e3, pair=jp ? 0x553f : 0x54c5;
    uint16_t service=jp ? 0x54b3 : 0x5439, caller=jp ? 0x590d : 0x5893;
    uint8_t code[]={0xce,0x9c,0x4f,0xd0,0x03,0x20,(uint8_t)pair,(uint8_t)(pair>>8),
        0x20,(uint8_t)service,(uint8_t)(service>>8),0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,caller) || !dir_frame(b,cpu->sp,4,jp ? 0x579c : 0x5722) ||
        !loaded_loop_outer(b,cpu->sp,9,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    switch((uint16_t)(c.pc-base)) {
    case 0:
        if (!theron_v1_scene_cold_bus_read(b,0x4f9c,&v)) return THERON_LOADED_ENTRY_INVALID;
        --v;
        if (!theron_v1_scene_cold_bus_write(b,0x4f9c,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=3; n=7; break;
    case 3: c.pc+=(c.p&2u) ? 2u : 5u; n=(c.p&2u) ? 2 : 4; break;
    case 5: case 8: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=c.pc==base+5u ? pair : service; n=7; break;
    }
    case 11:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Update the source item pair from the live indexed table. */
static TheronV1LoadedEntryResult loaded_loop_resumed_pair(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xce,0x9f,0x4f,0xad,0x9f,0x4f,0x0a,0xaa,
        0xbd,0xa0,0x4f,0x8d,0xd7,0x4f,0xe8,0xbd,0xa0,0x4f,0x8d,0xd8,0x4f,0x60};
    uint16_t base=jp ? 0x553f : 0x54c5;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u)) return THERON_LOADED_ENTRY_INVALID;
    bool direct=dir_frame(b,cpu->sp,0,jp ? 0x58de : 0x5864) &&
        dir_frame(b,cpu->sp,4,jp ? 0x579c : 0x5722) &&
        loaded_loop_outer(b,cpu->sp,9,jp ? 0x5729 : 0x56af);
    bool nested=dir_frame(b,cpu->sp,0,jp ? 0x5564 : 0x54ea) &&
        dir_frame(b,cpu->sp,2,jp ? 0x590d : 0x5893) &&
        dir_frame(b,cpu->sp,6,jp ? 0x579c : 0x5722) &&
        loaded_loop_outer(b,cpu->sp,11,jp ? 0x5729 : 0x56af);
    bool retry=dir_frame(b,cpu->sp,0,jp ? 0x512c : 0x50f7) &&
        dir_frame(b,cpu->sp,2,jp ? 0x5117 : 0x50e5) &&
        dir_frame(b,cpu->sp,4,jp ? 0x50b0 : 0x5090) &&
        dir_frame(b,cpu->sp,6,jp ? 0x5075 : 0x5068) &&
        loaded_loop_record_parent(b,cpu->sp,8,jp);
    if ((!direct && !nested && !retry) || !loaded_cd_code_matches(b,base,code,sizeof code))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    switch((uint16_t)(c.pc-base)) {
    case 0: G(R(0x4f9f,&v)); --v; G(W(0x4f9f,v)); nz(&c,v); c.pc+=3; n=7; break;
    case 3: G(R(0x4f9f,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 6: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 7: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 8: case 15:
        G(R((uint16_t)(0x4fa0u+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 11: case 18: G(W(c.pc==base+11u ? 0x4fd7 : 0x4fd8,c.a)); c.pc+=3; n=5; break;
    case 14: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 21: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Enter the live indexed handler with its saved pointer and list caller. */
static TheronV1LoadedEntryResult loaded_loop_resumed_handler(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    bool second=cpu && ((cpu->pc>=0x590bu && cpu->pc<=0x5912u) ||
                         (cpu->pc>=0x5891u && cpu->pc<=0x5898u));
    uint16_t base=second ? (jp ? 0x590b : 0x5891) : (jp ? 0x58dc : 0x5862);
    uint16_t call=second ? (jp ? 0x555d : 0x54e3) : (jp ? 0x553f : 0x54c5);
    uint16_t advance=jp ? 0x582c : 0x57b2;
    uint8_t code[]={0x20,(uint8_t)call,(uint8_t)(call>>8),0xa9,0x01,
        0x85,0x0a,0x4c,(uint8_t)advance,(uint8_t)(advance>>8)};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x579c : 0x5722) ||
        !loaded_loop_outer(b,cpu->sp,7,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch((uint16_t)(c.pc-base)) {
    case 0: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=call; n=7; break;
    }
    case 3: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 5:
        if (!theron_v1_scene_cold_bus_write(b,0x200a,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 7: c.pc=advance; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Restore the source caller's pointer and test it before the next dispatch. */
static TheronV1LoadedEntryResult loaded_loop_list_resume(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x578b : 0x5711, word=jp ? 0x57b9 : 0x573f;
    uint16_t swap=jp ? 0x57a6 : 0x572c, dispatch=jp ? 0x57f8 : 0x577e;
    uint8_t code[]={0xaa,0x68,0x85,0x0d,0x68,0x85,0x0c,0x8a,0x48,
        0x44,0x23,0xf0,0x05,0x44,0x0c,0x20,(uint8_t)dispatch,(uint8_t)(dispatch>>8),
        0xfa,0x68,0x85,0x0d,0x68,0x85,0x0c,0x8a,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned depth=off<=1u ? 4u : off<=4u ? 3u : off<=8u ? 2u :
        off<=18u ? 3u : off<=19u ? 2u : off<=22u ? 1u : 0u;
    G(loaded_loop_outer(b,cpu->sp,depth,jp ? 0x5729 : 0x56af));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch(off) {
    case 0: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 1: case 4: case 19: case 22:
        G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 2: case 5: case 20: case 23:
        G(theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|code[off+1u]),c.a));
        c.pc+=2; n=4; break;
    case 7: case 25: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 8: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 9: case 13: case 15: {
        uint16_t ret=(uint16_t)(c.pc+(off==15u ? 2u : 1u));
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=off==9u ? word : off==13u ? swap : dispatch; n=off==15u ? 7 : 8; break;
    }
    case 11: c.pc+=(c.p&2u) ? 7u : 2u; n=(c.p&2u) ? 4 : 2; break;
    case 18: G(dir_pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
    case 26: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Authenticated Track 02 source. The US listing is in
 * docs/source-lock/theron-disassembly/theron-us-stage2-huc6280.asm,
 * lines 4331-4385 and 4046-4060. JP uses the corresponding $5D7A,
 * $5B86 and $5DC9 windows. Save the live list fields and dispatch the type. */
static TheronV1LoadedEntryResult loaded_loop_list_type(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xa5,0x1a,0x48,0xa5,0x1b,0x48,0xa5,0x18,0x48,
        0xa5,0x19,0x48,0xa0,0x01,0xb1,0x18,0x29,0x0f,0xc9,0x01,0xd0,0x05,
        0x20,0,0,0x80,0x06,0x20,0,0,0x20,0,0};
    uint16_t base=jp ? 0x5d7a : 0x5cf8;
    uint16_t first=jp ? 0x5db9 : 0x5d37, other=jp ? 0x5b86 : 0x5b04;
    uint16_t next=jp ? 0x5dc9 : 0x5d47;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned saved=off<=2u ? 0u : off<=5u ? 1u : off<=8u ? 2u : off<=11u ? 3u : 4u;
    G(dir_frame(b,cpu->sp,saved,jp ? 0x59d4 : 0x5952) &&
      dir_frame(b,cpu->sp,saved+2u,jp ? 0x578a : 0x5710) &&
      loaded_loop_outer(b,cpu->sp,saved+8u,jp ? 0x5729 : 0x56af));
    uint8_t v;
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t e=code[j];
        if (j==23u || j==24u) e=(uint8_t)(first>>(8u*(j-23u)));
        if (j==28u || j==29u) e=(uint8_t)(other>>(8u*(j-28u)));
        if (j==31u || j==32u) e=(uint8_t)(next>>(8u*(j-31u)));
        G(R((uint16_t)(base+j),&v) && v==e);
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch(off) {
    case 0: case 3: case 6: case 9:
        G(R((uint16_t)(0x2000u|code[off+1u]),&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: case 5: case 8: case 11: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 12: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 14:
        G(R(0x2018,&lo) && R(0x2019,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 16: c.a&=0x0f; nz(&c,c.a); c.pc+=2; n=2; break;
    case 18: compare(&c,1); c.pc+=2; n=2; break;
    case 20: c.pc+=(c.p&2u) ? 2u : 7u; n=(c.p&2u) ? 2 : 4; break;
    case 22: case 27: case 30: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=off==22u ? first : off==27u ? other : next; n=7; break;
    }
    case 25: c.pc+=8u; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Decode the live record word and form the next source pointer. */
static TheronV1LoadedEntryResult loaded_loop_list_decode(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xaa,0xa0,0x0f,0xb1,0x18,0x29,0x7f,0x85,0x09,
        0x18,0xa5,0x18,0x69,0x10,0x85,0x1a,0x62,0x65,0x19,0x85,0x1b,0x8a,0x60};
    uint16_t base=jp ? 0x5b86 : 0x5b04;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !loaded_cd_code_matches(b,base,code,sizeof code))
        return THERON_LOADED_ENTRY_INVALID;
    bool alternate=dir_frame(b,cpu->sp,0,jp ? 0x5c64 : 0x5be2);
    bool direct=dir_frame(b,cpu->sp,0,jp ? 0x5aed : 0x5a6b) ||
        dir_frame(b,cpu->sp,0,jp ? 0x5b11 : 0x5a8f) ||
        dir_frame(b,cpu->sp,0,jp ? 0x5b43 : 0x5ac1);
    bool selected=dir_frame(b,cpu->sp,0,jp ? 0x5ab0 : 0x5a2e);
    if (selected) {
        if (!dir_frame(b,cpu->sp,2,jp ? 0x5a9d : 0x5a1b) ||
            !dir_frame(b,cpu->sp,6,jp ? 0x5a79 : 0x59f7) ||
            !dir_frame(b,cpu->sp,8,jp ? 0x578a : 0x5710) ||
            !loaded_loop_outer(b,cpu->sp,14,jp ? 0x5729 : 0x56af))
            return THERON_LOADED_ENTRY_INVALID;
    } else if (direct) {
        if (!dir_frame(b,cpu->sp,4,jp ? 0x578a : 0x5710) ||
            !loaded_loop_outer(b,cpu->sp,10,jp ? 0x5729 : 0x56af))
            return THERON_LOADED_ENTRY_INVALID;
    } else if (alternate) {
        if (!dir_frame(b,cpu->sp,5,jp ? 0x59e2 : 0x5960) ||
            !dir_frame(b,cpu->sp,7,jp ? 0x578a : 0x5710) ||
            !loaded_loop_outer(b,cpu->sp,13,jp ? 0x5729 : 0x56af))
            return THERON_LOADED_ENTRY_INVALID;
    } else if (!dir_frame(b,cpu->sp,0,jp ? 0x5d97 : 0x5d15) ||
        !dir_frame(b,cpu->sp,6,jp ? 0x59d4 : 0x5952) ||
        !dir_frame(b,cpu->sp,8,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,14,jp ? 0x5729 : 0x56af))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    switch((uint16_t)(c.pc-base)) {
    case 0: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 1: c.y=15; nz(&c,c.y); c.pc+=2; n=2; break;
    case 3:
        G(R(0x2018,&lo) && R(0x2019,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 5: c.a&=0x7f; nz(&c,c.a); c.pc+=2; n=2; break;
    case 7: case 14: case 19:
        G(W((uint16_t)(0x2000u|code[(uint16_t)(c.pc-base)+1u]),c.a)); c.pc+=2; n=4; break;
    case 9: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 10: G(R(0x2018,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 12: adc(&c,0x10); c.pc+=2; n=2; break;
    case 16: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags. */
    case 17: G(R(0x2019,&v)); adc(&c,v); c.pc+=2; n=4; break;
    case 21: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 22:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Copy the selected byte when the source's high-bit test permits it. */
static TheronV1LoadedEntryResult loaded_loop_list_byte(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xa0,0x0f,0xb1,0x18,0x0a,0x90,0x09,0xa0,0x0e,
        0xb1,0x18,0xa8,0xb2,0x1a,0x91,0x0c,0x60};
    uint16_t base=jp ? 0x5dc9 : 0x5d47;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x5d9a : 0x5d18) ||
        !dir_frame(b,cpu->sp,6,jp ? 0x59d4 : 0x5952) ||
        !dir_frame(b,cpu->sp,8,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,14,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi,v;
    switch((uint16_t)(c.pc-base)) {
    case 0: case 7: c.y=c.pc==base ? 15 : 14; nz(&c,c.y); c.pc+=2; n=2; break;
    case 2: case 9:
        G(R(0x2018,&lo) && R(0x2019,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 4: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 5: c.pc+=(c.p&1u) ? 2u : 11u; n=(c.p&1u) ? 2 : 4; break;
    case 11: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 12:
        G(R(0x201a,&lo) && R(0x201b,&hi) && R((uint16_t)(lo|((uint16_t)hi<<8)),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 14:
        v=c.a;
        G(R(0x200c,&lo) && R(0x200d,&hi) &&
          W((uint16_t)((lo|((uint16_t)hi<<8))+c.y),v));
        c.pc+=2; n=7; break;
    case 16:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* The source loop and return are at US listing lines 4349-4365 and
 * $5953 at line 3806. JP uses $5D9B and $59D5. */
static TheronV1LoadedEntryResult loaded_loop_list_finish(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xc2,0xb1,0x18,0x18,0x65,0x18,0x85,0x18,0x90,0x02,
        0xe6,0x19,0xb1,0x18,0x1a,0xd0,0xda,0x68,0x85,0x19,0x68,0x85,0x18,
        0x68,0x85,0x1b,0x68,0x85,0x1a,0x60};
    uint16_t base=jp ? 0x5d9b : 0x5d19;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned saved=off<=17u ? 4u : off<=20u ? 3u : off<=23u ? 2u : off<=26u ? 1u : 0u;
    G(dir_frame(b,cpu->sp,saved,jp ? 0x59d4 : 0x5952) &&
      dir_frame(b,cpu->sp,saved+2u,jp ? 0x578a : 0x5710) &&
      loaded_loop_outer(b,cpu->sp,saved+8u,jp ? 0x5729 : 0x56af) &&
      loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi,v;
    switch(off) {
    case 0: c.y=0; ++c.pc; n=2; break;
    case 1: case 12:
        G(R(0x2018,&lo) && R(0x2019,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 3: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 4: G(R(0x2018,&v)); adc(&c,v); c.pc+=2; n=4; break;
    case 6: case 18: case 21: case 24: case 27:
        G(W((uint16_t)(0x2000u|code[off+1u]),c.a)); c.pc+=2; n=4; break;
    case 8: c.pc+=(c.p&1u) ? 2u : 4u; n=(c.p&1u) ? 2 : 4; break;
    case 10: G(R(0x2019,&v)); ++v; G(W(0x2019,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 14: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 15: c.pc+=(c.p&2u) ? 2u : (unsigned)-36; n=(c.p&2u) ? 2 : 4; break;
    case 17: case 20: case 23: case 26:
        G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 29:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Authenticated Track 02 listing
 * docs/source-lock/theron-disassembly/theron-us-stage2-huc6280.asm
 * lines 2958-2965, 3806-3840, 4032-4059, 4140-4216 and 4406-4424.
 * JP uses the corresponding $59D5, $5C32 and $5DF3 source windows.
 * Dispatch the live list record after restoring the source fields. */
static TheronV1LoadedEntryResult loaded_loop_list_dispatch(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xa0,0x01,0xb1,0x18,0x0a,0x90,0x04,0x62,0x20,0,0,
        0x20,0,0,0x20,0,0};
    uint16_t base=jp ? 0x59d5 : 0x5953;
    uint16_t calls[]={jp ? 0x5d41 : 0x5cbf, jp ? 0x5c32 : 0x5bb0, jp ? 0x5d0e : 0x5c8c};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,6,jp ? 0x5729 : 0x56af))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    uint8_t v,lo,hi;
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t e=code[j];
        if (j>=9u) {
            unsigned k=(j-9u)/3u, t=(j-9u)%3u;
            e=t==0 ? (uint8_t)calls[k] : t==1 ? (uint8_t)(calls[k]>>8) : 0x20;
        }
        G(R((uint16_t)(base+j),&v) && v==e);
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch((uint16_t)(c.pc-base)) {
    case 0: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 2:
        G(R(0x2018,&lo) && R(0x2019,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 4: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 5: c.pc+=(c.p&1u) ? 2u : 6u; n=(c.p&1u) ? 2 : 4; break;
    case 7: c.a=0; ++c.pc; n=2; break;
    case 8: case 11: case 14: {
        unsigned k=((uint16_t)(c.pc-base)-8u)/3u;
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); c.pc=calls[k]; n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Save the dispatch value and load the source record fields. */
static TheronV1LoadedEntryResult loaded_loop_list_fields(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0x48,0xc9,0x00,0xf0,0x22,0xa0,0x03,0xb1,0x18,
        0x8d,0,0,0xa0,0x02,0xb1,0x18,0x8d,0,0,0xa0,0x04,0xb1,0x18,0x8d,0,0,
        0xc8,0xb1,0x18,0x8d,0,0,0x44,0x23,0x20,0,0,0x68,0x60,0x20,0,0};
    uint16_t base=jp ? 0x5c32 : 0x5bb0, field=jp ? 0x5ca2 : 0x5c20;
    uint16_t call1=jp ? 0x5cae : 0x5c2c, call2=jp ? 0x5b74 : 0x5af2;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned saved=off==0u || off==38u ? 0u : 1u;
    G(dir_frame(b,cpu->sp,saved,jp ? 0x59e2 : 0x5960) &&
      dir_frame(b,cpu->sp,saved+2u,jp ? 0x578a : 0x5710) &&
      loaded_loop_outer(b,cpu->sp,saved+8u,jp ? 0x5729 : 0x56af));
    uint8_t v,lo,hi;
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t e=code[j];
        unsigned addr=0;
        if (j==10u || j==11u) addr=field+1u;
        if (j==17u || j==18u) addr=field;
        if (j==24u || j==25u) addr=field+2u;
        if (j==30u || j==31u) addr=field+3u;
        if (j==35u || j==36u) addr=call1;
        if (j==40u || j==41u) addr=call2;
        if (addr) e=(uint8_t)(addr>>((j==11u || j==18u || j==25u || j==31u || j==36u || j==41u) ? 8u : 0u));
        G(R((uint16_t)(base+j),&v) && v==e);
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(off) {
    case 0: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 1: compare(&c,0); c.pc+=2; n=2; break;
    case 3: c.pc+=(c.p&2u) ? 0x24u : 2u; n=(c.p&2u) ? 4 : 2; break;
    case 5: case 12: case 19:
        c.y=off==5 ? 3 : off==12 ? 2 : 4; nz(&c,c.y); c.pc+=2; n=2; break;
    case 7: case 14: case 21: case 27:
        G(R(0x2018,&lo) && R(0x2019,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 9: case 16: case 23: case 29:
        G(W((uint16_t)(field+(off==9 ? 1u : off==16 ? 0u : off==23 ? 2u : 3u)),c.a));
        c.pc+=3; n=5; break;
    case 26: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 32: c.pc+=2u+0x23u; n=8; /* BSR */
        { uint16_t ret=(uint16_t)(base+33u);
          G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); }
        break;
    case 34: case 39: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); c.pc=off==34u ? call1 : call2; n=7; break;
    }
    case 37: G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 38: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Read the source record word and preserve its following pointer fields. */
static TheronV1LoadedEntryResult loaded_loop_list_read_word(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xa0,0x0e,0xb1,0x18,0xa8,0xb1,0x0c,0x60};
    uint16_t base=jp ? 0x5b74 : 0x5af2, caller=jp ? 0x5c59 : 0x5bd7;
    uint16_t next=jp ? 0x5b86 : 0x5b04;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    /* Also validate the caller when resuming inside its saved-pointer sequence. */
    const uint8_t caller_code[]={0x20,(uint8_t)base,(uint8_t)(base>>8),
        0xa4,0x1a,0x5a,0xa4,0x1b,0x5a,0x20,(uint8_t)next,(uint8_t)(next>>8)};
    G(loaded_cd_code_matches(b,caller,caller_code,sizeof caller_code));
    bool inside=cpu->pc>=base && cpu->pc<=base+7u;
    unsigned depth=inside ? 2u : cpu->pc<=caller+5u ? 0u : cpu->pc<=caller+8u ? 1u : 2u;
    bool direct=inside && dir_frame(b,cpu->sp,0,jp ? 0x5aea : 0x5a68);
    bool selected=inside && dir_frame(b,cpu->sp,0,jp ? 0x5ab3 : 0x5a31);
    if (selected) {
        G(dir_frame(b,cpu->sp,2,jp ? 0x5a9d : 0x5a1b) &&
          dir_frame(b,cpu->sp,6,jp ? 0x5a79 : 0x59f7) &&
          dir_frame(b,cpu->sp,8,jp ? 0x578a : 0x5710) &&
          loaded_loop_outer(b,cpu->sp,14,jp ? 0x5729 : 0x56af));
    } else if (direct) {
        G(dir_frame(b,cpu->sp,4,jp ? 0x578a : 0x5710) &&
          loaded_loop_outer(b,cpu->sp,10,jp ? 0x5729 : 0x56af));
    } else {
        if (inside) G(dir_frame(b,cpu->sp,0,(uint16_t)(caller+2u)));
        G(dir_frame(b,cpu->sp,depth+1u,jp ? 0x59e2 : 0x5960) &&
          dir_frame(b,cpu->sp,depth+3u,jp ? 0x578a : 0x5710) &&
          loaded_loop_outer(b,cpu->sp,depth+9u,jp ? 0x5729 : 0x56af));
    }
    G(loaded_cd_code_matches(b,base,code,sizeof code));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    if (inside) switch ((uint16_t)(c.pc-base)) {
    case 0: c.y=14; nz(&c,c.y); c.pc+=2; n=2; break;
    case 2: case 5:
        G(R(c.pc==base+2u ? 0x2018 : 0x200c,&lo) &&
          R(c.pc==base+2u ? 0x2019 : 0x200d,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 4: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 7: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    } else switch((uint16_t)(c.pc-caller)) {
    case 0: case 9: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc= c.pc==caller ? base : next; n=7; break;
    }
    case 3: case 6:
        G(R((uint16_t)(0x2000u|((c.pc-caller)==3u ? 0x1au : 0x1bu)),&c.y));
        nz(&c,c.y); c.pc+=2; n=4; break;
    case 5: case 8: G(push(b,&c,c.y)); ++c.pc; n=3; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Enter the list scan after restoring the selected word. */
static TheronV1LoadedEntryResult loaded_loop_list_scan_call(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t call=jp ? 0x5c65 : 0x5be3, target=jp ? 0x5df3 : 0x5d71;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,3,jp ? 0x59e2 : 0x5960) ||
        !dir_frame(b,cpu->sp,5,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,11,jp ? 0x5729 : 0x56af))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,call,&v) || v!=0x20 ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(call+1u),&v) || v!=(uint8_t)target ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(call+2u),&v) || v!=(uint8_t)(target>>8))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint16_t ret=(uint16_t)(call+2u);
    if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
        return THERON_LOADED_ENTRY_INVALID;
    c.pc=target; *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
}
/* Scan the source list for the byte in A, then advance its pointer. */
static TheronV1LoadedEntryResult loaded_loop_list_scan(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t advance[]={0x98,0x18,0x65,0x1a,0x85,0x1a,0x62,0x65,0x1b,0x85,0x1b,0x60};
    static const uint8_t scan[]={0xc2,0xd1,0x1a,0xf0,0xef,0xc8,0xc8,0xc8,0xc8,0xc6,0x09,0xd0,0xf4,0x00};
    uint16_t base=jp ? 0x5df3 : 0x5d71, adv=(uint16_t)(base-12u);
    bool normal=cpu && dir_frame(b,cpu->sp,0,jp ? 0x5c67 : 0x5be5) &&
        dir_frame(b,cpu->sp,5,jp ? 0x59e2 : 0x5960) &&
        dir_frame(b,cpu->sp,7,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,cpu->sp,13,jp ? 0x5729 : 0x56af);
    bool selected=cpu && dir_frame(b,cpu->sp,0,jp ? 0x5aa0 : 0x5a1e) &&
        dir_frame(b,cpu->sp,4,jp ? 0x5a79 : 0x59f7) &&
        dir_frame(b,cpu->sp,6,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,cpu->sp,12,jp ? 0x5729 : 0x56af);
    bool choice=cpu && dir_frame(b,cpu->sp,0,jp ? 0x5af0 : 0x5a6e) &&
        dir_frame(b,cpu->sp,4,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,cpu->sp,10,jp ? 0x5729 : 0x56af);
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !(normal || selected || choice) || !loaded_cd_code_matches(b,adv,advance,sizeof advance) ||
        !loaded_cd_code_matches(b,base,scan,sizeof scan))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi,v;
    if (c.pc>=adv && c.pc<base) switch ((uint16_t)(c.pc-adv)) {
    case 0: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 1: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 2: case 7:
        G(R(c.pc==adv+2u ? 0x201a : 0x201b,&v)); adc(&c,v); c.pc+=2; n=4; break;
    case 4: case 9:
        G(W(c.pc==adv+4u ? 0x201a : 0x201b,c.a)); c.pc+=2; n=4; break;
    case 6: c.a=0; ++c.pc; n=2; break;
    case 11:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    } else switch ((uint16_t)(c.pc-base)) {
    case 0: c.y=0; ++c.pc; n=2; break;
    case 1:
        G(R(0x201a,&lo) && R(0x201b,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&v));
        compare(&c,v); c.pc+=2; n=7; break;
    case 3: c.pc+=(c.p&2u) ? (unsigned)-15 : 2u; n=(c.p&2u) ? 4 : 2; break;
    case 5: case 6: case 7: case 8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 9: G(R(0x2009,&v)); --v; G(W(0x2009,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 11: c.pc+=(c.p&2u) ? 2u : (unsigned)-10; n=(c.p&2u) ? 2 : 4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Restore the list cursor and patch the following field operand. */
static TheronV1LoadedEntryResult loaded_loop_list_restore(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5c68 : 0x5be6, field=jp ? 0x5ca3 : 0x5c21;
    uint8_t code[]={0xa0,0x01,0xb1,0x1a,0x8d,(uint8_t)field,
                    (uint8_t)(field>>8),0x68,0x85,0x1b,0x68,0x85,0x1a,0x80,0xc7};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !loaded_cd_code_matches(b,base,code,sizeof code))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned depth=off<=7u ? 3u : off<=10u ? 2u : 1u;
    G(dir_frame(b,cpu->sp,depth,jp ? 0x59e2 : 0x5960) &&
      dir_frame(b,cpu->sp,depth+2u,jp ? 0x578a : 0x5710) &&
      loaded_loop_outer(b,cpu->sp,depth+8u,jp ? 0x5729 : 0x56af));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch(off) {
    case 0: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 2:
        G(R(0x201a,&lo) && R(0x201b,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 4: G(W(field,c.a)); c.pc+=3; n=5; break;
    case 7: case 10: G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 8: case 11:
        G(W(off==8u ? 0x201b : 0x201a,c.a)); c.pc+=2; n=4; break;
    case 13: c.pc=(uint16_t)(base-42u); n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Copy the selected four fields into the active record and clear its cursor. */
static TheronV1LoadedEntryResult loaded_loop_list_copy_fields(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5c77 : 0x5bf5, field=jp ? 0x5ca2 : 0x5c20;
    uint8_t code[]={0xa0,0x04,0x82,0xbd,(uint8_t)field,(uint8_t)(field>>8),
        0x9d,0x8b,0x4f,0xe8,0x88,0xd0,0xf6,0x9c,0xd1,0x4f,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !((dir_frame(b,cpu->sp,0,jp ? 0x5c53 : 0x5bd1) &&
           dir_frame(b,cpu->sp,3,jp ? 0x59e2 : 0x5960) &&
           dir_frame(b,cpu->sp,5,jp ? 0x578a : 0x5710) &&
           loaded_loop_outer(b,cpu->sp,11,jp ? 0x5729 : 0x56af)) ||
          (dir_frame(b,cpu->sp,0,jp ? 0x5b6f : 0x5aed) &&
           dir_frame(b,cpu->sp,2,jp ? 0x5b46 : 0x5ac4) &&
           dir_frame(b,cpu->sp,6,jp ? 0x578a : 0x5710) &&
           loaded_loop_outer(b,cpu->sp,12,jp ? 0x5729 : 0x56af))) ||
        !loaded_cd_code_matches(b,base,code,sizeof code))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch ((uint16_t)(c.pc-base)) {
    case 0: c.y=4; nz(&c,c.y); c.pc+=2; n=2; break;
    case 2: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags. */
    case 3: G(R((uint16_t)(field+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 6: G(W((uint16_t)(0x4f8bu+c.x),c.a)); c.pc+=3; n=5; break;
    case 9: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 10: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 11: c.pc+=(c.p&2u) ? 2u : (unsigned)-8; n=(c.p&2u) ? 2 : 4; break;
    case 13: G(W(0x4fd1,0)); c.pc+=3; n=5; break;
    case 16: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Set the selected field operand, then call the shared item service. */
/* Resume the list caller and calculate the next source destination. */
static TheronV1LoadedEntryResult loaded_loop_list_service_resume(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xad,0xb8,0x4f,0x3a,0x0a,0xaa,0xbd,0xb9,0x4f,
        0x18,0x69,0x06,0x85,0x04,0xe8,0x62,0x7d,0xb9,0x4f,0x85,0x05,
        0xac,0x8e,0x4f,0xae,0x8d,0x4f};
    uint16_t base=jp ? 0x5cb6 : 0x5c34;
    bool normal=cpu && dir_frame(b,cpu->sp,0,jp ? 0x5c56 : 0x5bd4) &&
        dir_frame(b,cpu->sp,3,jp ? 0x59e2 : 0x5960) &&
        dir_frame(b,cpu->sp,5,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,cpu->sp,11,jp ? 0x5729 : 0x56af);
    bool stage=cpu && loaded_stage_display_toggle_frame(b,cpu->sp,0,jp);
    bool toggle=cpu && (dir_frame(b,cpu->sp,0,jp ? 0x5c9a : 0x5c18) ||
        dir_frame(b,cpu->sp,0,jp ? 0x5c9f : 0x5c1d)) &&
        dir_frame(b,cpu->sp,2,jp ? 0x5d10 : 0x5c8e) &&
        dir_frame(b,cpu->sp,4,jp ? 0x59e5 : 0x5963) &&
        dir_frame(b,cpu->sp,6,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,cpu->sp,12,jp ? 0x5729 : 0x56af);
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !(normal || toggle || stage || (cpu && (loaded_loop_world_choice_parent(b,cpu->sp,0,jp) ||
        loaded_item_selected_service_frame(b,cpu->sp,0,jp) ||
        loaded_loop_term_frame(b,cpu->sp,0,jp)))) || !loaded_cd_code_matches(b,base,code,sizeof code))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v;
    switch ((uint16_t)(c.pc-base)) {
    case 0: G(R(0x4fb8,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 3: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 4: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 5: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 6: G(R((uint16_t)(0x4fb9u+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 9: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 10: adc(&c,6); c.pc+=2; n=2; break;
    case 12: G(W(0x2004,c.a)); c.pc+=2; n=4; break;
    case 14: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 15: c.a=0; ++c.pc; n=2; break;
    case 16: G(R((uint16_t)(0x4fb9u+c.x),&v)); adc(&c,v); c.pc+=3; n=5; break;
    case 19: G(W(0x2005,c.a)); c.pc+=2; n=4; break;
    case 21: G(R(0x4f8e,&c.y)); nz(&c,c.y); c.pc+=3; n=5; break;
    case 24: G(R(0x4f8d,&c.x)); nz(&c,c.x); c.pc+=3; n=5; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Authenticated Track 02 listing
 * docs/source-lock/theron-disassembly/theron-us-stage2-huc6280.asm
 * lines 4209-4262 and 3068-3110. Preserve the list caller's live frames. */
/* Save the live list registers and enter its source byte operation. */
static TheronV1LoadedEntryResult loaded_loop_list_stream_call(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5cd1 : 0x5c4f;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned depth=off==0u || off>=6u ? 0u : (off==1u || off==5u) ? 1u : 2u;
    bool normal=dir_frame(b,cpu->sp,depth,jp ? 0x5c56 : 0x5bd4) &&
      dir_frame(b,cpu->sp,depth+3u,jp ? 0x59e2 : 0x5960) &&
      dir_frame(b,cpu->sp,depth+5u,jp ? 0x578a : 0x5710) &&
      loaded_loop_outer(b,cpu->sp,depth+11u,jp ? 0x5729 : 0x56af);
    bool toggle=(dir_frame(b,cpu->sp,depth,jp ? 0x5c9a : 0x5c18) ||
                 dir_frame(b,cpu->sp,depth,jp ? 0x5c9f : 0x5c1d)) &&
      dir_frame(b,cpu->sp,depth+2u,jp ? 0x5d10 : 0x5c8e) &&
      dir_frame(b,cpu->sp,depth+4u,jp ? 0x59e5 : 0x5963) &&
      dir_frame(b,cpu->sp,depth+6u,jp ? 0x578a : 0x5710) &&
      loaded_loop_outer(b,cpu->sp,depth+12u,jp ? 0x5729 : 0x56af);
    G(normal || toggle || loaded_stage_display_toggle_frame(b,cpu->sp,depth,jp) ||
        loaded_loop_world_choice_parent(b,cpu->sp,depth,jp) ||
        loaded_item_selected_service_frame(b,cpu->sp,depth,jp) ||
        (dir_frame(b,cpu->sp,depth,jp ? 0x5cd4 : 0x5c52) &&
         loaded_loop_term_frame(b,cpu->sp,depth+4u,jp)));
    static const uint8_t prefix[]={0x5a,0xda,0x44,0x16,0xfa,0x7a,0x88,0xd0,0xf7};
    G(loaded_cd_code_matches(b,base,prefix,sizeof prefix));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(off) {
    case 0: G(push(b,&c,c.y)); ++c.pc; n=3; break;
    case 1: G(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 2: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+26u); n=8; break;
    }
    case 4: G(dir_pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
    case 5: G(dir_pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
    case 6: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 7: c.pc+=(c.p&2u) ? 2u : (unsigned)-7; n=(c.p&2u) ? 2 : 4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Execute the source-selected OR/AND on each live byte of the list. */
static TheronV1LoadedEntryResult loaded_loop_list_stream(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5ceb : 0x5c69, field=jp ? 0x5ca6 : 0x5c24;
    uint16_t opcode=jp ? 0x5d00 : 0x5c7e;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint8_t code[]={0xad,(uint8_t)field,(uint8_t)(field>>8),0xc9,0xef,0xf0,0x04,
        0xa9,0x0d,0x80,0x02,0xa9,0x2d,0x8d,(uint8_t)opcode,(uint8_t)(opcode>>8),
        0xda,0xc2,0xc8,0xb1,0x04,0x0d,(uint8_t)field,(uint8_t)(field>>8),
        0x91,0x04,0xc8,0xca,0xd0,0xf4,0x68,0x20,
        (uint8_t)(jp ? 0x550c : 0x5492),(uint8_t)(jp ? 0x55 : 0x54),0x60};
    unsigned off=(uint16_t)(cpu->pc-base),depth=off>16u && off<=30u ? 1u : 0u;
    bool normal=dir_frame(b,cpu->sp,depth,jp ? 0x5cd4 : 0x5c52) &&
      dir_frame(b,cpu->sp,depth+4u,jp ? 0x5c56 : 0x5bd4) &&
      dir_frame(b,cpu->sp,depth+7u,jp ? 0x59e2 : 0x5960) &&
      dir_frame(b,cpu->sp,depth+9u,jp ? 0x578a : 0x5710) &&
      loaded_loop_outer(b,cpu->sp,depth+15u,jp ? 0x5729 : 0x56af);
    bool toggle=dir_frame(b,cpu->sp,depth,jp ? 0x5cd4 : 0x5c52) &&
      (dir_frame(b,cpu->sp,depth+4u,jp ? 0x5c9a : 0x5c18) ||
       dir_frame(b,cpu->sp,depth+4u,jp ? 0x5c9f : 0x5c1d)) &&
      dir_frame(b,cpu->sp,depth+6u,jp ? 0x5d10 : 0x5c8e) &&
      dir_frame(b,cpu->sp,depth+8u,jp ? 0x59e5 : 0x5963) &&
      dir_frame(b,cpu->sp,depth+10u,jp ? 0x578a : 0x5710) &&
      loaded_loop_outer(b,cpu->sp,depth+16u,jp ? 0x5729 : 0x56af);
    G(normal || toggle ||
        (dir_frame(b,cpu->sp,depth,jp ? 0x5cd4 : 0x5c52) &&
         loaded_stage_display_toggle_frame(b,cpu->sp,depth+4u,jp)) ||
        (dir_frame(b,cpu->sp,depth,jp ? 0x5cd4 : 0x5c52) &&
         (loaded_loop_world_choice_parent(b,cpu->sp,depth+4u,jp) ||
          loaded_loop_term_frame(b,cpu->sp,depth+4u,jp))) ||
        loaded_item_selected_service_frame(b,cpu->sp,depth+4u,jp));
    uint8_t v,lo,hi;
    for (unsigned j=0;j<sizeof code;j++) {
        G(R((uint16_t)(base+j),&v));
        if (j==21u) G(v==0x0d || v==0x2d);
        else G(v==code[j]);
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(off) {
    case 0: G(R(field,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 3: compare(&c,0xef); c.pc+=2; n=2; break;
    case 5: c.pc+=(c.p&2u) ? 6u : 2u; n=(c.p&2u) ? 4 : 2; break;
    case 7: case 11: c.a=off==7u ? 0x0d : 0x2d; nz(&c,c.a); c.pc+=2; n=2; break;
    case 9: c.pc+=4; n=4; break;
    case 13: G(W(opcode,c.a)); c.pc+=3; n=5; break;
    case 16: G(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 17: c.y=0; ++c.pc; n=2; break;
    case 18: case 26: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 19: G(R(0x2004,&lo) && R(0x2005,&hi) &&
        R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 21: G(R(opcode,&v) && (v==0x0d || v==0x2d) && R(field,&lo));
        c.a=v==0x0d ? c.a|lo : c.a&lo; nz(&c,c.a); c.pc+=3; n=5; break;
    case 24: G(R(0x2004,&lo) && R(0x2005,&hi) &&
        W((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a)); c.pc+=2; n=7; break;
    case 27: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 28: c.pc+=(c.p&2u) ? 2u : (unsigned)-10; n=(c.p&2u) ? 2 : 4; break;
    case 30: G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 31: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=jp ? 0x550c : 0x5492; n=7; break;
    }
    case 34: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* The graphics service can be reached from a record or either toggle branch. */
static bool loaded_loop_list_parent(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    bool normal=dir_frame(b,sp,depth,jp ? 0x5c56 : 0x5bd4) &&
        dir_frame(b,sp,depth+3u,jp ? 0x59e2 : 0x5960) &&
        dir_frame(b,sp,depth+5u,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,sp,depth+11u,jp ? 0x5729 : 0x56af);
    bool toggle=(dir_frame(b,sp,depth,jp ? 0x5c9a : 0x5c18) ||
                 dir_frame(b,sp,depth,jp ? 0x5c9f : 0x5c1d)) &&
        dir_frame(b,sp,depth+2u,jp ? 0x5d10 : 0x5c8e) &&
        dir_frame(b,sp,depth+4u,jp ? 0x59e5 : 0x5963) &&
        dir_frame(b,sp,depth+6u,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,sp,depth+12u,jp ? 0x5729 : 0x56af);
    return normal || toggle || loaded_stage_display_toggle_frame(b,sp,depth,jp) ||
        loaded_loop_world_choice_parent(b,sp,depth,jp) ||
        loaded_item_selected_service_frame(b,sp,depth,jp) ||
        (dir_frame(b,sp,depth,jp ? 0x5cd4 : 0x5c52) &&
         loaded_loop_term_frame(b,sp,depth+4u,jp));
}
/* Preserve the source mode around the list graphics service. */
static TheronV1LoadedEntryResult loaded_loop_list_graphics_call(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5cda : 0x5c58, target=jp ? 0x54b3 : 0x5439;
    uint8_t code[]={0xad,0xd4,0x4f,0x48,0xa9,0x01,0x8d,0xd4,0x4f,
        0x20,(uint8_t)target,(uint8_t)(target>>8),0x68,0x8d,0xd4,0x4f,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !loaded_cd_code_matches(b,base,code,sizeof code))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    unsigned off=(uint16_t)(cpu->pc-base),depth=off>=4u && off<=12u ? 1u : 0u;
    G(loaded_loop_list_parent(b,cpu->sp,depth,jp));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch(off) {
    case 0: G(R(0x4fd4,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 3: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 4: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 6: case 13: G(W(0x4fd4,c.a)); c.pc+=3; n=5; break;
    case 9: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=target; n=7; break;
    }
    case 12: G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 16: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Authenticated Track 02 listing
 * docs/source-lock/theron-disassembly/theron-us-stage2-huc6280.asm
 * lines 2948–2962 and 3068–3146. Follow the live graphics record and VDC writes. */
/* Select the next live graphics record and load its source fields. */
static TheronV1LoadedEntryResult loaded_loop_list_graphics_record(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xce,0xb8,0x4f,0xad,0xb8,0x4f,0x0a,0xaa,
        0xbd,0xb9,0x4f,0x85,0x04,0xe8,0xbd,0xb9,0x4f,0x85,0x05,0xa5,0x04,
        0xd0,0x05,0xa5,0x05,0xd0,0x01,0x60,0xa5,0x04,0x8d,0xd5,0x4f,
        0xa5,0x05,0x8d,0xd6,0x4f,0xa0,0x04,0xb1,0x04,0x85,0x0e,
        0xc8,0xb1,0x04,0x85,0x0f,0xa0,0x02,0xb1,0x04,0xaa,0xc8,0xb1,0x04,0xa8,0x44,0xb8};
    uint16_t base=jp ? 0x54b3 : 0x5439;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !loaded_item_graphics_frame(b,cpu->sp,0,jp) ||
        !loaded_cd_code_matches(b,base,code,sizeof code))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    switch ((uint16_t)(c.pc-base)) {
    case 0: G(R(0x4fb8,&v)); --v; G(W(0x4fb8,v)); nz(&c,v); c.pc+=3; n=7; break;
    case 3: G(R(0x4fb8,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 6: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 7: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 8: case 14: G(R((uint16_t)(0x4fb9u+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 11: case 17: G(W((c.pc-base)==11u ? 0x2004 : 0x2005,c.a)); c.pc+=2; n=4; break;
    case 13: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 19: case 23: case 28: case 33:
        G(R((c.pc-base)==19u || (c.pc-base)==28u ? 0x2004 : 0x2005,&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 21: case 25:
        c.pc+=(c.p&2u) ? 2u : (c.pc-base==21u ? 7u : 3u);
        n=(c.p&2u) ? 2 : 4; break;
    case 27: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 30: case 35: G(W((c.pc-base)==30u ? 0x4fd5 : 0x4fd6,c.a)); c.pc+=3; n=5; break;
    case 38: case 49: c.y=(c.pc-base)==38u ? 4 : 2; nz(&c,c.y); c.pc+=2; n=2; break;
    case 40: case 45: case 51: case 55:
        G(R(0x2004,&lo) && R(0x2005,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 42: case 47: G(W((c.pc-base)==42u ? 0x200e : 0x200f,c.a)); c.pc+=2; n=4; break;
    case 44: case 54: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 53: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 57: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 58: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base-12u); n=8; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Save the live X and call the graphics delay before advancing the record. */
static TheronV1LoadedEntryResult loaded_loop_list_graphics_delay_call(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0x5a,0xda,0x20,0x7a,0x4f};
    uint16_t base=jp ? 0x54ef : 0x5475;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    unsigned off=(uint16_t)(cpu->pc-base),depth=off==0u ? 0u : off==1u ? 1u : 2u;
    G(loaded_item_graphics_frame(b,cpu->sp,depth,jp));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(off) {
    case 0: G(push(b,&c,c.y)); ++c.pc; n=3; break;
    case 1: G(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 2: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=0x4f7a; n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Unwind the per-record delay and repeat the source row. */
static TheronV1LoadedEntryResult loaded_loop_list_graphics_row(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0x44,0x06,0xfa,0x7a,0x88,0xd0,0xf4,0x60};
    uint16_t base=jp ? 0x54f4 : 0x547a;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    unsigned off=(uint16_t)(cpu->pc-base),depth;
    /* Before BSR or after both pulls, the saved registers are below the caller. */
    if (off==0u || off==2u) depth=2u;
    else if (off==3u) depth=1u;
    else depth=0u;
    G(loaded_item_graphics_frame(b,cpu->sp,depth,jp));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch(off) {
    case 0: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+8u); n=8; break;
    }
    case 2: G(dir_pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
    case 3: G(dir_pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
    case 4: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 5: c.pc+=(c.p&2u) ? 2u : (unsigned)-10; n=(c.p&2u) ? 2 : 4; break;
    case 7: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Prepare the row and enter its VDC address service. */
static TheronV1LoadedEntryResult loaded_loop_list_graphics_row_call(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x54fc : 0x5482, dest=jp ? 0x551a : 0x54a0;
    uint8_t code[]={0xda,0xc2,0xc6,0x5a,0x20,(uint8_t)dest,(uint8_t)(dest>>8),
        0x20,0,0,0x64,0x5a,0x68,0x44,0x01,0x60};
    code[8]=(uint8_t)(jp ? 0x53d8 : 0x535e);
    code[9]=(uint8_t)((jp ? 0x53d8 : 0x535e)>>8);
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    unsigned off=(uint16_t)(cpu->pc-base),depth=off==0u || off>=13u ? 0u : 1u;
    G(dir_frame(b,cpu->sp,depth,jp ? 0x54f5 : 0x547b) &&
      loaded_item_graphics_frame(b,cpu->sp,depth+4u,jp));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v;
    switch(off) {
    case 0: G(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 1: c.y=0; ++c.pc; n=2; break;
    case 2: G(theron_v1_scene_cold_bus_read(b,0x205a,&v)); --v;
        G(theron_v1_scene_cold_bus_write(b,0x205a,v)); nz(&c,v); c.pc+=2; n=6; break;
    case 4: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=dest; n=7; break;
    }
    case 7: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=jp ? 0x53d8 : 0x535e; n=7; break;
    }
    case 10: G(theron_v1_scene_cold_bus_write(b,0x205a,0)); c.pc+=2; n=4; break;
    case 12: G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 13: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(base+16u); n=8; break;
    }
    case 15: {
        uint8_t lo,hi;
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Copy the source word stream to the selected live VDC register. */
static TheronV1LoadedEntryResult loaded_loop_list_graphics_upload(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    static const uint8_t code[]={0xb1,0x04,0xc8,0x8d,0x02,0x00,0xb1,0x04,
        0xc8,0x8d,0x03,0x00,0xca,0xd0,0xf1,0x60};
    uint16_t base=jp ? 0x53d8 : 0x535e;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x5505 : 0x548b) ||
        !dir_frame(b,cpu->sp,3,jp ? 0x54f5 : 0x547b) ||
        !loaded_item_graphics_frame(b,cpu->sp,7,jp) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch ((uint16_t)(c.pc-base)) {
    case 0: case 6:
        G(R(0x2004,&lo) && R(0x2005,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 2: case 8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 3: case 9:
        G(W((c.pc-base)==3u ? 2 : 3,c.a)); c.pc+=3; n=6; break;
    case 12: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 13: c.pc+=(c.p&2u) ? 2u : (unsigned)-13; n=(c.p&2u) ? 2 : 4; break;
    case 15: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Enter the list's source count and mode toggle. */
static TheronV1LoadedEntryResult loaded_loop_list_toggle_call(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5d0e : 0x5c8c, target=jp ? 0x5c88 : 0x5c06;
    uint16_t caller=jp ? 0x59e3 : 0x5961;
    if (loaded_loop_mapping(b) && cpu && cycles && !(cpu->p&0x28u) &&
        cpu->pc==caller && dir_frame(b,cpu->sp,0,jp ? 0x578a : 0x5710) &&
        loaded_loop_outer(b,cpu->sp,6,jp ? 0x5729 : 0x56af)) {
        uint8_t call[]={0x20,(uint8_t)base,(uint8_t)(base>>8)};
        if (!loaded_cd_code_matches(b,caller,call,sizeof call))
            return THERON_LOADED_ENTRY_INVALID;
        TheronV1ColdCpu c=*cpu;
        uint16_t ret=(uint16_t)(caller+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=base; *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
    }
    uint8_t code[]={0x20,(uint8_t)target,(uint8_t)(target>>8)};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        cpu->pc!=base || !dir_frame(b,cpu->sp,0,jp ? 0x59e5 : 0x5963) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,8,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint16_t ret=(uint16_t)(c.pc+2u);
    if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return THERON_LOADED_ENTRY_INVALID;
    c.pc=target; *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
}
/* Decrement the live count and choose the next source mode. */
static TheronV1LoadedEntryResult loaded_loop_list_toggle(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5c88 : 0x5c06;
    uint8_t code[]={0xce,0xd1,0x4f,0xf0,0x01,0x60,0xad,0xd2,0x4f,0x49,0x01,
        0x8d,0xd2,0x4f,0xf0,0x05,0x20,0,0,0x62,0x60,0x20,0,0,0x62,0x60};
    uint16_t a=jp ? 0x5ca7 : 0x5c25, z=jp ? 0x5cae : 0x5c2c;
    code[17]=(uint8_t)a; code[18]=(uint8_t)(a>>8);
    code[22]=(uint8_t)z; code[23]=(uint8_t)(z>>8);
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x5d10 : 0x5c8e) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x59e5 : 0x5963) ||
        !dir_frame(b,cpu->sp,4,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,10,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    switch ((uint16_t)(c.pc-base)) {
    case 0: G(R(0x4fd1,&v)); --v; G(W(0x4fd1,v)); nz(&c,v); c.pc+=3; n=7; break;
    case 3: c.pc+=(c.p&2u) ? 3u : 2u; n=(c.p&2u) ? 4 : 2; break;
    case 5: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 6: G(R(0x4fd2,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 9: c.a^=1u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 11: G(W(0x4fd2,c.a)); c.pc+=3; n=5; break;
    case 14: c.pc+=(c.p&2u) ? 7u : 2u; n=(c.p&2u) ? 4 : 2; break;
    case 16: case 21: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=c.pc==base+16u ? a : z; n=7; break;
    }
    case 19: case 24: c.a=0; ++c.pc; n=2; break;
    case 20: case 25: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Authenticated Track 02 listing
 * docs/source-lock/theron-disassembly/theron-us-stage2-huc6280.asm
 * lines 3860-3910 and 4185-4262. Follow the toggle and record dispatch. */
/* Continue the list toggle result and its source delay. */
static TheronV1LoadedEntryResult loaded_loop_list_toggle_result(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5d0e : 0x5c8c, delay=jp ? 0x5d21 : 0x5c9f;
    static const uint8_t tail[]={0xf0,0x03,0x20,0,0,0x20,0x63,0xe0,0xad,0x2d,0x22,0xf0,0xf0,0x85,0x08,0x60};
    uint8_t code[sizeof tail];
    memcpy(code,tail,sizeof code);
    code[3]=(uint8_t)delay; code[4]=(uint8_t)(delay>>8);
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x59e5 : 0x5963) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,8,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,(uint16_t)(base+3u),code,sizeof code))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch ((uint16_t)(c.pc-base)) {
    case 3: c.pc+=(c.p&2u) ? 5u : 2u; n=(c.p&2u) ? 4 : 2; break;
    case 5: case 8: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(c.pc==base+5u ? delay : 0xe063u); n=7; break;
    }
    case 11: G(theron_v1_scene_cold_bus_read(b,0x222d,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 14: c.pc+=(c.p&2u) ? (unsigned)-14 : 2u; n=(c.p&2u) ? 4 : 2; break;
    case 16: G(theron_v1_scene_cold_bus_write(b,0x2008,c.a)); c.pc+=2; n=4; break;
    case 18: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
static TheronV1LoadedEntryResult loaded_loop_list_toggle_wait(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5d21 : 0x5c9f;
    static const uint8_t code[]={0xad,0xd4,0x4f,0x48,0xa9,0x07,0x8d,0xd4,0x4f,
        0x20,0x7a,0x4f,0x68,0x8d,0xd4,0x4f,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,cpu->pc>=base+4u && cpu->pc<=base+12u ? 1u : 0u,jp ? 0x5d15 : 0x5c93))
        return THERON_LOADED_ENTRY_INVALID;
    unsigned d=cpu->pc>=base+4u && cpu->pc<=base+12u ? 1u : 0u;
    if (!dir_frame(b,cpu->sp,d+2u,jp ? 0x59e5 : 0x5963) ||
        !dir_frame(b,cpu->sp,d+4u,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,d+10u,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch ((uint16_t)(c.pc-base)) {
    case 0: G(theron_v1_scene_cold_bus_read(b,0x4fd4,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 3: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 4: c.a=7; nz(&c,c.a); c.pc+=2; n=2; break;
    case 6: case 13: G(theron_v1_scene_cold_bus_write(b,0x4fd4,c.a)); c.pc+=3; n=5; break;
    case 9: { uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); c.pc=0x4f7a; n=7; break; }
    case 12: G(dir_pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 16: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Execute the source terminator's saved-A graphics and input-wait calls. */
static TheronV1LoadedEntryResult loaded_loop_list_terminator(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5a8c : 0x5a0a;
    uint16_t toggle=jp ? 0x5ca7 : 0x5c25, wait=jp ? 0x5d32 : 0x5cb0;
    uint8_t code[]={0x48,0x20,(uint8_t)toggle,(uint8_t)(toggle>>8),
        0x20,(uint8_t)wait,(uint8_t)(wait>>8),0x68,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !loaded_cd_code_matches(b,base,code,sizeof code))
        return THERON_LOADED_ENTRY_INVALID;
    unsigned off=(uint16_t)(cpu->pc-base);
    unsigned saved=off==1u || off==4u || off==7u ? 1u : 0u;
    if (!dir_frame(b,cpu->sp,saved,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,saved+6u,jp ? 0x5729 : 0x56af))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch(off) {
    case 0:
        if (!push(b,&c,c.a)) return THERON_LOADED_ENTRY_INVALID;
        ++c.pc; n=3; break;
    case 1: case 4: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=off==1u ? toggle : wait; n=7; break;
    }
    case 7:
        if (!dir_pop(b,&c,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 8:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Set the live list operation and call its graphics service. */
static TheronV1LoadedEntryResult loaded_loop_toggle_service(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5ca7 : 0x5c25, field=jp ? 0x5ca6 : 0x5c24;
    uint16_t dest=jp ? 0x53e8 : 0x536e;
    uint8_t code[]={0xa9,0xf0,0x8d,(uint8_t)field,(uint8_t)(field>>8),0x80,0x05,
        0xa9,0xef,0x8d,(uint8_t)field,(uint8_t)(field>>8),0x20,(uint8_t)dest,(uint8_t)(dest>>8)};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
    bool list=dir_frame(b,cpu->sp,0,jp ? 0x5c9a : 0x5c18) &&
        dir_frame(b,cpu->sp,2,jp ? 0x5d10 : 0x5c8e) &&
        dir_frame(b,cpu->sp,4,jp ? 0x59e5 : 0x5963) &&
        dir_frame(b,cpu->sp,6,jp ? 0x578a : 0x5710);
    bool world=dir_frame(b,cpu->sp,0,jp ? 0x5b5e : 0x5adc) &&
        dir_frame(b,cpu->sp,2,jp ? 0x5b46 : 0x5ac4) &&
        dir_frame(b,cpu->sp,6,jp ? 0x578a : 0x5710);
    if ((!list && !world && !loaded_loop_term_frame(b,cpu->sp,0,jp)) ||
        ((list || world) && !loaded_loop_outer(b,cpu->sp,12,jp ? 0x5729 : 0x56af)))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch((uint16_t)(c.pc-base)) {
    case 0: c.a=0xf0; nz(&c,c.a); c.pc+=2; n=2; break;
    case 2: case 9:
        if (!theron_v1_scene_cold_bus_write(b,field,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 5: c.pc+=7; n=4; break;
    case 7: c.a=0xef; nz(&c,c.a); c.pc+=2; n=2; break;
    case 12: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=dest; n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Resume after the list toggle and dispatch the next live record. */
static TheronV1LoadedEntryResult loaded_loop_list_dispatch_tail(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x59e6 : 0x5964;
    uint16_t first=jp ? 0x5ad8 : 0x5a56, second=jp ? 0x5baf : 0x5b2d;
    static const uint8_t raw[]={0xa0,0x01,0xb1,0x18,0x29,0x0f,0xc9,0x00,0xd0,0x03,0x4c,0,0,
        0xc9,0x01,0xd0,0x03,0x4c,0,0,0xa0,0x05,0xa5,0x08,0xc8,0x0a,0x90,0xfc,
        0xb1,0x18,0x85,0x09,0xf0,0xdb,0xc9,0xff,0xf0,0x5e,0xc9,0xfe,0xd0,0x03,0x4c,0,0};
    uint8_t code[sizeof raw]; memcpy(code,raw,sizeof code);
    code[11]=(uint8_t)first; code[12]=(uint8_t)(first>>8);
    code[18]=(uint8_t)second; code[19]=(uint8_t)(second>>8);
    code[43]=(uint8_t)(jp ? 0x5a8c : 0x5a0a); code[44]=0x5a;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,6,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi,v;
    switch((uint16_t)(c.pc-base)) {
    case 0: case 20: c.y=(c.pc==base) ? 1 : 5; nz(&c,c.y); c.pc+=2; n=2; break;
    case 2: case 28: G(R(0x2018,&lo) && R(0x2019,&hi) &&
        R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 4: c.a&=0x0f; nz(&c,c.a); c.pc+=2; n=2; break;
    case 6: case 13: case 34: case 38: compare(&c,code[(uint16_t)(c.pc-base)+1u]); c.pc+=2; n=2; break;
    case 8: case 15: case 40:
        c.pc+=(c.p&2u) ? 2u : 5u; n=(c.p&2u) ? 2 : 4; break;
    case 10: c.pc=first; n=4; break;
    case 17: c.pc=second; n=4; break;
    case 22: G(R(0x2008,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 24: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 25: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 26: c.pc+=(c.p&1u) ? 2u : (unsigned)-2; n=(c.p&1u) ? 2 : 4; break;
    case 30: G(theron_v1_scene_cold_bus_write(b,0x2009,c.a)); c.pc+=2; n=4; break;
    case 32: c.pc=(c.p&2u) ? (uint16_t)(base-3u) : (uint16_t)(c.pc+2u); n=(c.p&2u) ? 4 : 2; break;
    case 36: c.pc+=(c.p&2u) ? 0x60u : 2u; n=(c.p&2u) ? 4 : 2; break;
    case 42: c.pc=(uint16_t)(jp ? 0x5a8c : 0x5a0a); n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef R
#undef G
    (void)v;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Test the record's source flags before choosing the list operation. */
static TheronV1LoadedEntryResult loaded_loop_list_flag_test(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5b9d : 0x5b1b;
    static const uint8_t code[]={0xef,0x08,0x06,0xcf,0x08,0x07,0xa9,0xff,0x60,
        0xa9,0x01,0x80,0x01,0x62,0x8d,0xd3,0x4f,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x5ada : 0x5a58) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,8,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    switch((uint16_t)(c.pc-base)) {
    case 0: case 3: {
        G(theron_v1_scene_cold_bus_read(b,0x2008,&v));
        bool take=(v & ((c.pc==base) ? 0x40u : 0x10u))!=0;
        c.pc+=(take ? (c.pc==base ? 9u : 10u) : 3u);
        n=take ? 8 : 6; break;
    }
    case 6: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 8: case 17:
        G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 9: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 11: c.pc+=3; n=4; break;
    case 13: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags. */
    case 14: G(theron_v1_scene_cold_bus_write(b,0x4fd3,c.a)); c.pc+=3; n=5; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Enter the selected list operation while retaining the source pointer. */
static TheronV1LoadedEntryResult loaded_loop_list_choice(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5ad8 : 0x5a56, test=jp ? 0x5b9d : 0x5b1b;
    uint16_t read=jp ? 0x5b74 : 0x5af2, skip=jp ? 0x59fa : 0x5978;
    uint8_t code[]={0x20,(uint8_t)test,(uint8_t)(test>>8),0xc9,0xff,0xd0,0x03,
        0x4c,(uint8_t)skip,(uint8_t)(skip>>8),0xa5,0x1a,0x48,0xa5,0x1b,0x48,
        0x20,(uint8_t)read,(uint8_t)(read>>8),0x20,
        (uint8_t)(jp ? 0x5b86 : 0x5b04),(uint8_t)((jp ? 0x5b86 : 0x5b04)>>8),
        0x20,(uint8_t)(jp ? 0x5df3 : 0x5d71),(uint8_t)((jp ? 0x5df3 : 0x5d71)>>8),0xad,0xd3,0x4f,0xd0,0x3a};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    unsigned off=(uint16_t)(cpu->pc-base),saved=off<=12u ? 0u : off<=15u ? 1u : 2u;
    G(dir_frame(b,cpu->sp,saved,jp ? 0x578a : 0x5710) &&
      loaded_loop_outer(b,cpu->sp,saved+6u,jp ? 0x5729 : 0x56af));
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(off) {
    case 0: case 16: case 19: case 22: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=off==0u ? test : off==16u ? read : off==19u ?
            (jp ? 0x5b86 : 0x5b04) : (jp ? 0x5df3 : 0x5d71);
        n=7; break;
    }
    case 3: compare(&c,0xff); c.pc+=2; n=2; break;
    case 5: c.pc+=(c.p&2u) ? 2u : 5u; n=(c.p&2u) ? 2 : 4; break;
    case 7: c.pc=skip; n=4; break;
    case 10: case 13:
        G(theron_v1_scene_cold_bus_read(b,off==10u ? 0x201a : 0x201b,&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 12: case 15: G(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 25:
        G(theron_v1_scene_cold_bus_read(b,0x4fd3,&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 28:
        c.pc+=(c.p&2u) ? 2u : 0x3cu;
        n=(c.p&2u) ? 2 : 4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Adjust the selected list cursor before invoking the record service.
 * Both source branches preserve the saved outer cursor on the stack. */
static TheronV1LoadedEntryResult loaded_loop_list_choice_adjust(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5af6 : 0x5a74, decode=jp ? 0x5b86 : 0x5b04;
    const uint8_t code[]={
        0xa0,0x0f,0xb1,0x18,0x29,0x7f,0xc5,0x09,0xf0,0x0f,0x38,
        0xa5,0x1a,0xe9,0x04,0x85,0x1a,0xa5,0x1b,0xe9,0x00,0x85,0x1b,0x80,0x35,
        0x20,(uint8_t)decode,(uint8_t)(decode>>8),0xa5,0x09,0x3a,0x85,0x00,0x64,0x01,
        0x06,0x00,0x26,0x01,0x06,0x00,0x26,0x01,0x18,0xa5,0x1a,0x65,0x00,
        0x85,0x1a,0xa5,0x1b,0x65,0x01,0x85,0x1b,0x80,0x14,0xc6,0x09,0xf0,0x0d,
        0x18,0xa5,0x1a,0x69,0x04,0x85,0x1a,0x90,0x02,0xe6,0x1b,0x80,0x03,
        0x20,(uint8_t)decode,(uint8_t)(decode>>8)};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,8,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    switch ((uint16_t)(c.pc-base)) {
    case 0: c.y=15; nz(&c,c.y); c.pc+=2; n=2; break;
    case 2:
        G(R(0x2018,&lo) && R(0x2019,&hi) &&
          R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 4: c.a&=0x7f; nz(&c,c.a); c.pc+=2; n=2; break;
    case 6: G(R(0x2009,&v)); compare(&c,v); c.pc+=2; n=4; break;
    case 8: case 60:
        c.pc+=(c.p&2u) ? (c.pc==base+8u ? 17u : 15u) : 2u;
        n=(c.p&2u) ? 4 : 2; break;
    case 10: case 43: case 62: c.p=(uint8_t)((c.p&~1u)|(c.pc==base+10u ? 1u : 0u));
        ++c.pc; n=2; break;
    case 11: case 17: case 44: case 50: case 63:
        G(R((uint16_t)(0x2000u|code[(uint16_t)(c.pc-base)+1u]),&c.a));
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 13: case 19:
        v=code[(uint16_t)(c.pc-base)+1u]; adc(&c,(uint8_t)~v);
        c.pc+=2; n=2; break;
    case 15: case 21: case 31: case 48: case 54: case 67:
        G(W((uint16_t)(0x2000u|code[(uint16_t)(c.pc-base)+1u]),c.a));
        c.pc+=2; n=4; break;
    case 23: case 56: case 73:
        c.pc=(uint16_t)(base+78u); n=4; break;
    case 25: case 75: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=decode; n=7; break;
    }
    case 28: G(R(0x2009,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 30: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 33: G(W(0x2001,0)); c.pc+=2; n=4; break;
    case 35: case 39: case 37: case 41: {
        uint16_t addr=(uint16_t)(0x2000u|code[(uint16_t)(c.pc-base)+1u]);
        G(R(addr,&v)); uint8_t carry=v>>7;
        v=(uint8_t)((v<<1)|(((c.pc-base)==37u || (c.pc-base)==41u) ? (c.p&1u) : 0u));
        c.p=(uint8_t)((c.p&~1u)|carry); nz(&c,v); G(W(addr,v));
        c.pc+=2; n=6; break;
    }
    case 46: case 52:
        G(R((uint16_t)(0x2000u|code[(uint16_t)(c.pc-base)+1u]),&v));
        adc(&c,v); c.pc+=2; n=4; break;
    case 58: case 71: {
        uint16_t addr=c.pc==base+58u ? 0x2009 : 0x201b;
        G(R(addr,&v)); v=(uint8_t)(v+(c.pc==base+58u ? -1 : 1));
        nz(&c,v); G(W(addr,v)); c.pc+=2; n=6; break;
    }
    case 65: adc(&c,4); c.pc+=2; n=2; break;
    case 69: c.pc+=!(c.p&1u) ? 4u : 2u; n=!(c.p&1u) ? 4 : 2; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef W
#undef R
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* The list-choice adjustment can branch past its final decode call into
 * the record output at $5B44/$5AC2. The two bytes on the stack are the
 * saved list pointer, followed by the selected-record caller frame. */
static TheronV1LoadedEntryResult loaded_loop_list_choice_output(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5b44 : 0x5ac2;
    uint16_t target=jp ? 0x5b53 : 0x5ad1;
    uint16_t resume=jp ? 0x59e3 : 0x5961;
    uint8_t code[]={0x20,(uint8_t)target,(uint8_t)(target>>8),
        0x68,0x85,0x1b,0x68,0x85,0x1a,0x20,0x7a,0x4f,
        0x4c,(uint8_t)resume,(uint8_t)(resume>>8)};
    unsigned off=cpu ? (uint16_t)(cpu->pc-base) : 0xffffu;
    unsigned pulled=off<=3u ? 0u : off<=6u ? 1u : 2u;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !(off==0u || off==3u || off==4u || off==6u || off==7u ||
          off==9u || off==12u) ||
        !dir_frame(b,cpu->sp,2u-pulled,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,8u-pulled,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint16_t ret;
    switch (off) {
    case 0: case 9:
        ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=off==0u ? target : 0x4f7a; n=7; break;
    case 3: case 6:
        if (!dir_pop(b,&c,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 4: case 7:
        if (!theron_v1_scene_cold_bus_write(b,off==4u ? 0x201b : 0x201a,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 12: c.pc=resume; n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Execute the first record-output subroutine through its nested JSR.
 * Later writes modify the call operands, so they remain an explicit
 * boundary until their live code ownership is implemented. */
static TheronV1LoadedEntryResult loaded_loop_list_choice_output_prefix(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5b53 : 0x5ad1;
    uint16_t caller=jp ? 0x5b46 : 0x5ac4;
    uint16_t target=jp ? 0x5ca7 : 0x5c25;
    uint16_t field=jp ? 0x5ca2 : 0x5c20, copy=jp ? 0x5c77 : 0x5bf5;
    uint8_t code[]={0xa0,0x0e,0xb1,0x18,0xa8,0xb2,0x1a,0x91,0x0c,
        0x20,(uint8_t)target,(uint8_t)(target>>8),
        0xa0,0x02,0xb1,0x18,0x8d,(uint8_t)field,(uint8_t)(field>>8),
        0xa0,0x01,0xb1,0x1a,0x8d,(uint8_t)(field+1u),(uint8_t)((field+1u)>>8),
        0x20,(uint8_t)copy,(uint8_t)(copy>>8),
        0x20,(uint8_t)(jp ? 0x5cae : 0x5c2c),0x5c,0x60};
    unsigned off=cpu ? (uint16_t)(cpu->pc-base) : 0xffffu;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,caller) ||
        !dir_frame(b,cpu->sp,4,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,10,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code))
        return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint8_t lo,hi;
    unsigned n;
    switch (off) {
    case 0: c.y=0x0e; nz(&c,c.y); c.pc+=2; n=2; break;
    case 2:
        if (!theron_v1_scene_cold_bus_read(b,0x2018,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x2019,&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 4: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 5:
        if (!theron_v1_scene_cold_bus_read(b,0x201a,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x201b,&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(lo|((uint16_t)hi<<8)),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 7:
        if (!theron_v1_scene_cold_bus_read(b,0x200c,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x200d,&hi) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=7; break;
    case 9: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=target; n=7; break;
    }
    case 12: case 19:
        c.y=(off==12u) ? 2 : 1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 14: case 21: {
        uint16_t zp=(off==14u) ? 0x2018 : 0x201a;
        if (!theron_v1_scene_cold_bus_read(b,zp,&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(zp+1u),&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 16: case 23:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(field+(off==23u)),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 26: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=copy; n=7; break;
    }
    case 29: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=jp ? 0x5cae : 0x5c2c; n=7; break;
    }
    case 32:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
static TheronV1LoadedEntryResult loaded_loop_selected_service_call(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5a6a : 0x59e8, target=jp ? 0x5cae : 0x5c2c;
    uint8_t code[]={0x20,(uint8_t)target,(uint8_t)(target>>8),0xa0,0x01,0xb1,0x18};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        cpu->pc!=base || !dir_frame(b,cpu->sp,0,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,6,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint16_t ret=(uint16_t)(c.pc+2u);
    if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return THERON_LOADED_ENTRY_INVALID;
    c.pc=target; *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
}
/* Dispatch the next live record after the selected graphics service. */
static TheronV1LoadedEntryResult loaded_loop_selected_dispatch(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5a6d : 0x59eb;
    uint16_t first=jp ? 0x5a95 : 0x5a13, second=jp ? 0x5abf : 0x5a3d;
    uint16_t resume=jp ? 0x59d2 : 0x5950;
    uint8_t code[]={0xa0,0x01,0xb1,0x18,0x29,0x0f,0xc9,0x00,0xd0,0x05,
        0x20,(uint8_t)first,(uint8_t)(first>>8),0x80,0x07,0xc9,0x01,0xd0,0x09,
        0x20,(uint8_t)second,(uint8_t)(second>>8),0x1a,0xf0,0x03,
        0x4c,(uint8_t)resume,(uint8_t)(resume>>8),0xa9,0xff,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,6,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch((uint16_t)(c.pc-base)) {
    case 0: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 2:
        G(theron_v1_scene_cold_bus_read(b,0x2018,&lo) &&
          theron_v1_scene_cold_bus_read(b,0x2019,&hi) &&
          theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 4: c.a&=0x0f; nz(&c,c.a); c.pc+=2; n=2; break;
    case 6: case 15: compare(&c,code[(uint16_t)(c.pc-base)+1u]); c.pc+=2; n=2; break;
    case 8: case 17:
        c.pc+=(c.p&2u) ? 2u : (c.pc==base+8u ? 7u : 11u);
        n=(c.p&2u) ? 2 : 4; break;
    case 10: case 19: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(c.pc==base+10u ? first : second); n=7; break;
    }
    case 13: c.pc+=9; n=4; break;
    case 22: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 23: c.pc+=(c.p&2u) ? 5u : 2u; n=(c.p&2u) ? 4 : 2; break;
    case 25: c.pc=resume; n=4; break;
    case 28: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 30: G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
#undef G
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Save the current list pointer around the selected record operation. */
static TheronV1LoadedEntryResult loaded_loop_selected_record_call(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5a95 : 0x5a13, target=jp ? 0x5aae : 0x5a2c;
    uint16_t scan=jp ? 0x5df3 : 0x5d71;
    uint8_t code[]={0xa5,0x1a,0x48,0xa5,0x1b,0x48,0x20,(uint8_t)target,(uint8_t)(target>>8),
        0x20,(uint8_t)scan,(uint8_t)(scan>>8),0xa0,0x03,0xb1,0x1a,0x7a,0x84,0x1b,0x7a,0x84,0x1a,0x44,0x08,0x60};
    unsigned off=cpu ? (uint16_t)(cpu->pc-base) : 0u;
    unsigned saved=off<=2u ? 0u : off<=5u ? 1u : off<=16u ? 2u : off<=19u ? 1u : 0u;
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,saved,jp ? 0x5a79 : 0x59f7) ||
        !dir_frame(b,cpu->sp,saved+2u,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,saved+8u,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch((uint16_t)(c.pc-base)) {
    case 0: case 3:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|code[(uint16_t)(c.pc-base)+1u]),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: case 5:
        if (!push(b,&c,c.a)) return THERON_LOADED_ENTRY_INVALID;
        ++c.pc; n=3; break;
    case 6: case 9: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=c.pc==base+6u ? target : scan; n=7; break;
    }
    case 12: c.y=3; nz(&c,c.y); c.pc+=2; n=2; break;
    case 14: {
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(b,0x201a,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x201b,&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 16: case 19:
        if (!dir_pop(b,&c,&c.y)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.y); ++c.pc; n=4; break;
    case 17: case 20:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|code[(uint16_t)(c.pc-base)+1u]),c.y))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 22: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)(c.pc+10u); n=8; break;
    }
    case 24: {
        uint8_t lo,hi;
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Read the pointer and the record word through their source subroutines. */
static TheronV1LoadedEntryResult loaded_loop_selected_record_read(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5aae : 0x5a2c, decode=jp ? 0x5b86 : 0x5b04;
    uint16_t read=jp ? 0x5b74 : 0x5af2;
    uint8_t code[]={0x20,(uint8_t)decode,(uint8_t)(decode>>8),0x20,(uint8_t)read,(uint8_t)(read>>8),0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x5a9d : 0x5a1b) ||
        !dir_frame(b,cpu->sp,4,jp ? 0x5a79 : 0x59f7) ||
        !dir_frame(b,cpu->sp,6,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,12,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch((uint16_t)(c.pc-base)) {
    case 0: case 3: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=c.pc==base ? decode : read; n=7; break;
    }
    case 6: {
        uint8_t lo,hi;
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Return the selected list's byte result through its source helper. */
static TheronV1LoadedEntryResult loaded_loop_selected_result(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x5ab5 : 0x5a33, target=jp ? 0x5d41 : 0x5cbf;
    uint8_t code[]={0xc9,0x00,0xf0,0x04,0x20,(uint8_t)target,(uint8_t)(target>>8),0x60,0x3a,0x60};
    if (!loaded_loop_mapping(b) || !cpu || !cycles || (cpu->p&0x28u) ||
        !dir_frame(b,cpu->sp,0,jp ? 0x5aac : 0x5a2a) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x5a79 : 0x59f7) ||
        !dir_frame(b,cpu->sp,4,jp ? 0x578a : 0x5710) ||
        !loaded_loop_outer(b,cpu->sp,10,jp ? 0x5729 : 0x56af) ||
        !loaded_cd_code_matches(b,base,code,sizeof code)) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch((uint16_t)(c.pc-base)) {
    case 0: compare(&c,0); c.pc+=2; n=2; break;
    case 2: c.pc+=(c.p&2u) ? 6u : 2u; n=(c.p&2u) ? 4 : 2; break;
    case 4: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=target; n=7; break;
    }
    case 7: case 9:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 8: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* $7E37 (US) / $7E39 (JP) clears the result byte and builds the
 * source's BM_READ request. The nested helper computes the live offset.
 * Return to the timed caller at the service JSR, without projecting it. */
static TheronV1LoadedEntryResult loaded_stage_backup_request(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[5]!=0x6a || b->mpr[6]!=0x6b || b->mpr[7]!=0)
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t first;
    if (!theron_v1_scene_cold_bus_read(b,0x7e37,&first)) return THERON_LOADED_ENTRY_INVALID;
    bool jp=first!=0x9c;
    if (b->mpr[4]!=0x69) return THERON_LOADED_ENTRY_INVALID;
    uint16_t entry=jp ? 0x7e39 : 0x7e37, request=jp ? 0x7ce3 : 0x7ce1;
    uint16_t helper=jp ? 0x7dbf : 0x7dbd;
    static const uint8_t caller[]={0x9c,0x80,0x27,0x20,0,0x7c,0xad,0,0x7e,
        0xd0,0x01,0x60,0xa9,0xff,0x8d,0x80,0x27,0x60};
    static const uint8_t setup[]={0xa9,0,0x85,0xf8,0xa9,0x7c,0x85,0xf9,
        0xa9,0x4b,0x85,0xfa,0xa9,0x7e,0x85,0xfb,0xa9,0x88,0x85,0xfc,
        0xa9,0,0x85,0xfd,0x20,0,0x7d,0x20,0x4e,0xe0};
    static const uint8_t work[]={0x64,0xfe,0x64,0xff,0xae,0x8c,0x27,0xf0,0x10,
        0x18,0xa5,0xfe,0x69,0x88,0x85,0xfe,0xa5,0xff,0x69,0x00,0x85,0xff,
        0xca,0xd0,0xf0,0x60};
    static const uint8_t result[]={0xc9,0x00,0xf0,0x1a,0xa9,0,0x85,0xf8,
        0xa9,0x7c,0x85,0xf9,0x20,0x54,0xe0};
    uint8_t v;
    for (unsigned i=0;i<sizeof result;i++) {
        uint8_t want=i==5 ? (uint8_t)(request-0x6fu) : result[i];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(request+30u+i),&v) || v!=want)
            return THERON_LOADED_ENTRY_INVALID;
    }
    for (unsigned i=0;i<sizeof caller;i++) {
        uint8_t want=i==4 ? (uint8_t)request : i==7 ? (uint8_t)(entry+18u) : caller[i];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(entry+i),&v) || v!=want)
            return THERON_LOADED_ENTRY_INVALID;
    }
    static const uint8_t success[]={0x18,0x60};
    for (unsigned i=0;i<sizeof success;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(request+60u+i),&v) || v!=success[i])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof setup;i++) {
        uint8_t want=i==1 ? (uint8_t)(request-0x6fu) : i==9 ? (uint8_t)(entry+18u) :
            i==25 ? (uint8_t)helper : setup[i];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(request+i),&v) || v!=want)
            return THERON_LOADED_ENTRY_INVALID;
    }
    for (unsigned i=0;i<sizeof work;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(helper+i),&v) || v!=work[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    bool inside=c.pc>=helper && c.pc<=helper+25u;
    bool setup_pc=(c.pc>=request && c.pc<request+45u) ||
        c.pc==request+60u || c.pc==request+61u;
    if (!inside && !setup_pc && c.pc!=entry && c.pc!=entry+3u &&
        c.pc!=entry+6u && c.pc!=entry+9u && c.pc!=entry+11u &&
        c.pc!=entry+12u && c.pc!=entry+14u && c.pc!=entry+17u)
        return THERON_LOADED_ENTRY_INVALID;
    unsigned depth=inside ? 4u : setup_pc ? 2u : 0u;
    if ((inside && !dir_frame(b,c.sp,0,(uint16_t)(request+26u))) ||
        ((inside || setup_pc) && !dir_frame(b,c.sp,inside ? 2u : 0u,(uint16_t)(entry+5u))) ||
        !dir_frame(b,c.sp,depth,0x432a) || !dir_frame(b,c.sp,depth+2u,0xba6c) ||
        !dir_frame(b,c.sp,depth+4u,0x42bc) || !dir_frame(b,c.sp,depth+6u,0x429c) ||
        !dir_frame(b,c.sp,depth+8u,0x4d60))
        return THERON_LOADED_ENTRY_INVALID;
    unsigned n=0;
    if (c.pc==entry) {
        if (!theron_v1_scene_cold_bus_write(b,0x2780,0)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5;
    } else if (c.pc==entry+3u) {
        if (!push(b,&c,(uint8_t)((entry+5u)>>8)) || !push(b,&c,(uint8_t)(entry+5u)))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=request; n=7;
    } else if (!setup_pc && !inside) {
        unsigned off=(uint16_t)(c.pc-entry);
        if (off==6u) {
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(entry+18u),&c.a))
                return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a); c.pc+=3; n=5;
        } else if (off==9u) {
            c.pc=(uint16_t)(entry+((c.p&2u) ? 11u : 12u)); n=(c.p&2u) ? 2 : 4;
        } else if (off==12u) { c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; }
        else if (off==14u) {
            if (!theron_v1_scene_cold_bus_write(b,0x2780,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc+=3; n=5;
        } else {
            if (!dir_frame(b,c.sp,0,0x432a)) return THERON_LOADED_ENTRY_INVALID;
            c.sp=(uint8_t)(c.sp+2u); c.pc=0x432b; n=7;
        }
    } else if (setup_pc) {
        unsigned off=(uint16_t)(c.pc-request);
        if (off<=22u && !(off&3u)) {
            static const uint8_t values[]={0,0x7c,0x4b,0x7e,0x88,0};
            c.a=off==0 ? (uint8_t)(request-0x6fu) :
                off==8u ? (uint8_t)(entry+18u) : values[off/4u];
            nz(&c,c.a); c.pc+=2; n=2;
        } else if (off<=22u && (off&3u)==2u) {
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x20f8u+off/4u),c.a))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=4;
        } else if (off==24u) {
            if (!push(b,&c,(uint8_t)((request+26u)>>8)) || !push(b,&c,(uint8_t)(request+26u)))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=helper; n=7;
        } else if (off==27u || off==42u) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=off==27u ? 0xe04e : 0xe054; n=7;
        } else if (off==30u) {
            compare(&c,0); c.pc+=2; n=2;
        } else if (off==32u) {
            c.pc=(uint16_t)(request+((c.p&2u) ? 60u : 34u)); n=(c.p&2u) ? 4 : 2;
        } else if (off==34u || off==38u) {
            c.a=off==34u ? (uint8_t)(request-0x6fu) : 0x7c;
            nz(&c,c.a); c.pc+=2; n=2;
        } else if (off==36u || off==40u) {
            if (!theron_v1_scene_cold_bus_write(b,off==36u ? 0x20f8 : 0x20f9,c.a))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=4;
        } else if (off==60u) { c.p&=(uint8_t)~1u; ++c.pc; n=2; }
        else if (off==61u) { c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(entry+6u); n=7; }
        else return THERON_LOADED_ENTRY_INVALID;
    } else {
        unsigned off=(uint16_t)(c.pc-helper);
        switch (off) {
        case 0: case 2:
            if (!theron_v1_scene_cold_bus_write(b,off ? 0x20ff : 0x20fe,0))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=4; break;
        case 4:
            if (!theron_v1_scene_cold_bus_read(b,0x278c,&c.x)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.x); c.pc+=3; n=5; break;
        case 7: c.pc=(uint16_t)(helper+((c.p&2u) ? 25u : 9u)); n=(c.p&2u) ? 4 : 2; break;
        case 9: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 10: case 16:
            if (!theron_v1_scene_cold_bus_read(b,off==10 ? 0x20fe : 0x20ff,&c.a))
                return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 12: case 18: adc(&c,off==12 ? 0x88 : 0); c.pc+=2; n=2; break;
        case 14: case 20:
            if (!theron_v1_scene_cold_bus_write(b,off==14 ? 0x20fe : 0x20ff,c.a))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=4; break;
        case 22: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 23: c.pc=(uint16_t)(helper+((c.p&2u) ? 25u : 9u)); n=(c.p&2u) ? 2 : 4; break;
        case 25:
            c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(request+27u); n=7; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Track 02 $7D74 US / $7D76 JP. The source patches the operands of
 * its forward TII from the selected 0x88-byte slot. Keep those operands
 * in the live mapped code and execute the transfer in source order. */
/* The directory is called either by the stage trampoline or by the
 * panel poll's JSR. The saved stream pointer below $432A is live data. */
static bool loaded_panel_root(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    return dir_frame(b,sp,off,0x432a) && dir_frame(b,sp,off+4u,0x42bc) &&
        dir_frame(b,sp,off+6u,0x429c) &&
        theron_v1_native_stage_root_frame(b,sp,off+4u);
}
static bool loaded_panel_directory_caller(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off,bool jp)
{
    return loaded_panel_root(b,sp,off) ||
        (dir_frame(b,sp,off,jp ? 0x7598 : 0x7596) &&
         loaded_panel_root(b,sp,off+2u));
}

static TheronV1LoadedEntryResult loaded_stage_panel_slots(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    if (!theron_v1_scene_cold_bus_read(b,0x7c80,&v)) return THERON_LOADED_ENTRY_INVALID;
    bool jp=v==0xad;
    uint16_t base=jp ? 0x7d76 : 0x7d74;
    static const uint8_t code[]={0xa9,0x49,0x85,0,0xa9,0x7e,0x85,1,0xae,0x8c,0x27,
        0xf0,0x10,0x18,0xa5,0,0x69,0x88,0x85,0,0xa5,1,0x69,0,0x85,1,
        0xca,0xd0,0xf0,0xa5,0,0x8d,0xad,0x7d,0x8d,0xaf,0x7d,0xa5,1,
        0x8d,0xae,0x7d,0x8d,0xb0,0x7d,0xee,0xaf,0x7d,0xd0,3,
        0xee,0xb0,0x7d,0x62,0x92,0,0x73,0x49,0x7e,0x4a,0x7e,0x87,0,
        0xad,0x8d,0x27,0xf0,4,0xa9,0x80,0x92,0,0x60};
    for (unsigned i=0;i<sizeof code;i++) {
        if (i>=57u && i<=60u) continue; /* live TII operands */
        uint8_t want=code[i];
        if (jp && i==1u) want=0x4b;
        if (jp && (i==32u || i==35u || i==40u || i==43u || i==46u || i==51u))
            want+=2u;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=want)
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    if (!dir_frame(b,c.sp,0,jp ? 0x7d51 : 0x7d4f) ||
        !dir_frame(b,c.sp,2,jp ? 0x7cd9 : 0x7cd7) ||
        !loaded_panel_directory_caller(b,c.sp,4,jp)) return THERON_LOADED_ENTRY_INVALID;
    unsigned off=(uint16_t)(c.pc-base),n=0;
    switch (off) {
    case 0: c.a=jp ? 0x4b : 0x49; nz(&c,c.a); c.pc+=2; n=2; break;
    case 4: c.a=0x7e; nz(&c,c.a); c.pc+=2; n=2; break;
    case 2: case 6: case 18: case 24:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|((off==6 || off==24) ? 1u : 0u)),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 8:
        if (!theron_v1_scene_cold_bus_read(b,0x278c,&c.x) || c.x>17u)
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.x); c.pc+=3; n=5; break;
    case 11: c.pc=(uint16_t)(base+((c.p&2u) ? 29u : 13u)); n=(c.p&2u) ? 4 : 2; break;
    case 13: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 14: case 20: case 29: case 37:
        if (!theron_v1_scene_cold_bus_read(b,(off==20 || off==37) ? 0x2001 : 0x2000,&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 16: case 22: adc(&c,off==16 ? 0x88 : 0); c.pc+=2; n=2; break;
    case 26: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 27: c.pc=(uint16_t)(base+((c.p&2u) ? 29u : 13u)); n=(c.p&2u) ? 2 : 4; break;
    case 31: case 34: case 39: case 42: {
        static const uint8_t dest[]={0xad,0xaf,0xae,0xb0};
        unsigned k=off==31 ? 0 : off==34 ? 1 : off==39 ? 2 : 3;
        uint16_t at=(uint16_t)(0x7d00u+dest[k]+(jp ? 2u : 0u));
        if (!theron_v1_scene_cold_bus_write(b,at,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    }
    case 45: case 50: {
        uint16_t at=(uint16_t)(0x7dafu+(jp ? 2u : 0u)+(off==50 ? 1u : 0u));
        if (!theron_v1_scene_cold_bus_read(b,at,&v)) return THERON_LOADED_ENTRY_INVALID;
        ++v;
        if (!theron_v1_scene_cold_bus_write(b,at,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=3; n=7; break;
    }
    case 48: c.pc=(uint16_t)(base+((c.p&2u) ? 50u : 53u)); n=(c.p&2u) ? 2 : 4; break;
    case 53: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
    case 54: case 70: {
        if (!theron_v1_scene_cold_bus_read(b,0x2000,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x2001,&hi)) return THERON_LOADED_ENTRY_INVALID;
        uint16_t at=(uint16_t)(lo|((uint16_t)hi<<8));
        if (at<(jp ? 0x7e4b : 0x7e49) || at>0x8778 ||
            !theron_v1_scene_cold_bus_write(b,at,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=7; break;
    }
    case 56: {
        uint8_t bytes[6];
        for (unsigned j=0;j<6;j++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+57u+j),&bytes[j]))
                return THERON_LOADED_ENTRY_INVALID;
        uint16_t src=(uint16_t)(bytes[0]|((uint16_t)bytes[1]<<8));
        uint16_t dst=(uint16_t)(bytes[2]|((uint16_t)bytes[3]<<8));
        if (src<(jp ? 0x7e4b : 0x7e49) || src>0x8778 ||
            dst!=(uint16_t)(src+1u) || bytes[4]!=0x87 || bytes[5]!=0)
            return THERON_LOADED_ENTRY_INVALID;
        for (unsigned j=0;j<0x87u;j++) {
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(src+j),&v) ||
                !theron_v1_scene_cold_bus_write(b,(uint16_t)(dst+j),v))
                return THERON_LOADED_ENTRY_INVALID;
        }
        c.pc+=7; n=17+6*0x87; break;
    }
    case 63:
        if (!theron_v1_scene_cold_bus_read(b,0x278d,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 66: c.pc=(uint16_t)(base+((c.p&2u) ? 72u : 68u)); n=(c.p&2u) ? 4 : 2; break;
    case 68: c.a=0x80; nz(&c,c.a); c.pc+=2; n=2; break;
    case 72:
        c.sp=(uint8_t)(c.sp+2u); c.pc=jp ? 0x7d52 : 0x7d50; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* $75B0/$75B2 resets the seven panel flags while preserving A on the
 * source stack. $75B7/$75B9 is the alternate set-to-one entry. */
static TheronV1LoadedEntryResult loaded_stage_panel_flags(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi;
    if (!theron_v1_scene_cold_bus_read(b,0x7c80,&v)) return THERON_LOADED_ENTRY_INVALID;
    bool jp=v==0xad;
    uint16_t base=jp ? 0x75b2 : 0x75b0;
    static const uint8_t code[]={0x48,0xa2,1,0xa9,0,0x80,5,0x48,0xa2,1,0xa9,1,
        0x9d,0x80,0x27,0xe8,0xe0,8,0xd0,0xf8,0x68,0x60};
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base);
    bool saved=off!=0u && off!=7u && off!=21u;
    unsigned depth=saved ? 1u : 0u;
    bool clear_path=off<7u || off>=12u;
    bool set_path=off>=7u;
    bool directory_call=(clear_path &&
        (dir_frame(b,c.sp,depth,jp ? 0x7c8a : 0x7c88) ||
         dir_frame(b,c.sp,depth,jp ? 0x7cdc : 0x7cda))) ||
        (set_path && dir_frame(b,c.sp,depth,jp ? 0x7c93 : 0x7c91));
    bool poll_call=set_path && dir_frame(b,c.sp,depth,jp ? 0x759a : 0x7598);
    if (!((directory_call && loaded_panel_directory_caller(b,c.sp,depth+2u,jp)) ||
          (poll_call && loaded_panel_root(b,c.sp,depth+2u))))
        return THERON_LOADED_ENTRY_INVALID;
    unsigned n=0;
    switch (off) {
    case 0: case 7:
        if (!push(b,&c,c.a)) return THERON_LOADED_ENTRY_INVALID;
        ++c.pc; n=3; break;
    case 1: case 8: c.x=1; nz(&c,c.x); c.pc+=2; n=2; break;
    case 3: case 10: c.a=off==3 ? 0 : 1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 5: c.pc=base+12u; n=4; break;
    case 12:
        if (c.x<1 || c.x>7 || !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2780u+c.x),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 15: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 16: c.p=(uint8_t)((c.p&~1u)|(c.x>=8 ? 1u : 0u));
        nz(&c,(uint8_t)(c.x-8u)); c.pc+=2; n=2; break;
    case 18: c.pc=(uint16_t)(base+((c.p&2u) ? 20u : 12u)); n=(c.p&2u) ? 2 : 4; break;
    case 20:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        ++c.sp; nz(&c,c.a); ++c.pc; n=4; break;
    case 21:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
            return THERON_LOADED_ENTRY_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* Track 02 game panel. The zero-state path calls the source's backup
 * directory setup before the panel renderer. US uses $7C7E/$7D1F, JP
 * $7C80/$7D21. The service and caller retain their actual stack frames. */
static TheronV1LoadedEntryResult loaded_stage_panel_directory(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,0x7c80,&v)) return THERON_LOADED_ENTRY_INVALID;
    /* The indexed source operand at $7C80 is $89 in US, $AD in JP. */
    bool jp=v==0xad;
    uint16_t entry=jp ? 0x7c80 : 0x7c7e, sub=jp ? 0x7d21 : 0x7d1f;
    static const uint8_t branch[]={0xad,0x89,0x27,0xf0,0x53,0x20,0,0x7c,0x20,0xb2,0x75};
    static const uint8_t setup[]={0xa9,0,0x85,0xf8,0xa9,0x7c,0x85,0xf9,
        0xa9,0,0x85,0xfa,0xa9,0x7e,0x85,0xfb,0xa9,0x99,0x85,0xfc,
        0xa9,1,0x85,0xfd,0xa9,0,0x85,0xfe,0xa9,0,0x85,0xff,
        0x20,0x4e,0xe0,0xa9,0,0x85,0xf8,0xa9,0x7c,0x85,0xf9,
        0x20,0x54,0xe0,0x20,0,0x7d,0xa9,0,0x85,0xf8,0xa9,0x7c,0x85,0xf9,
        0xa9,0,0x85,0xfa,0xa9,0x7e,0x85,0xfb,0xa9,0x99,0x85,0xfc,
        0xa9,1,0x85,0xfd,0xa9,0,0x85,0xfe,0xa9,0,0x85,0xff,
        0x20,0x51,0xe0,0x60};
    for (unsigned i=0;i<sizeof branch;i++) {
        uint8_t want=i==6 ? (uint8_t)(jp ? 0xe3 : 0xe1) :
            i==9 ? (uint8_t)(jp ? 0xb2 : 0xb0) : branch[i];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(entry+i),&v) || v!=want)
            return THERON_LOADED_ENTRY_INVALID;
    }
    static const uint8_t call[]={0x44,0x47}; /* BSR to the regional initializer. */
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(entry+88u+i),&v) || v!=call[i])
            return THERON_LOADED_ENTRY_INVALID;
    static const uint8_t finish[]={0x20,0xb0,0x75,0xa9,1,0x8d,0x81,0x27,0x60};
    for (unsigned i=0;i<sizeof finish;i++) {
        uint8_t want=i==1 ? (uint8_t)(jp ? 0xb2 : 0xb0) : finish[i];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(entry+90u+i),&v) || v!=want)
            return THERON_LOADED_ENTRY_INVALID;
    }
    for (unsigned i=0;i<sizeof setup;i++) {
        uint8_t want=i==1 || i==36 || i==50 ? (uint8_t)(jp ? 0x74 : 0x72) :
            i==9 || i==58 ? (uint8_t)(jp ? 0x4b : 0x49) :
            i==47 ? (uint8_t)(jp ? 0x76 : 0x74) : setup[i];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(sub+i),&v) || v!=want)
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    bool inside=c.pc>=sub && c.pc<=sub+84u;
    bool nested=inside && c.pc>=sub+49u &&
        dir_frame(b,c.sp,0,jp ? 0x7d1c : 0x7d1a) &&
        dir_frame(b,c.sp,2,jp ? 0x7c87 : 0x7c85);
    unsigned depth=nested ? 4u : inside ? 2u : 0u;
    if ((!inside && c.pc!=entry && c.pc!=entry+3u && c.pc!=entry+88u &&
         c.pc!=entry+90u && c.pc!=entry+93u && c.pc!=entry+95u && c.pc!=entry+98u) ||
        (nested && !dir_frame(b,c.sp,2,jp ? 0x7c87 : 0x7c85)) ||
        (inside && !nested && !dir_frame(b,c.sp,0,(uint16_t)(entry+89u))) ||
        !loaded_panel_directory_caller(b,c.sp,depth,jp))
        return THERON_LOADED_ENTRY_INVALID;
    unsigned n=0;
    if (!inside) {
        if (c.pc==entry) {
            if (!theron_v1_scene_cold_bus_read(b,0x2789,&c.a)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a); c.pc+=3; n=5;
        } else if (c.pc==entry+3u) {
            c.pc=(uint16_t)(entry+((c.p&2u) ? 88u : 5u)); n=(c.p&2u) ? 4 : 2;
        } else if (c.pc==entry+90u) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=jp ? 0x75b2 : 0x75b0; n=7;
        } else if (c.pc==entry+93u) { c.a=1; nz(&c,c.a); c.pc+=2; n=2; }
        else if (c.pc==entry+95u) {
            if (!theron_v1_scene_cold_bus_write(b,0x2781,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc+=3; n=5;
        } else if (c.pc==entry+98u) {
            uint8_t lo,hi;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
                return THERON_LOADED_ENTRY_INVALID;
            c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        } else {
            if (!push(b,&c,(uint8_t)((entry+89u)>>8)) || !push(b,&c,(uint8_t)(entry+89u)))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=sub; n=8; /* BSR */
        }
    } else {
        unsigned off=(uint16_t)(c.pc-sub);
        if (off<=30u && !(off&3u)) {
            static const uint8_t vals[]={0,0x7c,0,0x7e,0x99,1,0,0};
            c.a=off==0 ? (uint8_t)(jp ? 0x74 : 0x72) :
                off==8 ? (uint8_t)(jp ? 0x4b : 0x49) : vals[off/4u];
            nz(&c,c.a); c.pc+=2; n=2;
        } else if (off<=30u && (off&3u)==2u) {
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x20f8u+off/4u),c.a))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=4;
        } else if (off==32u) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=0xe04e; n=7;
        } else if (off==35u || off==39u) {
            c.a=off==35u ? (uint8_t)(jp ? 0x74 : 0x72) : 0x7c;
            nz(&c,c.a); c.pc+=2; n=2;
        } else if (off==37u || off==41u) {
            if (!theron_v1_scene_cold_bus_write(b,off==37u ? 0x20f8 : 0x20f9,c.a))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=4;
        } else if (off==43u) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=0xe054; n=7;
        } else if (off==46u) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=jp ? 0x7d76 : 0x7d74; n=7;
        } else if (off>=49u && off<=79u && ((off-49u)&3u)==0) {
            unsigned k=(off-49u)/4u;
            static const uint8_t vals[]={0,0x7c,0,0x7e,0x99,1,0,0};
            c.a=k==0 ? (uint8_t)(jp ? 0x74 : 0x72) :
                k==2 ? (uint8_t)(jp ? 0x4b : 0x49) : vals[k];
            nz(&c,c.a); c.pc+=2; n=2;
        } else if (off>=51u && off<=81u && ((off-49u)&3u)==2) {
            unsigned k=(off-49u)/4u;
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x20f8u+k),c.a))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=4;
        } else if (off==81u) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=0xe051; n=7;
        } else if (off==84u) {
            uint8_t lo,hi;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
                return THERON_LOADED_ENTRY_INVALID;
            c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        } else return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* Nonempty panel directory. The initializer shares the source scaling loop
 * and the final slot writer with the empty-directory path. Services retain
 * their real JSR frames and are dispatched by the boot bridge. */
static TheronV1LoadedEntryResult loaded_stage_panel_nonempty(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,0x7c80,&v)) return THERON_LOADED_ENTRY_INVALID;
    bool jp=v==0xad;
    uint16_t entry=jp ? 0x7c80 : 0x7c7e, request=jp ? 0x7ce3 : 0x7ce1;
    uint16_t helper=jp ? 0x7dbf : 0x7dbd;
    const uint8_t directory[]={
        0xad,0x89,0x27,0xf0,0x53,0x20,(jp ? 0xe3 : 0xe1),0x7c,
        0x20,(jp ? 0xb2 : 0xb0),0x75,0xad,(jp ? 0x4b : 0x49),0x7e,0x4a,0x90,
        0x41,0x20,(jp ? 0xb9 : 0xb7),0x75,0x9c,0x87,0x27,0xc2,
        0xa2,0x02,0x8e,0x81,0x27,0x4a,0x90,0x04,
        0x8e,0x84,0x27,0xc8,0x4a,0x90,0x04,0x8e,
        0x82,0x27,0xc8,0x4a,0x90,0x04,0x8e,0x85,
        0x27,0xc8,0x4a,0x90,0x04,0x8e,0x86,0x27,
        0xc8,0x4a,0x90,0x04,0x8e,0x83,0x27,0xc8,
        0xc0,0x05,0xd0,0x0d,0xa2,0x01,0x8e,0x87,
        0x27,0x4a,0x90,0x05,0xa2,0x02,0x8e,0x87,
        0x27,0x60,0xa9,0x01,0x8d,0x81,0x27,0x60,
        0x44,0x47,0x20,(jp ? 0xb2 : 0xb0),0x75,0xa9,0x01,0x8d,
        0x81,0x27,
    };
    const uint8_t init[]={
        0xa9,(jp ? 0x74 : 0x72),0x85,0xf8,0xa9,0x7c,0x85,0xf9,
        0xa9,(jp ? 0x4b : 0x49),0x85,0xfa,0xa9,0x7e,0x85,0xfb,
        0xa9,0x88,0x85,0xfc,0xa9,0x00,0x85,0xfd,
        0x20,(jp ? 0xbf : 0xbd),0x7d,0x20,0x4e,0xe0,0xc9,0x00,
        0xf0,0x1a,0xa9,(jp ? 0x74 : 0x72),0x85,0xf8,0xa9,0x7c,
        0x85,0xf9,0x20,0x54,0xe0,0x9c,(jp ? 0x4b : 0x49),0x7e,
        0x73,(jp ? 0x4b : 0x49),0x7e,(jp ? 0x4c : 0x4a),0x7e,0x98,0x01,0x20,
        (jp ? 0x52 : 0x50),0x7d,0x38,0x60,0x18,0x60,
    };
    const uint8_t scale[]={
        0x64,0xfe,0x64,0xff,0xae,0x8c,0x27,0xf0,
        0x10,0x18,0xa5,0xfe,0x69,0x88,0x85,0xfe,
        0xa5,0xff,0x69,0x00,0x85,0xff,0xca,0xd0,
        0xf0,0x60,
    };

    const uint8_t *codes[]={directory,init,scale};
    const uint16_t bases[]={entry,request,helper};
    const unsigned sizes[]={sizeof directory,sizeof init,sizeof scale};
    for (unsigned k=0;k<3;k++) for (unsigned i=0;i<sizes[k];i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(bases[k]+i),&v) ||
            v!=codes[k][i]) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    bool init_pc=c.pc>=request && c.pc<=request+61u;
    bool scale_pc=c.pc>=helper && c.pc<=helper+25u;
    unsigned depth=scale_pc ? 4u : init_pc ? 2u : 0u;
    if ((scale_pc && !dir_frame(b,c.sp,0,(uint16_t)(request+26u))) ||
        ((scale_pc || init_pc) && !dir_frame(b,c.sp,scale_pc ? 2u : 0u,(uint16_t)(entry+7u))) ||
        !loaded_panel_directory_caller(b,c.sp,depth,jp))
        return THERON_LOADED_ENTRY_INVALID;
    unsigned n=0, off=(uint16_t)(c.pc-entry);
    if (init_pc) {
        off=(uint16_t)(c.pc-request);
        if (off<=22u && !(off&3u)) {
            static const uint8_t vals[]={0,0x7c,0,0x7e,0x88,0};
            c.a=off==0 ? (uint8_t)(jp ? 0x74 : 0x72) : off==8 ? (uint8_t)(jp ? 0x4b : 0x49) : vals[off/4u];
            nz(&c,c.a); c.pc+=2; n=2;
        } else if (off<=22u && (off&3u)==2u) {
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x20f8u+off/4u),c.a))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=4;
        } else if (off==24u || off==27u || off==42u || off==55u) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=off==24u ? helper : off==27u ? 0xe04e : off==42u ? 0xe054 :
                (uint16_t)(jp ? 0x7d52 : 0x7d50);
            n=7;
        } else if (off==30u) { compare(&c,0); c.pc+=2; n=2; }
        else if (off==32u) { c.pc=(uint16_t)(request+((c.p&2u) ? 60u : 34u)); n=(c.p&2u) ? 4 : 2; }
        else if (off==34u || off==38u) {
            c.a=off==34u ? (uint8_t)(jp ? 0x74 : 0x72) : 0x7c; nz(&c,c.a); c.pc+=2; n=2;
        } else if (off==36u || off==40u) {
            if (!theron_v1_scene_cold_bus_write(b,off==36u ? 0x20f8 : 0x20f9,c.a))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=4;
        } else if (off==45u) {
            if (!theron_v1_scene_cold_bus_write(b,jp ? 0x7e4b : 0x7e49,0))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc+=3; n=5;
        } else if (off==48u) {
            uint16_t src=jp ? 0x7e4b : 0x7e49;
            if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x))
                return THERON_LOADED_ENTRY_INVALID;
            c.sp=(uint8_t)(c.sp+3u);
            for (unsigned i=0;i<0x198u;i++) {
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(src+i),&v) ||
                    !theron_v1_scene_cold_bus_write(b,(uint16_t)(src+i+1u),v))
                    return THERON_LOADED_ENTRY_INVALID;
            }
            c.pc+=7; n=17+6*0x198;
        } else if (off==58u || off==60u) {
            if (off==58u) c.p|=1u; else c.p&=(uint8_t)~1u;
            ++c.pc; n=2;
        } else if (off==59u || off==61u) {
            uint8_t lo,hi;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
                return THERON_LOADED_ENTRY_INVALID;
            c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        } else return THERON_LOADED_ENTRY_INVALID;
    } else if (scale_pc) {
        off=(uint16_t)(c.pc-helper);
        switch (off) {
        case 0: case 2:
            if (!theron_v1_scene_cold_bus_write(b,off ? 0x20ff : 0x20fe,0)) return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=4; break;
        case 4:
            if (!theron_v1_scene_cold_bus_read(b,0x278c,&c.x)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.x); c.pc+=3; n=5; break;
        case 7: c.pc=(uint16_t)(helper+((c.p&2u) ? 25u : 9u)); n=(c.p&2u) ? 4 : 2; break;
        case 9: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 10: case 16:
            if (!theron_v1_scene_cold_bus_read(b,off==10 ? 0x20fe : 0x20ff,&c.a)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 12: case 18: adc(&c,off==12 ? 0x88 : 0); c.pc+=2; n=2; break;
        case 14: case 20:
            if (!theron_v1_scene_cold_bus_write(b,off==14 ? 0x20fe : 0x20ff,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=4; break;
        case 22: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 23: c.pc=(uint16_t)(helper+((c.p&2u) ? 25u : 9u)); n=(c.p&2u) ? 2 : 4; break;
        case 25: c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(request+27u); n=7; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
    } else {
        switch (off) {
        case 5: case 8: case 17:
            if (!push(b,&c,(uint8_t)((c.pc+2u)>>8)) || !push(b,&c,(uint8_t)(c.pc+2u)))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=off==5 ? request : off==8 ? (uint16_t)(jp ? 0x75b2 : 0x75b0) : (uint16_t)(jp ? 0x75b9 : 0x75b7); n=7; break;
        case 11:
            if (!theron_v1_scene_cold_bus_read(b,jp ? 0x7e4b : 0x7e49,&c.a)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 14: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 15: c.pc=(uint16_t)(entry+((c.p&1u) ? 17u : 82u)); n=(c.p&1u) ? 2 : 4; break;
        case 20:
            if (!theron_v1_scene_cold_bus_write(b,0x2787,0)) return THERON_LOADED_ENTRY_INVALID;
            c.pc+=3; n=5; break;
        case 23: c.y=0; ++c.pc; n=2; break; /* CLY preserves flags */
        case 24: c.x=2; nz(&c,c.x); c.pc+=2; n=2; break;
        case 26: case 32: case 39: case 53: case 68: case 76: case 78:
            if (off==68 || off==76) { c.x=off==68 ? 1 : 2; nz(&c,c.x); c.pc+=2; n=2; break; }
            { uint16_t addr=off==26 ? 0x2781 : off==32 ? 0x2784 : off==39 ? 0x2782 :
                  off==53 ? 0x2786 : 0x2787;
              if (!theron_v1_scene_cold_bus_write(b,addr,c.x)) return THERON_LOADED_ENTRY_INVALID;
              c.pc+=3; n=5; } break;
        case 29: case 36: case 43: case 50: case 57: case 73:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 30: case 37: case 44: case 51: case 58: case 74: {
            unsigned dest=off==30 ? 36 : off==37 ? 43 : off==44 ? 50 : off==51 ? 57 : off==58 ? 64 : 81;
            c.pc=(uint16_t)(entry+((c.p&1u) ? off+2u : dest)); n=(c.p&1u) ? 2 : 4; break;
        }
        case 35: case 42: case 49: case 56: case 63: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 46: case 60:
            if (!theron_v1_scene_cold_bus_write(b,off==46 ? 0x2785 : 0x2783,c.y)) return THERON_LOADED_ENTRY_INVALID;
            c.pc+=3; n=5; break;
        case 64: c.p=(uint8_t)((c.p&~1u)|(c.y>=5 ? 1u : 0u)); nz(&c,(uint8_t)(c.y-5u)); c.pc+=2; n=2; break;
        case 66: c.pc=(uint16_t)(entry+((c.p&2u) ? 68u : 81u)); n=(c.p&2u) ? 2 : 4; break;
        case 70:
            if (!theron_v1_scene_cold_bus_write(b,0x2787,c.x)) return THERON_LOADED_ENTRY_INVALID;
            c.pc+=3; n=5; break;
        case 81: case 87: {
            uint8_t lo,hi;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
                return THERON_LOADED_ENTRY_INVALID;
            c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
        }
        case 82: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
        case 84:
            if (!theron_v1_scene_cold_bus_write(b,0x2781,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc+=3; n=5; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

static TheronV1LoadedEntryResult loaded_stage_panel_write(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x432a) ||
        !dir_frame(b,cpu->sp,4,0x42bc) || !dir_frame(b,cpu->sp,6,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,4))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,0x7c80,&v)) return THERON_LOADED_ENTRY_INVALID;
    bool jp=v==0xad;
    uint16_t base=jp ? 0x7de5 : 0x7de3;
    uint8_t code[]={0xad,0x8c,0x27,0x8d,jp ? 0x4b : 0x49,0x7e,
        0xa9,jp ? 0x74 : 0x72,0x85,0xf8,0xa9,0x7c,0x85,0xf9,
        0xa9,jp ? 0x4b : 0x49,0x85,0xfa,0xa9,0x7e,0x85,0xfb,
        0xa9,0x01,0x85,0xfc,0xa9,0x00,0x85,0xfd,
        0xa9,0x98,0x85,0xfe,0xa9,0x01,0x85,0xff,
        0x20,0x51,0xe0,0x60};
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=code[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base),n;
    if (off==0) {
        if (!theron_v1_scene_cold_bus_read(b,0x278c,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5;
    } else if (off==3) {
        if (!theron_v1_scene_cold_bus_write(b,jp ? 0x7e4b : 0x7e49,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5;
    } else if (off>=6u && off<=34u && ((off-6u)&3u)==0) {
        c.a=code[off+1u]; nz(&c,c.a); c.pc+=2; n=2;
    } else if (off>=8u && off<=36u && ((off-8u)&3u)==0) {
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x20f8u+(off-8u)/4u),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4;
    } else if (off==38u) {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0xe051; n=7;
    } else if (off==41u) {
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            lo!=0x2a || hi!=0x43) return THERON_LOADED_ENTRY_INVALID;
        c.sp+=2u; c.pc=0x432b; n=7;
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $6D89 sets the CDDA fade through the System Card, then returns
 * to the live $4328 caller. */
static TheronV1LoadedEntryResult loaded_stage_slot_fade(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa9,0x0c,0x20,0x2d,0xe0,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x432a) ||
        !dir_frame(b,cpu->sp,4,0x42bc) || !dir_frame(b,cpu->sp,6,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,4))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t v;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x6d89u+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x6d89: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x6d8b:
        if (!push(b,&c,0x6d) || !push(b,&c,0x8d)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0xe02d; n=7; break;
    case 0x6d8e: if (!pull_frame(b,&c,0x2a,0x43)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x432b; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $6DF5 indexes the live slot dispatch table. The preceding TII can
 * modify its entries, so both lookups read the mapped bus. */
static TheronV1LoadedEntryResult loaded_stage_slot_lookup(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0x8a,0x27,0xaa,0xbd,0x9d,0x6d,0xaa,
        0xbd,0x8e,0x6d,0xc9,0x01,0xf0,0x05,0x20,0x4b,0x75,0x80,0xb1,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x432a) ||
        !dir_frame(b,cpu->sp,4,0x42bc) || !dir_frame(b,cpu->sp,6,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,4))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t region;
    if (!theron_v1_scene_cold_bus_read(b,0x7c80,&region)) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t v,want=j==16u && region!=0xad ? 0x49 : code[j];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x6df5u+j),&v) || v!=want)
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x6df5:
        if (!theron_v1_scene_cold_bus_read(b,0x278a,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x6df8: case 0x6dfc: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x6df9: case 0x6dfd:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)((c.pc==0x6df9 ? 0x6d9du : 0x6d8eu)+c.x),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x6e00: compare(&c,1); c.pc+=2; n=2; break;
    case 0x6e02: c.pc=(uint16_t)((c.p&2u) ? 0x6e09 : 0x6e04);
        n=(c.p&2u) ? 4 : 2; break;
    case 0x6e09: if (!pull_frame(b,&c,0x2a,0x43)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x432b; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* The $6DCC input loop waits on the IRQ-owned VBlank byte. */
static TheronV1LoadedEntryResult loaded_stage_slot_wait(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,0x7c80,&v)) return THERON_LOADED_ENTRY_INVALID;
    uint16_t wait=v==0xad ? 0x754b : 0x7549;
    bool sub=cpu->pc>=wait && cpu->pc<=wait+8u;
    unsigned depth=sub ? 2u : 0u;
    if ((sub && !dir_frame(b,cpu->sp,0,0x6dce)) ||
        !dir_frame(b,cpu->sp,depth,0x432a) ||
        !dir_frame(b,cpu->sp,depth+4u,0x42bc) || !dir_frame(b,cpu->sp,depth+6u,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,depth+4u))
        return THERON_LOADED_ENTRY_INVALID;
    static const uint8_t delay[]={0x9c,0x33,0x3b,0xad,0x33,0x3b,0xf0,0xfb,0x60};
    for (unsigned j=0;j<sizeof delay;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(wait+j),&v) || v!=delay[j])
            return THERON_LOADED_ENTRY_INVALID;
    static const uint8_t call[]={0x20,0,0x75,0x80,0xe9};
    for (unsigned j=0;j<sizeof call;j++) {
        uint8_t expected=j==1u ? (uint8_t)wait : call[j];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x6dccu+j),&v) || v!=expected)
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (!sub) {
        if (c.pc==0x6dcc) {
            if (!push(b,&c,0x6d) || !push(b,&c,0xce)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=wait; n=7;
        } else if (c.pc==0x6dcf) { c.pc=0x6dba; n=4; }
        else return THERON_LOADED_ENTRY_INVALID;
    } else {
        switch ((uint16_t)(c.pc-wait)) {
        case 0:
            if (!theron_v1_scene_cold_bus_write(b,0x3b33,0)) return THERON_LOADED_ENTRY_INVALID;
            c.pc+=3; n=5; break;
        case 3:
            if (!theron_v1_scene_cold_bus_read(b,0x3b33,&c.a)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 6: c.pc=(uint16_t)(wait+((c.p&2u) ? 3u : 8u));
            n=(c.p&2u) ? 4 : 2; break;
        case 8:
            if (!pull_frame(b,&c,0xce,0x6d)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0x6dcf; n=7; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $6DBD compares the live first-pad edge byte. Each branch retains
 * its original target; the following calls have separate owners. */
static TheronV1LoadedEntryResult loaded_stage_slot_input(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xad,0x28,0x22,0xc9,0x40,0xf0,0x0d,
        0xc9,0x10,0xf0,0x1c,0xc9,0x01,0xf0,0x29,0x20,0x4b,0x75,0x80,0xe9};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x432a) ||
        !dir_frame(b,cpu->sp,4,0x42bc) || !dir_frame(b,cpu->sp,6,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,4))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t region;
    if (!theron_v1_scene_cold_bus_read(b,0x7c80,&region)) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t v,expected=j==16u && region!=0xad ? 0x49 : code[j];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x6dbdu+j),&v) || v!=expected)
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x6dbd:
        if (!theron_v1_scene_cold_bus_read(b,0x2228,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x6dc0: case 0x6dc4: case 0x6dc8:
        compare(&c,c.pc==0x6dc0 ? 0x40 : c.pc==0x6dc4 ? 0x10 : 1);
        c.pc+=2; n=2; break;
    case 0x6dc2: case 0x6dc6: case 0x6dca: {
        bool take=(c.p&2u)!=0;
        uint8_t delta=c.pc==0x6dc2 ? 0x0d : c.pc==0x6dc6 ? 0x1c : 0x29;
        c.pc=(uint16_t)(c.pc+2u+(take ? delta : 0u));
        n=take ? 4 : 2; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $6DA4 copies the live slot flags into the source dispatch table.
 * The TII is one instruction for interrupt sampling. */
static TheronV1LoadedEntryResult loaded_stage_slot_dispatch(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x73,0x81,0x27,0x8f,0x6d,0x07,0x00,
        0xa9,0x03,0x8d,0x81,0x27,0xa9,0x01,0x20,0x80,0x6e,0xa9,0x01,0x20,0x88,0x6e,0x20,0x63,0xe0};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
        !dir_frame(b,cpu->sp,0,0x432a) ||
        !dir_frame(b,cpu->sp,4,0x42bc) || !dir_frame(b,cpu->sp,6,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,4))
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x6da4u+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0x6da4:
        if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x))
            return THERON_LOADED_ENTRY_INVALID;
        for (unsigned j=0;j<7;j++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2781u+j),&v) ||
                !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x6d8fu+j),v))
                return THERON_LOADED_ENTRY_INVALID;
        if (!dir_pop(b,&c,&c.x) || !dir_pop(b,&c,&c.a) || !dir_pop(b,&c,&c.y))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=7; n=59; break;
    case 0x6dab: case 0x6db0: case 0x6db5:
        c.a=c.pc==0x6dab ? 3 : 1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x6dad:
        if (!theron_v1_scene_cold_bus_write(b,0x2781,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0x6db2: case 0x6db7: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=c.pc==0x6db2 ? 0x6e80 : 0x6e88; n=7; break;
    }
    case 0x6dba: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0xe063; n=7; break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* The renderer's palette loop uses ST0 and the live VDC data ports.
 * Its two counter bytes are mutable and are not part of the code guard. */
static TheronV1LoadedEntryResult loaded_stage_panel_vdc(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0xc6,0x5a,0x03,0x01,0xa5,0x0e,0x8d,0x02,0x00,0xa5,0x0f,0x8d,
        0x03,0x00,0x03,0x00,0xa5,0x0e,0x8d,0x02,0x00,0xa5,0x0f,0x8d,
        0x03,0x00,0x03,0x02,0xae,0x02,0x00,0xad,0x03,0x00,0x29,0x0f,
        0x0d,0x4a,0x76,0x03,0x02,0x8e,0x02,0x00,0x8d,0x03,0x00,0xce,
        0x49,0x76,0xd0,0xe6,0x64,0x5a,0x80,0xa9};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0 || !b->storage.write_other)
        return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,slot;
    if (!theron_v1_scene_cold_bus_read(b,0x7c80,&v))
        return THERON_LOADED_ENTRY_INVALID;
    bool jp=v==0xad;
    uint16_t base=jp ? 0x75db : 0x75d9, counter=jp ? 0x7649 : 0x7647;
    if (!dir_frame(b,cpu->sp,0,jp ? 0x75d3 : 0x75d1) ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+3u)),&slot) ||
        slot<1 || slot>7 || !dir_frame(b,cpu->sp,3,0x432a) ||
        !dir_frame(b,cpu->sp,7,0x42bc) || !dir_frame(b,cpu->sp,9,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,7))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t want=code[j];
        if (!jp && j==37) want=0x48;
        if (!jp && j==48) want=0x47;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+53u+j),&v) || v!=want)
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n,off=(uint16_t)(c.pc-(base+53u));
    switch(off) {
    case 0:
        if (!theron_v1_scene_cold_bus_read(b,0x205a,&v)) return THERON_LOADED_ENTRY_INVALID;
        --v;
        if (!theron_v1_scene_cold_bus_write(b,0x205a,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=2; n=6; break;
    case 2: case 14: case 26: case 39:
        if (!b->storage.write_other(b->storage.other_context,0x1fe000u,code[off+1]))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 4: case 9: case 16: case 21:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|code[off+1]),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 6: case 11: case 18: case 23: case 44:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(code[off+1]),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=6; break;
    case 28:
        if (!theron_v1_scene_cold_bus_read(b,2,&c.x)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.x); c.pc+=3; n=6; break;
    case 31:
        if (!theron_v1_scene_cold_bus_read(b,3,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=6; break;
    case 34: c.a&=0x0f; nz(&c,c.a); c.pc+=2; n=2; break;
    case 36:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(counter+1u),&v))
            return THERON_LOADED_ENTRY_INVALID;
        c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
    case 41:
        if (!theron_v1_scene_cold_bus_write(b,2,c.x)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=6; break;
    case 47:
        if (!theron_v1_scene_cold_bus_read(b,counter,&v)) return THERON_LOADED_ENTRY_INVALID;
        --v;
        if (!theron_v1_scene_cold_bus_write(b,counter,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=3; n=7; break;
    case 50: c.pc=(uint16_t)(base+53u+((c.p&2u) ? 52u : 26u));
        n=(c.p&2u) ? 2 : 4; break;
    case 52:
        if (!theron_v1_scene_cold_bus_write(b,0x205a,0)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 54: c.pc=(uint16_t)(base+22u); n=4; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

static TheronV1LoadedEntryResult loaded_stage_panel_scale(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x64,0x0e,0xad,0x8c,0x4f,0x4a,0x66,0x0e,
        0x4a,0x66,0x0e,0x85,0x0f,0x18,0xa5,0x0e,0x6d,0x8b,0x4f,0x85,0x0e,
        0x90,0x02,0xe6,0x0f,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi,slot;
    if (!theron_v1_scene_cold_bus_read(b,0x7c80,&v))
        return THERON_LOADED_ENTRY_INVALID;
    bool jp=v==0xad;
    uint16_t base=jp ? 0x5237 : 0x51f9, call=jp ? 0x760d : 0x760b;
    /* The word beneath $432A is the saved $1C/$1D pointer. */
    if (!dir_frame(b,cpu->sp,0,(uint16_t)(call+2u)) ||
        !dir_frame(b,cpu->sp,2,jp ? 0x75d3 : 0x75d1) ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+5u)),&slot) ||
        slot<1 || slot>7 || !dir_frame(b,cpu->sp,5,0x432a) ||
        !dir_frame(b,cpu->sp,9,0x42bc) ||
        !dir_frame(b,cpu->sp,11,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,9))
        return THERON_LOADED_ENTRY_INVALID;
    const uint8_t jsr[]={0x20,(uint8_t)base,(uint8_t)(base>>8)};
    for (unsigned j=0;j<sizeof jsr;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(call+j),&v) || v!=jsr[j])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch ((uint16_t)(c.pc-base)) {
    case 0:
        if (!theron_v1_scene_cold_bus_write(b,0x200e,0)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 2:
        if (!theron_v1_scene_cold_bus_read(b,0x4f8c,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 5: case 8:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 6: case 9:
        if (!theron_v1_scene_cold_bus_read(b,0x200e,&v)) return THERON_LOADED_ENTRY_INVALID;
        lo=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(v&1u)); v=(uint8_t)((v>>1)|(lo<<7));
        if (!theron_v1_scene_cold_bus_write(b,0x200e,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=2; n=6; break;
    case 11:
        if (!theron_v1_scene_cold_bus_write(b,0x200f,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 13: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 14:
        if (!theron_v1_scene_cold_bus_read(b,0x200e,&c.a)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 16:
        if (!theron_v1_scene_cold_bus_read(b,0x4f8b,&v)) return THERON_LOADED_ENTRY_INVALID;
        adc(&c,v); c.pc+=3; n=5; break;
    case 19:
        if (!theron_v1_scene_cold_bus_write(b,0x200e,c.a)) return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 21: c.pc=(uint16_t)(base+((c.p&1u) ? 23u : 25u)); n=(c.p&1u) ? 2 : 4; break;
    case 23:
        if (!theron_v1_scene_cold_bus_read(b,0x200f,&v)) return THERON_LOADED_ENTRY_INVALID;
        ++v;
        if (!theron_v1_scene_cold_bus_write(b,0x200f,v)) return THERON_LOADED_ENTRY_INVALID;
        nz(&c,v); c.pc+=2; n=6; break;
    case 25:
        if (!dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* The panel scan calls this renderer with its saved slot above the
 * $432A frame. The first transfer uses the live regional pointer table.
 * Stop at the nested VDC-address helper; the palette loop is separate. */
static TheronV1LoadedEntryResult loaded_stage_panel_render(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0xca,0x8a,0x0a,0xa8,0xa9,0x4b,0x85,0x00,0xa9,0x76,0x85,0x01,
        0xb1,0x00,0x85,0x02,0xc8,0xb1,0x00,0x85,0x03,0xc2,0xb1,0x02,
        0xc9,0xff,0xf0,0x51,0x8d,0x8b,0x4f,0xc8,0xb1,0x02,0x8d,0x8c,
        0x4f,0xc8,0xb1,0x02,0x8d,0x49,0x76,0xc8,0xb1,0x02,0x8d,0x4a,
        0x76,0xc8,0x20,0x37,0x52};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
    uint8_t v,lo,hi,slot;
    if (!theron_v1_scene_cold_bus_read(b,0x7c80,&v))
        return THERON_LOADED_ENTRY_INVALID;
    bool jp=v==0xad;
    uint16_t base=jp ? 0x75db : 0x75d9, table=jp ? 0x764b : 0x7649;
    /* The word beneath $432A is the saved $1C/$1D pointer. */
    if (!dir_frame(b,cpu->sp,0,jp ? 0x75d3 : 0x75d1) ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+3u)),&slot) ||
        slot<1 || slot>7 || !dir_frame(b,cpu->sp,3,0x432a) ||
        !dir_frame(b,cpu->sp,7,0x42bc) ||
        !dir_frame(b,cpu->sp,9,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,7))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++) {
        uint8_t want=code[j];
        if (!jp) {
            if (j==5) want=0x49;
            if (j==41) want=0x47;
            if (j==47) want=0x48;
            if (j==51) want=0xf9;
            if (j==52) want=0x51;
        }
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=want)
            return THERON_LOADED_ENTRY_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n,off=(uint16_t)(c.pc-base);
    switch (off) {
    case 0: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 1: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 2:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1);
        nz(&c,c.a); ++c.pc; n=2; break;
    case 3: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 4: case 8:
        c.a=off==4 ? (uint8_t)table : (uint8_t)(table>>8);
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 6: case 10: case 14: case 19:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u+code[off+1]),c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 12: case 17: case 22: case 32: case 38: case 44: {
        uint8_t z=off==12 || off==17 ? 0 : 2;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u+z),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2001u+z),&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 16: case 31: case 37: case 43: case 49:
        ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 21: c.y=0; ++c.pc; n=2; break; /* CLY does not change flags. */
    case 24: compare(&c,0xff); c.pc+=2; n=2; break;
    case 26:
        c.pc=(uint16_t)(base+((c.p&2u) ? 0x6du : 28u));
        n=(c.p&2u) ? 4 : 2; break;
    case 28: case 34: case 40: case 46: {
        uint16_t dst=off==28 ? 0x4f8b : off==34 ? 0x4f8c :
            off==40 ? (uint16_t)(table-2u) : (uint16_t)(table-1u);
        if (!theron_v1_scene_cold_bus_write(b,dst,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    }
    case 50: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=jp ? 0x5237 : 0x51f9; n=7; break;
    }
    case 0x6d:
        if (!theron_v1_scene_cold_bus_read(b,c.pc,&v) || v!=0x60 ||
            !pull_frame(b,&c,jp ? 0xd3 : 0xd1,0x75))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)(base-19u+12u); n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $75C8/$75C6 scans the live panel slots, calling the renderer
 * only for entries marked 2. The renderer is a separate boundary. */
static TheronV1LoadedEntryResult loaded_stage_panel_scan(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,0x7c80,&v)) return THERON_LOADED_ENTRY_INVALID;
    bool jp=v==0xad;
    uint16_t base=jp ? 0x75c8 : 0x75c6;
    static const uint8_t code[]={0xa2,0x01,0xbd,0x80,0x27,0xc9,0x02,
        0xd0,0x04,0xda,0x44,0x07,0xfa,0xe8,0xe0,0x08,0xd0,0xf0,0x60};
    unsigned off=(uint16_t)(cpu->pc-base);
    bool saved=off==10u || off==12u;
    unsigned depth=saved ? 1u : 0u;
    if (off>=sizeof code || !dir_frame(b,cpu->sp,depth,0x432a) ||
        !dir_frame(b,cpu->sp,depth+4u,0x42bc) ||
        !dir_frame(b,cpu->sp,depth+6u,0x429c) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,depth+4u))
        return THERON_LOADED_ENTRY_INVALID;
    for (unsigned j=0;j<sizeof code;j++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+j),&v) || v!=code[j])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(off) {
    case 0: c.x=1; nz(&c,c.x); c.pc+=2; n=2; break;
    case 2:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2780u+c.x),&c.a))
            return THERON_LOADED_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 5: compare(&c,2); c.pc+=2; n=2; break;
    case 7: c.pc=(uint16_t)(base+((c.p&2u) ? 9u : 13u));
        n=(c.p&2u) ? 2 : 4; break;
    case 9: if (!push(b,&c,c.x)) return THERON_LOADED_ENTRY_INVALID;
        ++c.pc; n=3; break;
    case 10: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=base+19u; n=8; break;
    }
    case 12:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&c.x))
            return THERON_LOADED_ENTRY_INVALID;
        ++c.sp; nz(&c,c.x); ++c.pc; n=4; break;
    case 13: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 14: c.p=(uint8_t)((c.p&~1u)|(c.x>=8 ? 1u : 0u));
        nz(&c,(uint8_t)(c.x-8u)); c.pc+=2; n=2; break;
    case 16: c.pc=(uint16_t)(base+((c.p&2u) ? 18u : 2u));
        n=(c.p&2u) ? 2 : 4; break;
    case 18: if (!pull_frame(b,&c,0x2a,0x43)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x432b; n=7; break;
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}

/* $755F/$755D polls the second pad through the live System Card
 * service. The VBlank wait uses the game's IRQ-owned $3B33 byte. */
static TheronV1LoadedEntryResult loaded_stage_panel_poll(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0) return THERON_LOADED_ENTRY_INVALID;
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,0x755f,&v)) return THERON_LOADED_ENTRY_INVALID;
    bool jp=v==0xa9;
    uint16_t entry=jp ? 0x755f : 0x755d, wait=jp ? 0x754b : 0x7549;
    static const uint8_t code[]={0xa9,0x3c,0x8d,0x8d,0x27,0x20,0,0x75,
        0x20,0x63,0xe0,0xad,0x2d,0x22,0xf0,0x2d,0xc9,0x01,0xd0,0x3b,
        0x20,0,0x75,0x20,0x63,0xe0,0xad,0x2d,0x22,0xf0,0x24,0xc9,0x02,0xd0,0x2c,
        0x20,0,0x75,0x20,0x63,0xe0,0xad,0x2d,0x22,0xf0,0x1b,0xc9,0x04,0xd0,0x1d,
        0xa9,0xff,0x8d,0x8d,0x27,0x20,0x80,0x7c,0x44,0x1e,0x60};
    static const uint8_t delay[]={0x9c,0x33,0x3b,0xad,0x33,0x3b,0xf0,0xfb,0x60};
    for (unsigned i=0;i<sizeof code;i++) {
        uint8_t want=i==6 || i==21 || i==36 ? (uint8_t)wait :
            i==56 ? (jp ? 0x80 : 0x7e) : code[i];
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(entry+i),&v) || v!=want)
            return THERON_LOADED_ENTRY_INVALID;
    }
    static const uint8_t countdown[]={0xce,0x8d,0x27,0xd0,0,0x60};
    for (unsigned j=0;j<3;j++)
        for (unsigned i=0;i<sizeof countdown;i++) {
            uint8_t want=i==4 ? (uint8_t)(0xc3u+j*9u) : countdown[i];
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(entry+61u+j*6u+i),&v) || v!=want)
                return THERON_LOADED_ENTRY_INVALID;
        }
    static const uint8_t done[]={0x9c,0x8d,0x27,0x60};
    for (unsigned i=0;i<sizeof done;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(entry+79u+i),&v) || v!=done[i])
            return THERON_LOADED_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof delay;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(wait+i),&v) || v!=delay[i])
            return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    bool sub=c.pc>=wait && c.pc<=wait+8u;
    unsigned off=sub ? 2u : 0u;
    unsigned call_offset=5u;
    if (sub && !dir_frame(b,c.sp,0,(uint16_t)(entry+7u))) {
        if (dir_frame(b,c.sp,0,(uint16_t)(entry+22u))) call_offset=20u;
        else if (dir_frame(b,c.sp,0,(uint16_t)(entry+37u))) call_offset=35u;
        else return THERON_LOADED_ENTRY_INVALID;
    }
    if (
        !dir_frame(b,c.sp,off,0x432a) ||
        !dir_frame(b,c.sp,off+4u,0x42bc) || !dir_frame(b,c.sp,off+6u,0x429c) ||
        !theron_v1_native_stage_root_frame(b,c.sp,off+4u))
        return THERON_LOADED_ENTRY_INVALID;
    unsigned n=0;
    if (sub) {
        unsigned delta=(uint16_t)(c.pc-wait);
        switch(delta) {
        case 0:
            if (!theron_v1_scene_cold_bus_write(b,0x3b33,0)) return THERON_LOADED_ENTRY_INVALID;
            c.pc+=3; n=5; break;
        case 3:
            if (!theron_v1_scene_cold_bus_read(b,0x3b33,&c.a)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 6:
            c.pc=(uint16_t)(wait+((c.p&2u) ? 3u : 8u)); n=(c.p&2u) ? 4 : 2; break;
        case 8: c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)(entry+call_offset+3u); n=7; break;
        default: return THERON_LOADED_ENTRY_INVALID;
        }
    } else {
        unsigned delta=(uint16_t)(c.pc-entry);
        switch(delta) {
        case 0: c.a=0x3c; nz(&c,c.a); c.pc+=2; n=2; break;
        case 2:
            if (!theron_v1_scene_cold_bus_write(b,0x278d,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc+=3; n=5; break;
        case 5: case 8: case 20: case 23: case 35: case 38: {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=(delta==5 || delta==20 || delta==35) ? wait : 0xe063; n=7; break;
        }
        case 11: case 26: case 41:
            if (!theron_v1_scene_cold_bus_read(b,0x222d,&c.a)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 14: case 29: case 44:
            c.pc=(uint16_t)(c.pc+2u+((c.p&2u) ? (delta==14 ? 0x2du : delta==29 ? 0x24u : 0x1bu) : 0u));
            n=(c.p&2u) ? 4 : 2; break;
        case 16: case 31: case 46:
            compare(&c,delta==16 ? 1 : delta==31 ? 2 : 4); c.pc+=2; n=2; break;
        case 18: case 33: case 48:
            if (c.p&2u) { c.pc+=2; n=2; }
            else {
                c.pc=(uint16_t)(entry+79u); n=4;
            }
            break;
        case 50: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        case 52:
            if (!theron_v1_scene_cold_bus_write(b,0x278d,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc+=3; n=5; break;
        case 55: case 58: {
            uint16_t ret=(uint16_t)(c.pc+(delta==55u ? 2u : 1u));
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=delta==55u ? (jp ? 0x7c80 : 0x7c7e) : (jp ? 0x75b9 : 0x75b7);
            n=delta==55u ? 7 : 8; break;
        }
        case 60: {
            uint8_t lo,hi;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
                return THERON_LOADED_ENTRY_INVALID;
            c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
        }
        case 61: case 67: case 73: {
            uint8_t value;
            if (!theron_v1_scene_cold_bus_read(b,0x278d,&value)) return THERON_LOADED_ENTRY_INVALID;
            --value;
            if (!theron_v1_scene_cold_bus_write(b,0x278d,value)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,value); c.pc+=3; n=7; break;
        }
        case 64: case 70: case 76: {
            unsigned next=delta==64 ? 66u : delta==70 ? 72u : 78u;
            unsigned loop=delta==64 ? 5u : delta==70 ? 20u : 35u;
            c.pc=(uint16_t)(entry+((c.p&2u) ? next : loop)); n=(c.p&2u) ? 2 : 4; break;
        }
        case 79:
            if (!theron_v1_scene_cold_bus_write(b,0x278d,0)) return THERON_LOADED_ENTRY_INVALID;
            c.pc+=3; n=5; break;
        case 66: case 72: case 78: case 82: {
            uint8_t lo,hi;
            if (!dir_frame(b,c.sp,0,0x432a) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
                return THERON_LOADED_ENTRY_INVALID;
            c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
        }
        default: return THERON_LOADED_ENTRY_INVALID;
        }
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
/* $58CC is the US foreground path selected by $3A79. The stream
 * pointer is saved above the $56E0 return; it is not a return address. */
static bool loaded_foreground_58cc_frame(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off)
{
    return loaded_loop_mapping(b) && b->mpr[3]==0x68 &&
        dir_frame(b,sp,off+2u,0x56e0) && dir_frame(b,sp,off+4u,0x3a79) &&
        loaded_loop_outer(b,sp,off+6u,0x56af);
}
static bool loaded_foreground_58cc_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
    if (!b || !c || !loaded_loop_mapping(b) || b->mpr[3]!=0x68) return false;
    if (c->pc==0x58cc || c->pc==0x58ce || c->pc==0x58d0)
        return loaded_foreground_58cc_frame(b,c->sp,0);
    if (c->pc==0x58a7 || c->pc==0x58aa ||
        (c->pc>=0x58ad && c->pc<=0x58cb))
        return dir_frame(b,c->sp,0,0x58cd) &&
            loaded_foreground_58cc_frame(b,c->sp,2);
    if ((c->pc>=0x57f4 && c->pc<=0x580d) ||
        (c->pc>=0x580e && c->pc<=0x581a)) {
        uint16_t ret=c->pc<0x580e ? 0x58a9 : 0x58ac;
        return dir_frame(b,c->sp,0,ret) && dir_frame(b,c->sp,2,0x58cd) &&
            loaded_foreground_58cc_frame(b,c->sp,4);
    }
    return false;
}
static TheronV1LoadedEntryResult loaded_foreground_58cc_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t fields[]={
        0xa0,1,0xb1,0x18,0x8d,0x8b,0x4f,0xc8,0xb1,0x18,0x8d,0x8c,0x4f,
        0xc8,0xb1,0x18,0x8d,0x8d,0x4f,0xc8,0xb1,0x18,0x8d,0x8e,0x4f,0x60};
    static const uint8_t tail[]={0xc8,0xb1,0x18,0x8d,0x92,0x4f,
        0xc8,0xb1,0x18,0x8d,0x8a,0x4f,0x60};
    static const uint8_t call[]={0x20,0xf4,0x57,0x20,0x0e,0x58};
    static const uint8_t more[]={
        0xc8,0xb1,0x18,0x8d,0x89,0x4f,0xc8,0xb1,0x18,0x8d,0x8f,0x4f,
        0xc8,0xb1,0x18,0x8d,0x96,0x4f,0xc8,0xb1,0x18,0x8d,0x9a,0x4f,
        0xc8,0xb1,0x18,0x8d,0x9b,0x4f,0x60,
        0x44,0xd9,0x44,0x3a,0x80,0xcd};
    if (!cycles || !loaded_foreground_58cc_owns(b,cpu) || (cpu->p&0x28u) ||
        !loaded_cd_code_matches(b,0x57f4,fields,sizeof fields) ||
        !loaded_cd_code_matches(b,0x580e,tail,sizeof tail) ||
        !loaded_cd_code_matches(b,0x58a7,call,sizeof call) ||
        !loaded_cd_code_matches(b,0x58ad,more,sizeof more))
        return THERON_LOADED_ENTRY_INVALID;
#define G(x) do { if (!(x)) return THERON_LOADED_ENTRY_INVALID; } while (0)
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t lo,hi;
    if (c.pc==0x58cc || c.pc==0x58ce || c.pc==0x58a7 || c.pc==0x58aa) {
        uint16_t ret=(uint16_t)(c.pc+(c.pc==0x58cc || c.pc==0x58ce ? 1u : 2u));
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=c.pc==0x58cc ? 0x58a7 : c.pc==0x58ce ? 0x590a :
            c.pc==0x58a7 ? 0x57f4 : 0x580e;
        n=ret==0x58cd || ret==0x58cf ? 8u : 7u;
    } else if (c.pc==0x58d0) { c.pc=0x589f; n=4; }
    else if (c.pc>=0x57f4 && c.pc<=0x580d) {
        unsigned off=c.pc-0x57f4;
        if (off==0) { c.y=1; nz(&c,c.y); c.pc+=2; n=2; }
        else if (off==25) {
            G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        } else {
            unsigned k=(off-2u)/6u, sub=(off-2u)%6u;
            G(k<4);
            if (sub==0) { G(R(0x2018,&lo) && R(0x2019,&hi) &&
                R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
                nz(&c,c.a); c.pc+=2; n=7; }
            else if (sub==2) { G(W((uint16_t)(0x4f8bu+k),c.a)); c.pc+=3; n=5; }
            else if (sub==5) { ++c.y; nz(&c,c.y); ++c.pc; n=2; }
            else return THERON_LOADED_ENTRY_INVALID;
        }
    } else if (c.pc>=0x580e && c.pc<=0x581a) {
        unsigned off=c.pc-0x580e;
        if (off==0 || off==6) { ++c.y; nz(&c,c.y); ++c.pc; n=2; }
        else if (off==1 || off==7) { G(R(0x2018,&lo) && R(0x2019,&hi) &&
            R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; }
        else if (off==3 || off==9) { G(W(off==3 ? 0x4f92 : 0x4f8a,c.a));
            c.pc+=3; n=5; }
        else if (off==12) { G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; }
        else return THERON_LOADED_ENTRY_INVALID;
    } else if (c.pc>=0x58ad && c.pc<=0x58cb) {
        unsigned off=c.pc-0x58ad;
        static const uint8_t dest[]={0x89,0x8f,0x96,0x9a,0x9b};
        if (off==30) { G(dir_pop(b,&c,&lo) && dir_pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; }
        else {
            unsigned k=off/6u,sub=off%6u; G(k<5);
            if (sub==0) { ++c.y; nz(&c,c.y); ++c.pc; n=2; }
            else if (sub==1) { G(R(0x2018,&lo) && R(0x2019,&hi) &&
                R((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
                nz(&c,c.a); c.pc+=2; n=7; }
            else if (sub==3) { G(W((uint16_t)(0x4f00u|dest[k]),c.a)); c.pc+=3; n=5; }
            else return THERON_LOADED_ENTRY_INVALID;
        }
    } else return THERON_LOADED_ENTRY_INVALID;
    *cpu=c; *cycles=n;
#undef W
#undef R
#undef G
    return THERON_LOADED_ENTRY_STEP;
}
TheronV1LoadedEntryResult theron_v1_native_loaded_entry_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    for (unsigned region=0;region<2;region++) {
        bool jp=region==0;
        if (loaded_record_cd_wrapper_owns(b,cpu,jp))
            return loaded_record_cd_wrapper_step(b,cpu,cycles,jp);
    }
    for (unsigned region=0;region<2;region++) {
        bool jp=region==0;
        if (theron_v1_native_stage_display_setup_owns(b,cpu,jp)) {
            TheronV1NativeStageDisplaySetupResult r=
                theron_v1_native_stage_display_setup_mapped_step(jp,b,cpu,cycles);
            return r==THERON_STAGE_DISPLAY_SETUP_INVALID ?
                THERON_LOADED_ENTRY_INVALID : THERON_LOADED_ENTRY_STEP;
        }
        if (theron_v1_native_stage_display_apply_owns(b,cpu,jp)) {
            TheronV1NativeStageDisplayApplyResult r=
                theron_v1_native_stage_display_apply_mapped_step(jp,b,cpu,cycles);
            return r==THERON_STAGE_DISPLAY_APPLY_INVALID ?
                THERON_LOADED_ENTRY_INVALID : THERON_LOADED_ENTRY_STEP;
        }
        if (theron_v1_native_stage_display_wait_owns(b,cpu,jp)) {
            TheronV1NativeStageDisplayWaitResult r=
                theron_v1_native_stage_display_wait_mapped_step(jp,b,cpu,cycles);
            return r==THERON_STAGE_DISPLAY_WAIT_INVALID ?
                THERON_LOADED_ENTRY_INVALID : THERON_LOADED_ENTRY_STEP;
        }
        if (theron_v1_native_stage_display_toggle_owns(b,cpu,jp)) {
            TheronV1NativeStageDisplayToggleResult r=
                theron_v1_native_stage_display_toggle_mapped_step(jp,b,cpu,cycles);
            return r==THERON_STAGE_DISPLAY_TOGGLE_INVALID ?
                THERON_LOADED_ENTRY_INVALID : THERON_LOADED_ENTRY_STEP;
        }
    }
    if (loaded_foreground_service_owns(b,cpu))
        return loaded_foreground_service_step(b,cpu,cycles);
    if (loaded_foreground_58cc_owns(b,cpu))
        return loaded_foreground_58cc_step(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
        (cpu->pc==0xe063u || (cpu->pc>=0xe49au && cpu->pc<=0xe503u))) {
        unsigned d=(cpu->pc==0xe4abu || cpu->pc==0xe4c2u) ? 1u : 0u;
        if (dir_frame(b,cpu->sp,d,0x6dbc) && dir_frame(b,cpu->sp,d+2u,0x432a) &&
            dir_frame(b,cpu->sp,d+6u,0x42bc) &&
            dir_frame(b,cpu->sp,d+8u,0x429c) &&
            theron_v1_native_stage_root_frame(b,cpu->sp,d+6u))
            return theron_v1_native_joy_call_step(b,cpu,cycles) ?
                THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    }
    if (cpu && b && b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
        cpu->pc>=0x7de3u && cpu->pc<=0x7e0fu && dir_frame(b,cpu->sp,0,0x432a))
        return loaded_stage_panel_write(b,cpu,cycles);
    if (cpu && b && (cpu->pc==0x6d89u || cpu->pc==0x6d8bu || cpu->pc==0x6d8eu))
        return loaded_stage_slot_fade(b,cpu,cycles);
    if (cpu && b && (cpu->pc==0x6df5u || cpu->pc==0x6df8u ||
        cpu->pc==0x6df9u || cpu->pc==0x6dfcu || cpu->pc==0x6dfdu ||
        cpu->pc==0x6e00u || cpu->pc==0x6e02u || cpu->pc==0x6e09u))
        return loaded_stage_slot_lookup(b,cpu,cycles);
    if (cpu && b && (cpu->pc==0x6dccu || cpu->pc==0x6dcfu ||
        (cpu->pc>=0x7549u && cpu->pc<=0x7553u && dir_frame(b,cpu->sp,0,0x6dce))))
        return loaded_stage_slot_wait(b,cpu,cycles);
    if (cpu && b && (cpu->pc==0x6dbdu || cpu->pc==0x6dc0u ||
        cpu->pc==0x6dc2u || cpu->pc==0x6dc4u || cpu->pc==0x6dc6u ||
        cpu->pc==0x6dc8u || cpu->pc==0x6dcau))
        return loaded_stage_slot_input(b,cpu,cycles);
    if (cpu && b && b->mpr[3]==0x81 &&
        (cpu->pc==0x6da4u || cpu->pc==0x6dabu || cpu->pc==0x6dadu ||
         cpu->pc==0x6db0u || cpu->pc==0x6db2u || cpu->pc==0x6db5u || cpu->pc==0x6db7u || cpu->pc==0x6dbau))
        return loaded_stage_slot_dispatch(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
        ((cpu->pc>=0x5237u && cpu->pc<=0x5250u) ||
         (cpu->pc>=0x51f9u && cpu->pc<=0x5212u)) &&
        (dir_frame(b,cpu->sp,0,0x760f) || dir_frame(b,cpu->sp,0,0x760d)))
        return loaded_stage_panel_scale(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
        ((cpu->pc>=0x7610u && cpu->pc<=0x7647u) ||
         (cpu->pc>=0x760eu && cpu->pc<=0x7645u)) &&
        (dir_frame(b,cpu->sp,0,0x75d3) || dir_frame(b,cpu->sp,0,0x75d1)))
        return loaded_stage_panel_vdc(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
        ((cpu->pc>=0x75d9u && cpu->pc<=0x760du) ||
         cpu->pc==0x7646u || cpu->pc==0x7648u) &&
        (dir_frame(b,cpu->sp,0,0x75d3) || dir_frame(b,cpu->sp,0,0x75d1)))
        return loaded_stage_panel_render(b,cpu,cycles);
    if (cpu && b && b->mpr[3]==0x81 &&
        (cpu->pc>=0x75c6u && cpu->pc<=0x75dau) &&
        (dir_frame(b,cpu->sp,0,0x432a) || dir_frame(b,cpu->sp,1,0x432a)))
        return loaded_stage_panel_scan(b,cpu,cycles);
    /* The direct wait's RTS overlaps the later panel's address range.
     * Select only actual instructions of the authenticated direct call. */
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
        cpu->pc>=0x7552u && cpu->pc<=0x755eu &&
        loaded_direct_pad_caller(b,cpu->sp,0)) {
        uint16_t entry;
        if (loaded_direct_pad_code(b,&entry) &&
            (cpu->pc==entry || cpu->pc==entry+2u || cpu->pc==entry+5u ||
             cpu->pc==entry+8u || cpu->pc==entry+10u))
            return loaded_direct_pad(b,cpu,cycles);
    }
    if (cpu && b && b->mpr[3]==0x81 && b->mpr[4]==0x69) {
        /* The directory shares its initializer and scale helper with the
         * earlier backup request. Match the directory's own call frame
         * before selecting the panel owner. */
        uint8_t directory_region;
        if (!theron_v1_scene_cold_bus_read(b,0x7c80,&directory_region))
            return THERON_LOADED_ENTRY_INVALID;
        bool jp=directory_region==0xad;
        uint16_t entry=jp ? 0x7c80 : 0x7c7e, request=jp ? 0x7ce3 : 0x7ce1;
        uint16_t helper=jp ? 0x7dbf : 0x7dbd;
        bool directory_pc=cpu->pc>=entry+5u && cpu->pc<=entry+87u &&
            loaded_panel_directory_caller(b,cpu->sp,0,jp);
        bool init_pc=cpu->pc>=request && cpu->pc<=request+61u &&
            dir_frame(b,cpu->sp,0,(uint16_t)(entry+7u)) &&
            loaded_panel_directory_caller(b,cpu->sp,2,jp);
        bool scale_pc=cpu->pc>=helper && cpu->pc<=helper+25u &&
            dir_frame(b,cpu->sp,0,(uint16_t)(request+26u)) &&
            dir_frame(b,cpu->sp,2,(uint16_t)(entry+7u)) &&
            loaded_panel_directory_caller(b,cpu->sp,4,jp);
        if (directory_pc || init_pc || scale_pc)
            return loaded_stage_panel_nonempty(b,cpu,cycles);
        if (((cpu->pc>=0x75b0u && cpu->pc<=0x75c7u)) &&
            (dir_frame(b,cpu->sp,0,0x7c88) || dir_frame(b,cpu->sp,1,0x7c88) ||
             dir_frame(b,cpu->sp,0,0x7c8a) || dir_frame(b,cpu->sp,1,0x7c8a) ||
             dir_frame(b,cpu->sp,0,0x7c91) || dir_frame(b,cpu->sp,1,0x7c91) ||
             dir_frame(b,cpu->sp,0,0x7c93) || dir_frame(b,cpu->sp,1,0x7c93) ||
             dir_frame(b,cpu->sp,0,0x7cda) || dir_frame(b,cpu->sp,1,0x7cda) ||
             dir_frame(b,cpu->sp,0,0x7cdc) || dir_frame(b,cpu->sp,1,0x7cdc) ||
             dir_frame(b,cpu->sp,0,0x7598) || dir_frame(b,cpu->sp,1,0x7598) ||
             dir_frame(b,cpu->sp,0,0x759a) || dir_frame(b,cpu->sp,1,0x759a) ||
             dir_frame(b,cpu->sp,0,0x7596) || dir_frame(b,cpu->sp,1,0x7596)))
            return loaded_stage_panel_flags(b,cpu,cycles);

        if (cpu->pc>=0x7d74u && cpu->pc<=0x7dbeu &&
            (dir_frame(b,cpu->sp,0,0x7d4f) || dir_frame(b,cpu->sp,0,0x7d51)))
            return loaded_stage_panel_slots(b,cpu,cycles);

        if (((cpu->pc>=0x7c7eu && cpu->pc<=0x7ce2u) ||
             (cpu->pc>=0x7d1fu && cpu->pc<=0x7d75u)) &&
            (dir_frame(b,cpu->sp,0,0x432a) || dir_frame(b,cpu->sp,0,0x7cd7) ||
             dir_frame(b,cpu->sp,0,0x7cd9) ||
             dir_frame(b,cpu->sp,0,0x7d1a) || dir_frame(b,cpu->sp,0,0x7d1c) ||
             dir_frame(b,cpu->sp,0,0x7598) || dir_frame(b,cpu->sp,0,0x7596)))
            return loaded_stage_panel_directory(b,cpu,cycles);

        bool panel=((cpu->pc>=0x755du && cpu->pc<=0x75b1u) ||
            (cpu->pc>=0x759au && cpu->pc<=0x759fu)) &&
            dir_frame(b,cpu->sp,0,0x432a);
        bool wait=cpu->pc>=0x7549u && cpu->pc<=0x7555u &&
            (dir_frame(b,cpu->sp,0,0x7566) || dir_frame(b,cpu->sp,0,0x7564) ||
             dir_frame(b,cpu->sp,0,0x7575) || dir_frame(b,cpu->sp,0,0x7573) ||
             dir_frame(b,cpu->sp,0,0x7584) || dir_frame(b,cpu->sp,0,0x7582));
        if (panel || wait) return loaded_stage_panel_poll(b,cpu,cycles);
        if ((cpu->pc==0xe063u || (cpu->pc>=0xe49au && cpu->pc<=0xe503u)) &&
            (dir_frame(b,cpu->sp,(cpu->pc==0xe4abu || cpu->pc==0xe4c2u) ? 1u : 0u,0x7569) ||
             dir_frame(b,cpu->sp,(cpu->pc==0xe4abu || cpu->pc==0xe4c2u) ? 1u : 0u,0x7567) ||
             dir_frame(b,cpu->sp,(cpu->pc==0xe4abu || cpu->pc==0xe4c2u) ? 1u : 0u,0x7578) ||
             dir_frame(b,cpu->sp,(cpu->pc==0xe4abu || cpu->pc==0xe4c2u) ? 1u : 0u,0x7576) ||
             dir_frame(b,cpu->sp,(cpu->pc==0xe4abu || cpu->pc==0xe4c2u) ? 1u : 0u,0x7587) ||
             dir_frame(b,cpu->sp,(cpu->pc==0xe4abu || cpu->pc==0xe4c2u) ? 1u : 0u,0x7585)))
            return theron_v1_native_joy_call_step(b,cpu,cycles) ?
                THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    }

    if (cpu && b && b->mpr[3]==0x81 &&
        ((cpu->pc>=0x7e37u && cpu->pc<=0x7e4au) ||
         (cpu->pc>=0x7ce1u && cpu->pc<=0x7d20u) ||
         (cpu->pc>=0x7dbdu && cpu->pc<=0x7dd8u)))
        return loaded_stage_backup_request(b,cpu,cycles);

    /* $4316 JMP $40F5 follows the regional helper's RTS. The caller
     * retains the banked stage frames, which belong to the stage loop. */
    if (b && b->bound && cpu && cycles && cpu->pc==0x4316u &&
        !(cpu->p&0x28u) && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x80 && b->mpr[3]==0x68 && b->mpr[4]==0x69 &&
        b->mpr[5]==0x6a && b->mpr[6]==0x6b && b->mpr[7]==0 &&
        dir_frame(b,cpu->sp,0,0x42bc) && dir_frame(b,cpu->sp,2,0x429c) &&
        dir_frame(b,cpu->sp,4,0x4d60)) {
        uint8_t op,lo,hi;
        if (!theron_v1_scene_cold_bus_read(b,0x4316,&op) || op!=0x4c ||
            !theron_v1_scene_cold_bus_read(b,0x4317,&lo) || lo!=0xf5 ||
            !theron_v1_scene_cold_bus_read(b,0x4318,&hi) || hi!=0x40)
            return THERON_LOADED_ENTRY_INVALID;
        cpu->pc=0x40f5;
        *cycles=4;
        return THERON_LOADED_ENTRY_STEP;
    }

    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x5251u && cpu->pc<=0x525cu) ||
         (cpu->pc>=0x5213u && cpu->pc<=0x521eu))) {
        bool jp=cpu->pc>=0x5251u;
        if (dir_frame(b,cpu->sp,0,jp ? 0x5518 : 0x549e) &&
            dir_frame(b,cpu->sp,2,jp ? 0x550a : 0x5490) &&
            dir_frame(b,cpu->sp,4,jp ? 0x54f5 : 0x547b) &&
            dir_frame(b,cpu->sp,8,jp ? 0x5567 : 0x54ed) &&
            dir_frame(b,cpu->sp,10,jp ? 0x590d : 0x5893) &&
            dir_frame(b,cpu->sp,14,jp ? 0x579c : 0x5722) &&
            loaded_loop_outer(b,cpu->sp,19,jp ? 0x5729 : 0x56af))
            return loaded_loop_resumed_scale(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x550cu && cpu->pc<=0x5519u) ||
         (cpu->pc>=0x5492u && cpu->pc<=0x549fu))) {
        bool jp=cpu->pc>=0x550cu;
        if (dir_frame(b,cpu->sp,0,jp ? 0x550a : 0x5490) &&
            dir_frame(b,cpu->sp,2,jp ? 0x54f5 : 0x547b) &&
            dir_frame(b,cpu->sp,6,jp ? 0x5567 : 0x54ed) &&
            dir_frame(b,cpu->sp,8,jp ? 0x590d : 0x5893) &&
            dir_frame(b,cpu->sp,12,jp ? 0x579c : 0x5722) &&
            loaded_loop_outer(b,cpu->sp,17,jp ? 0x5729 : 0x56af))
            return loaded_loop_resumed_word_advance(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x53d8u && cpu->pc<=0x53e7u) ||
         (cpu->pc>=0x535eu && cpu->pc<=0x536du))) {
        bool jp=cpu->pc>=0x53d8u;
        if (dir_frame(b,cpu->sp,0,jp ? 0x5505 : 0x548b) &&
            dir_frame(b,cpu->sp,3,jp ? 0x54f5 : 0x547b) &&
            dir_frame(b,cpu->sp,7,jp ? 0x5567 : 0x54ed) &&
            dir_frame(b,cpu->sp,9,jp ? 0x590d : 0x5893) &&
            dir_frame(b,cpu->sp,13,jp ? 0x579c : 0x5722) &&
            loaded_loop_outer(b,cpu->sp,18,jp ? 0x5729 : 0x56af))
            return loaded_loop_resumed_stream(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x551au && cpu->pc<=0x5528u) ||
         (cpu->pc>=0x54a0u && cpu->pc<=0x54aeu))) {
        bool jp=cpu->pc>=0x551au;
        if (dir_frame(b,cpu->sp,0,jp ? 0x5502 : 0x5488) &&
            dir_frame(b,cpu->sp,3,jp ? 0x54f5 : 0x547b) &&
            dir_frame(b,cpu->sp,7,jp ? 0x5567 : 0x54ed) &&
            dir_frame(b,cpu->sp,9,jp ? 0x590d : 0x5893) &&
            dir_frame(b,cpu->sp,13,jp ? 0x579c : 0x5722) &&
            loaded_loop_outer(b,cpu->sp,18,jp ? 0x5729 : 0x56af))
            return loaded_loop_resumed_vdc(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x54fcu && cpu->pc<=0x550bu) ||
         (cpu->pc>=0x5482u && cpu->pc<=0x5491u))) {
        bool jp=cpu->pc>=0x54fcu;
        unsigned off=(uint16_t)(cpu->pc-(jp ? 0x54fc : 0x5482));
        unsigned saved=off==0 ? 0u : off<=12u ? 1u : 0u;
        if (dir_frame(b,cpu->sp,saved,jp ? 0x54f5 : 0x547b) &&
            dir_frame(b,cpu->sp,saved+4u,jp ? 0x5567 : 0x54ed) &&
            dir_frame(b,cpu->sp,saved+6u,jp ? 0x590d : 0x5893) &&
            dir_frame(b,cpu->sp,saved+10u,jp ? 0x579c : 0x5722) &&
            loaded_loop_outer(b,cpu->sp,saved+15u,jp ? 0x5729 : 0x56af))
            return loaded_loop_resumed_delay(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x54efu && cpu->pc<=0x54fbu) ||
         (cpu->pc>=0x5475u && cpu->pc<=0x5481u))) {
        bool jp=cpu->pc>=0x54efu;
        unsigned off=(uint16_t)(cpu->pc-(jp ? 0x54ef : 0x5475));
        unsigned saved=off==0 || off>=9u ? 0u : off==1 || off==8u ? 1u : 2u;
        if (dir_frame(b,cpu->sp,saved,jp ? 0x5567 : 0x54ed))
            return loaded_loop_resumed_callback(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x54b3u && cpu->pc<=0x54eeu) ||
         (cpu->pc>=0x5439u && cpu->pc<=0x5474u))) {
        bool jp=cpu->pc>=0x54b3u;
        if (dir_frame(b,cpu->sp,0,jp ? 0x5567 : 0x54ed))
            return loaded_loop_resumed_index(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x555du && cpu->pc<=0x5568u) ||
         (cpu->pc>=0x54e3u && cpu->pc<=0x54eeu))) {
        bool jp=cpu->pc>=0x555du;
        if (dir_frame(b,cpu->sp,0,jp ? 0x590d : 0x5893))
            return loaded_loop_resumed_gate(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x553fu && cpu->pc<=0x5554u) ||
         (cpu->pc>=0x54c5u && cpu->pc<=0x54dau))) {
        bool jp=cpu->pc>=0x553fu;
        if (dir_frame(b,cpu->sp,0,jp ? 0x58de : 0x5864) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5564 : 0x54ea) ||
            dir_frame(b,cpu->sp,0,jp ? 0x512c : 0x50f7))
            return loaded_loop_resumed_pair(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x58dcu && cpu->pc<=0x58e3u) ||
         (cpu->pc>=0x5862u && cpu->pc<=0x5869u) ||
         (cpu->pc>=0x590bu && cpu->pc<=0x5912u) ||
         (cpu->pc>=0x5891u && cpu->pc<=0x5898u))) {
        bool jp=(cpu->pc>=0x58dcu && cpu->pc<=0x58e3u) || cpu->pc>=0x590bu;
        if (dir_frame(b,cpu->sp,2,jp ? 0x579c : 0x5722))
            return loaded_loop_resumed_handler(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5b44u && cpu->pc<=0x5b50u;
        bool us=cpu->pc>=0x5ac2u && cpu->pc<=0x5aceu;
        if ((jp || us) && (dir_frame(b,cpu->sp,2,jp ? 0x578a : 0x5710) ||
            dir_frame(b,cpu->sp,1,jp ? 0x578a : 0x5710) ||
            dir_frame(b,cpu->sp,0,jp ? 0x578a : 0x5710)))
            return loaded_loop_list_choice_output(b,cpu,cycles,jp);
        jp=cpu->pc>=0x5b53u && cpu->pc<=0x5b73u;
        us=cpu->pc>=0x5ad1u && cpu->pc<=0x5af1u;
        if ((jp || us) && dir_frame(b,cpu->sp,0,jp ? 0x5b46 : 0x5ac4))
            return loaded_loop_list_choice_output_prefix(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool vjp=cpu->pc>=0x5ab5u && cpu->pc<=0x5abeu;
        bool vus=cpu->pc>=0x5a33u && cpu->pc<=0x5a3cu;
        if ((vjp || vus) && dir_frame(b,cpu->sp,0,vjp ? 0x5aac : 0x5a2a))
            return loaded_loop_selected_result(b,cpu,cycles,vjp);
        bool qjp=cpu->pc>=0x5aaeu && cpu->pc<=0x5ab4u;
        bool qus=cpu->pc>=0x5a2cu && cpu->pc<=0x5a32u;
        if ((qjp || qus) && dir_frame(b,cpu->sp,0,qjp ? 0x5a9d : 0x5a1b))
            return loaded_loop_selected_record_read(b,cpu,cycles,qjp);
        qjp=cpu->pc>=0x5a95u && cpu->pc<=0x5aadu;
        qus=cpu->pc>=0x5a13u && cpu->pc<=0x5a2bu;
        if ((qjp || qus) && (dir_frame(b,cpu->sp,0,qjp ? 0x5a79 : 0x59f7) ||
            dir_frame(b,cpu->sp,1,qjp ? 0x5a79 : 0x59f7) ||
            dir_frame(b,cpu->sp,2,qjp ? 0x5a79 : 0x59f7)))
            return loaded_loop_selected_record_call(b,cpu,cycles,qjp);
        bool sjp=cpu->pc>=0x5a6du && cpu->pc<=0x5a8bu;
        bool sus=cpu->pc>=0x59ebu && cpu->pc<=0x5a09u;
        if ((sjp || sus) && dir_frame(b,cpu->sp,0,sjp ? 0x578a : 0x5710))
            return loaded_loop_selected_dispatch(b,cpu,cycles,sjp);
        if ((cpu->pc==0x5a6au || cpu->pc==0x59e8u) &&
            dir_frame(b,cpu->sp,0,cpu->pc==0x5a6au ? 0x578a : 0x5710))
            return loaded_loop_selected_service_call(b,cpu,cycles,cpu->pc==0x5a6au);
        bool fjp=cpu->pc>=0x5b9du && cpu->pc<=0x5baeu;
        bool fus=cpu->pc>=0x5b1bu && cpu->pc<=0x5b2cu;
        if ((fjp || fus) && dir_frame(b,cpu->sp,0,fjp ? 0x5ada : 0x5a58))
            return loaded_loop_list_flag_test(b,cpu,cycles,fjp);
        bool ajp=cpu->pc>=0x5af6u && cpu->pc<=0x5b41u;
        bool aus=cpu->pc>=0x5a74u && cpu->pc<=0x5abfu;
        if ((ajp || aus) && dir_frame(b,cpu->sp,2,ajp ? 0x578a : 0x5710))
            return loaded_loop_list_choice_adjust(b,cpu,cycles,ajp);
        fjp=cpu->pc>=0x5ad8u && cpu->pc<=0x5af4u;
        fus=cpu->pc>=0x5a56u && cpu->pc<=0x5a72u;
        if ((fjp || fus) && (dir_frame(b,cpu->sp,0,fjp ? 0x578a : 0x5710) ||
            dir_frame(b,cpu->sp,1,fjp ? 0x578a : 0x5710) ||
            dir_frame(b,cpu->sp,2,fjp ? 0x578a : 0x5710)))
            return loaded_loop_list_choice(b,cpu,cycles,fjp);
        bool termjp=cpu->pc==0x5a8cu || cpu->pc==0x5a8du ||
            cpu->pc==0x5a90u || cpu->pc==0x5a93u || cpu->pc==0x5a94u;
        bool termus=cpu->pc==0x5a0au || cpu->pc==0x5a0bu ||
            cpu->pc==0x5a0eu || cpu->pc==0x5a11u || cpu->pc==0x5a12u;
        if ((termjp || termus) &&
            (dir_frame(b,cpu->sp,0,termjp ? 0x578a : 0x5710) ||
             dir_frame(b,cpu->sp,1,termjp ? 0x578a : 0x5710)))
            return loaded_loop_list_terminator(b,cpu,cycles,termjp);
        bool tjp=cpu->pc>=0x5ca7u && cpu->pc<=0x5cb3u;
        bool tus=cpu->pc>=0x5c25u && cpu->pc<=0x5c31u;
        if ((tjp || tus) && (dir_frame(b,cpu->sp,0,tjp ? 0x5c9a : 0x5c18) ||
            dir_frame(b,cpu->sp,0,tjp ? 0x5b5e : 0x5adc) ||
            loaded_loop_term_frame(b,cpu->sp,0,tjp)))
            return loaded_loop_toggle_service(b,cpu,cycles,tjp);
        tjp=cpu->pc>=0x59e6u && cpu->pc<=0x5a12u;
        tus=cpu->pc>=0x5964u && cpu->pc<=0x5990u;
        if ((tjp || tus) && dir_frame(b,cpu->sp,0,tjp ? 0x578a : 0x5710))
            return loaded_loop_list_dispatch_tail(b,cpu,cycles,tjp);
        bool rjp=cpu->pc>=0x5d11u && cpu->pc<=0x5d20u;
        bool rus=cpu->pc>=0x5c8fu && cpu->pc<=0x5c9eu;
        if ((rjp || rus) && dir_frame(b,cpu->sp,0,rjp ? 0x59e5 : 0x5963))
            return loaded_loop_list_toggle_result(b,cpu,cycles,rjp);
        rjp=cpu->pc>=0x5d21u && cpu->pc<=0x5d31u;
        rus=cpu->pc>=0x5c9fu && cpu->pc<=0x5cafu;
        if ((rjp || rus) && (dir_frame(b,cpu->sp,0,rjp ? 0x5d15 : 0x5c93) ||
            dir_frame(b,cpu->sp,1,rjp ? 0x5d15 : 0x5c93)))
            return loaded_loop_list_toggle_wait(b,cpu,cycles,rjp);
        if ((cpu->pc==0x59e3u && dir_frame(b,cpu->sp,0,0x578a)) ||
            (cpu->pc==0x5961u && dir_frame(b,cpu->sp,0,0x5710)))
            return loaded_loop_list_toggle_call(b,cpu,cycles,cpu->pc==0x59e3u);
        bool jp=cpu->pc==0x5d0eu, us=cpu->pc==0x5c8cu;
        if ((jp || us) && dir_frame(b,cpu->sp,0,jp ? 0x59e5 : 0x5963))
            return loaded_loop_list_toggle_call(b,cpu,cycles,jp);
        jp=cpu->pc>=0x5c88u && cpu->pc<=0x5ca1u;
        us=cpu->pc>=0x5c06u && cpu->pc<=0x5c1fu;
        if ((jp || us) && dir_frame(b,cpu->sp,0,jp ? 0x5d10 : 0x5c8e))
            return loaded_loop_list_toggle(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x53d8u && cpu->pc<=0x53e7u;
        bool us=cpu->pc>=0x535eu && cpu->pc<=0x536du;
        if ((jp || us) && dir_frame(b,cpu->sp,0,jp ? 0x5505 : 0x548b))
            return loaded_loop_list_graphics_upload(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x54f4u && cpu->pc<=0x54fbu;
        bool us=cpu->pc>=0x547au && cpu->pc<=0x5481u;
        if ((jp || us) && (loaded_item_graphics_frame(b,cpu->sp,0,jp) ||
            loaded_item_graphics_frame(b,cpu->sp,1,jp) ||
            loaded_item_graphics_frame(b,cpu->sp,2,jp)))
            return loaded_loop_list_graphics_row(b,cpu,cycles,jp);
        jp=cpu->pc>=0x54fcu && cpu->pc<=0x550bu;
        us=cpu->pc>=0x5482u && cpu->pc<=0x5491u;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x54f5 : 0x547b) ||
            dir_frame(b,cpu->sp,1,jp ? 0x54f5 : 0x547b)))
            return loaded_loop_list_graphics_row_call(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x54efu && cpu->pc<=0x54fbu;
        bool us=cpu->pc>=0x5475u && cpu->pc<=0x5481u;
        if ((jp || us) && (loaded_item_graphics_frame(b,cpu->sp,0,jp) ||
            loaded_item_graphics_frame(b,cpu->sp,1,jp) ||
            loaded_item_graphics_frame(b,cpu->sp,2,jp)))
            return loaded_loop_list_graphics_delay_call(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x54b3u && cpu->pc<=0x54eeu;
        bool us=cpu->pc>=0x5439u && cpu->pc<=0x5473u;
        if ((jp || us) && dir_frame(b,cpu->sp,0,jp ? 0x5ce5 : 0x5c63))
            return loaded_loop_list_graphics_record(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5cdau && cpu->pc<=0x5ceau;
        bool us=cpu->pc>=0x5c58u && cpu->pc<=0x5c68u;
        if ((jp || us) && (loaded_loop_list_parent(b,cpu->sp,0,jp) ||
            loaded_loop_list_parent(b,cpu->sp,1,jp)))
            return loaded_loop_list_graphics_call(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5cebu && cpu->pc<=0x5d0eu;
        bool us=cpu->pc>=0x5c69u && cpu->pc<=0x5c8cu;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x5cd4 : 0x5c52) ||
            dir_frame(b,cpu->sp,1,jp ? 0x5cd4 : 0x5c52)))
            return loaded_loop_list_stream(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5cd1u && cpu->pc<=0x5cd8u;
        bool us=cpu->pc>=0x5c4fu && cpu->pc<=0x5c56u;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x5c56 : 0x5bd4) ||
            dir_frame(b,cpu->sp,1,jp ? 0x5c56 : 0x5bd4) ||
            dir_frame(b,cpu->sp,2,jp ? 0x5c56 : 0x5bd4) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5c9a : 0x5c18) ||
            dir_frame(b,cpu->sp,1,jp ? 0x5c9a : 0x5c18) ||
            dir_frame(b,cpu->sp,2,jp ? 0x5c9a : 0x5c18) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5c9f : 0x5c1d) ||
            dir_frame(b,cpu->sp,1,jp ? 0x5c9f : 0x5c1d) ||
            dir_frame(b,cpu->sp,2,jp ? 0x5c9f : 0x5c1d) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5a6c : 0x59ea) ||
            dir_frame(b,cpu->sp,1,jp ? 0x5a6c : 0x59ea) ||
            dir_frame(b,cpu->sp,2,jp ? 0x5a6c : 0x59ea) ||
            loaded_loop_world_choice_parent(b,cpu->sp,0,jp) ||
            loaded_loop_world_choice_parent(b,cpu->sp,1,jp) ||
            loaded_loop_world_choice_parent(b,cpu->sp,2,jp)))
            return loaded_loop_list_stream_call(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5cb6u && cpu->pc<=0x5cceu;
        bool us=cpu->pc>=0x5c34u && cpu->pc<=0x5c4cu;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x5c56 : 0x5bd4) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5c9a : 0x5c18) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5c9f : 0x5c1d) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5a6c : 0x59ea) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5b5e : 0x5adc) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5b72 : 0x5af0) ||
            loaded_loop_term_frame(b,cpu->sp,0,jp)))
            return loaded_loop_list_service_resume(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5caeu && cpu->pc<=0x5cb3u;
        bool us=cpu->pc>=0x5c2cu && cpu->pc<=0x5c31u;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x5c56 : 0x5bd4) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5c9f : 0x5c1d) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5a6c : 0x59ea) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5b5e : 0x5adc) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5b72 : 0x5af0)))
            return loaded_loop_list_service_call(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5c77u && cpu->pc<=0x5c87u;
        bool us=cpu->pc>=0x5bf5u && cpu->pc<=0x5c05u;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x5c53 : 0x5bd1) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5b6f : 0x5aed)))
            return loaded_loop_list_copy_fields(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5c68u && cpu->pc<=0x5c76u;
        bool us=cpu->pc>=0x5be6u && cpu->pc<=0x5bf4u;
        if ((jp || us) && (dir_frame(b,cpu->sp,1,jp ? 0x59e2 : 0x5960) ||
            dir_frame(b,cpu->sp,2,jp ? 0x59e2 : 0x5960) ||
            dir_frame(b,cpu->sp,3,jp ? 0x59e2 : 0x5960)))
            return loaded_loop_list_restore(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5de7u && cpu->pc<=0x5dffu;
        bool us=cpu->pc>=0x5d65u && cpu->pc<=0x5d7du;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x5c67 : 0x5be5) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5aa0 : 0x5a1e) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5af0 : 0x5a6e)))
            return loaded_loop_list_scan(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5b86u && cpu->pc<=0x5b9cu;
        bool us=cpu->pc>=0x5b04u && cpu->pc<=0x5b1au;
        if ((jp || us) && dir_frame(b,cpu->sp,0,jp ? 0x5c64 : 0x5be2))
            return loaded_loop_list_decode(b,cpu,cycles,jp);
        jp=cpu->pc==0x5c65u; us=cpu->pc==0x5be3u;
        if ((jp || us) && dir_frame(b,cpu->sp,3,jp ? 0x59e2 : 0x5960))
            return loaded_loop_list_scan_call(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=(cpu->pc>=0x5b74u && cpu->pc<=0x5b7bu) ||
            (cpu->pc>=0x5c59u && cpu->pc<=0x5c62u);
        bool us=(cpu->pc>=0x5af2u && cpu->pc<=0x5af9u) ||
            (cpu->pc>=0x5bd7u && cpu->pc<=0x5be0u);
        if ((jp && (dir_frame(b,cpu->sp,0,0x5c5b) ||
            dir_frame(b,cpu->sp,0,0x5aea) || dir_frame(b,cpu->sp,0,0x5ab3) || dir_frame(b,cpu->sp,1,0x59e2) || dir_frame(b,cpu->sp,2,0x59e2) || dir_frame(b,cpu->sp,3,0x59e2))) ||
            (us && (dir_frame(b,cpu->sp,0,0x5bd9) ||
             dir_frame(b,cpu->sp,0,0x5a68) || dir_frame(b,cpu->sp,0,0x5a31) || dir_frame(b,cpu->sp,1,0x5960) || dir_frame(b,cpu->sp,2,0x5960) || dir_frame(b,cpu->sp,3,0x5960))))
            return loaded_loop_list_read_word(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5c32u && cpu->pc<=0x5c5bu;
        bool us=cpu->pc>=0x5bb0u && cpu->pc<=0x5bd9u;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x59e2 : 0x5960) ||
            dir_frame(b,cpu->sp,1,jp ? 0x59e2 : 0x5960)))
            return loaded_loop_list_fields(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x59d5u && cpu->pc<=0x59e3u;
        bool us=cpu->pc>=0x5953u && cpu->pc<=0x5961u;
        if ((jp || us) && dir_frame(b,cpu->sp,0,jp ? 0x578a : 0x5710))
            return loaded_loop_list_dispatch(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5d9bu && cpu->pc<=0x5db8u;
        bool us=cpu->pc>=0x5d19u && cpu->pc<=0x5d36u;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x59d4 : 0x5952) ||
            dir_frame(b,cpu->sp,1,jp ? 0x59d4 : 0x5952) ||
            dir_frame(b,cpu->sp,2,jp ? 0x59d4 : 0x5952) ||
            dir_frame(b,cpu->sp,3,jp ? 0x59d4 : 0x5952) ||
            dir_frame(b,cpu->sp,4,jp ? 0x59d4 : 0x5952)))
            return loaded_loop_list_finish(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5dc9u && cpu->pc<=0x5dd9u;
        bool us=cpu->pc>=0x5d47u && cpu->pc<=0x5d57u;
        if ((jp || us) && dir_frame(b,cpu->sp,0,jp ? 0x5d9a : 0x5d18))
            return loaded_loop_list_byte(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5b86u && cpu->pc<=0x5b9cu;
        bool us=cpu->pc>=0x5b04u && cpu->pc<=0x5b1au;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x5d97 : 0x5d15) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5c64 : 0x5be2) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5aed : 0x5a6b) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5ab0 : 0x5a2e) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5b11 : 0x5a8f) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5b43 : 0x5ac1)))
            return loaded_loop_list_decode(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5d7au && cpu->pc<=0x5d9au;
        bool us=cpu->pc>=0x5cf8u && cpu->pc<=0x5d18u;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x59d4 : 0x5952) ||
            dir_frame(b,cpu->sp,1,jp ? 0x59d4 : 0x5952) ||
            dir_frame(b,cpu->sp,2,jp ? 0x59d4 : 0x5952) ||
            dir_frame(b,cpu->sp,3,jp ? 0x59d4 : 0x5952) ||
            dir_frame(b,cpu->sp,4,jp ? 0x59d4 : 0x5952)))
            return loaded_loop_list_type(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x59aau && cpu->pc<=0x59d2u;
        bool us=cpu->pc>=0x5928u && cpu->pc<=0x5950u;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x578a : 0x5710) ||
            dir_frame(b,cpu->sp,1,jp ? 0x578a : 0x5710) ||
            dir_frame(b,cpu->sp,2,jp ? 0x578a : 0x5710)))
            return loaded_loop_list_addresses(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=(cpu->pc==0x59a7u || (cpu->pc>=0x57c5u && cpu->pc<=0x57dau));
        bool us=(cpu->pc==0x5925u || (cpu->pc>=0x574bu && cpu->pc<=0x5760u));
        if ((jp && (loaded_loop_outer(b,cpu->sp,8,0x5729) ||
             dir_frame(b,cpu->sp,0,0x59a9))) ||
            (us && (loaded_loop_outer(b,cpu->sp,8,0x56af) ||
             dir_frame(b,cpu->sp,0,0x5927))))
            return loaded_loop_list_copy(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5d32u && cpu->pc<=0x5d40u;
        bool us=cpu->pc>=0x5cb0u && cpu->pc<=0x5cbeu;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x59a6 : 0x5924) ||
            dir_frame(b,cpu->sp,1,jp ? 0x59a6 : 0x5924) ||
            dir_frame(b,cpu->sp,2,jp ? 0x59a6 : 0x5924) ||
            dir_frame(b,cpu->sp,3,jp ? 0x59a6 : 0x5924) ||
            loaded_loop_term_wait_frame(b,cpu->sp,0,jp) ||
            loaded_loop_term_wait_frame(b,cpu->sp,1,jp) ||
            loaded_loop_term_wait_frame(b,cpu->sp,2,jp) ||
            loaded_loop_term_wait_frame(b,cpu->sp,3,jp)))
            return loaded_loop_list_wait(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        (cpu->pc==0xe063u || (cpu->pc>=0xe49au && cpu->pc<=0xe503u))) {
        unsigned depth=(cpu->pc==0xe4abu || cpu->pc==0xe4c2u) ? 1u : 0u;
        static const uint8_t record_joy_call[]={0x20,0x63,0xe0};
        if ((dir_frame(b,cpu->sp,depth,0x5049) &&
             loaded_loop_record_parent(b,cpu->sp,depth+2u,true) &&
             loaded_cd_code_matches(b,0x5047,record_joy_call,sizeof record_joy_call)) ||
            (dir_frame(b,cpu->sp,depth,0x5042) &&
             loaded_loop_record_parent(b,cpu->sp,depth+2u,false) &&
             loaded_cd_code_matches(b,0x5040,record_joy_call,sizeof record_joy_call)))
            return theron_v1_native_joy_call_step(b,cpu,cycles) ?
                THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
        if (dir_frame(b,cpu->sp,depth,0x5d37) || dir_frame(b,cpu->sp,depth,0x5cb5) ||
            dir_frame(b,cpu->sp,depth,0x5d18) || dir_frame(b,cpu->sp,depth,0x5c96))
            return theron_v1_native_joy_call_step(b,cpu,cycles) ?
                THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool calljp=cpu->pc==0x5788u && loaded_loop_outer(b,cpu->sp,4,0x5729);
        bool callus=cpu->pc==0x570eu && loaded_loop_outer(b,cpu->sp,4,0x56af);
        if (calljp || callus) return loaded_loop_list_service_enter(b,cpu,cycles,calljp);
        bool jp=cpu->pc>=0x599eu && cpu->pc<=0x59a4u;
        bool us=cpu->pc>=0x591cu && cpu->pc<=0x5922u;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x578a : 0x5710) ||
            dir_frame(b,cpu->sp,1,jp ? 0x578a : 0x5710) ||
            dir_frame(b,cpu->sp,2,jp ? 0x578a : 0x5710)))
            return loaded_loop_list_service_enter(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x578bu && cpu->pc<=0x57a5u;
        bool us=cpu->pc>=0x5711u && cpu->pc<=0x572bu;
        if ((jp || us) && loaded_loop_outer(b,cpu->sp,
            ((uint16_t)(cpu->pc-(jp ? 0x578b : 0x5711)))<=1u ? 4u :
            ((uint16_t)(cpu->pc-(jp ? 0x578b : 0x5711)))<=4u ? 3u :
            ((uint16_t)(cpu->pc-(jp ? 0x578b : 0x5711)))<=8u ? 2u :
            ((uint16_t)(cpu->pc-(jp ? 0x578b : 0x5711)))<=18u ? 3u :
            ((uint16_t)(cpu->pc-(jp ? 0x578b : 0x5711)))<=19u ? 2u :
            ((uint16_t)(cpu->pc-(jp ? 0x578b : 0x5711)))<=22u ? 1u : 0u,
            jp ? 0x5729 : 0x56af))
            return loaded_loop_list_resume(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x57a6u && cpu->pc<=0x57b8u;
        bool us=cpu->pc>=0x572cu && cpu->pc<=0x573eu;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x5787 : 0x570d) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5799 : 0x571f)))
            return loaded_loop_list_swap(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x577eu && cpu->pc<=0x5786u;
        bool us=cpu->pc>=0x5704u && cpu->pc<=0x570cu;
        if ((jp || us) && (loaded_loop_outer(b,cpu->sp,2,jp ? 0x5729 : 0x56af) ||
            loaded_loop_outer(b,cpu->sp,3,jp ? 0x5729 : 0x56af) ||
            loaded_loop_outer(b,cpu->sp,4,jp ? 0x5729 : 0x56af)))
            return loaded_loop_list_save(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x57b9u && cpu->pc<=0x57c4u;
        bool us=cpu->pc>=0x573fu && cpu->pc<=0x574au;
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x577d : 0x5703) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5795 : 0x571b)))
            return loaded_loop_list_word(b,cpu,cycles,jp,false);
        jp=cpu->pc>=0x57dbu && cpu->pc<=0x57f7u;
        us=cpu->pc>=0x5761u && cpu->pc<=0x577du;
        if ((jp || us) && dir_frame(b,cpu->sp,0,jp ? 0x57c3 : 0x5749))
            return loaded_loop_list_word(b,cpu,cycles,jp,true);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5761u && cpu->pc<=0x577cu;
        bool us=cpu->pc>=0x56e7u && cpu->pc<=0x5702u;
        if ((jp || us) && (loaded_loop_outer(b,cpu->sp,0,jp ? 0x5729 : 0x56af) ||
            loaded_loop_outer(b,cpu->sp,1,jp ? 0x5729 : 0x56af) ||
            loaded_loop_outer(b,cpu->sp,2,jp ? 0x5729 : 0x56af)))
            return loaded_loop_next_list(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=(cpu->pc==0x5130u || (cpu->pc>=0x5141u && cpu->pc<=0x514cu) ||
            (cpu->pc>=0x51c0u && cpu->pc<=0x51cdu) || (cpu->pc>=0x51a8u && cpu->pc<=0x51b2u));
        bool us=(cpu->pc==0x50fbu || (cpu->pc>=0x510bu && cpu->pc<=0x5116u) ||
            (cpu->pc>=0x518au && cpu->pc<=0x5197u) || (cpu->pc>=0x5172u && cpu->pc<=0x517cu));
        if ((jp || us) && (dir_frame(b,cpu->sp,0,jp ? 0x5117 : 0x50e5) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5131 : 0x50fc) ||
            dir_frame(b,cpu->sp,0,jp ? 0x5142 : 0x510c) ||
            dir_frame(b,cpu->sp,1,jp ? 0x5131 : 0x50fc) ||
            dir_frame(b,cpu->sp,2,jp ? 0x5131 : 0x50fc) ||
            dir_frame(b,cpu->sp,0,jp ? 0x514c : 0x5116)))
            return loaded_record_selected_index_tail(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x512au && cpu->pc<=0x5140u && dir_frame(b,cpu->sp,0,0x5117)) ||
         (cpu->pc>=0x50f5u && cpu->pc<=0x510au && dir_frame(b,cpu->sp,0,0x50e5))))
        return loaded_record_selected_nested(b,cpu,cycles,cpu->pc>=0x512au);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5111u && cpu->pc<=0x5129u &&
            dir_frame(b,cpu->sp,0,0x50b0);
        bool us=cpu->pc>=0x50dfu && cpu->pc<=0x50f4u &&
            dir_frame(b,cpu->sp,0,0x5090);
        if (jp || us) return loaded_record_advance_selected(b,cpu,cycles,jp);
        jp=(cpu->pc==0x50b1u || cpu->pc==0x50b3u || cpu->pc==0x50b4u) &&
            dir_frame(b,cpu->sp,0,0x5032);
        us=(cpu->pc==0x5091u || cpu->pc==0x5093u || cpu->pc==0x5094u) &&
            dir_frame(b,cpu->sp,0,0x502b);
        if (jp || us) return loaded_record_selected_return(b,cpu,cycles,jp);
        jp=cpu->pc>=0x508bu && cpu->pc<=0x5096u &&
            dir_frame(b,cpu->sp,0,0x50b2);
        us=cpu->pc>=0x507eu && cpu->pc<=0x5084u &&
            dir_frame(b,cpu->sp,0,0x5092);
        if (jp || us) return loaded_loop_record_increment(b,cpu,cycles,jp);
        jp=cpu->pc==0x5025u && dir_frame(b,cpu->sp,0,0x58d4);
        us=cpu->pc==0x501eu && dir_frame(b,cpu->sp,0,0x585a);
        if (jp || us) return loaded_loop_record_test(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x55d2u && cpu->pc<=0x5606u &&
          (dir_frame(b,cpu->sp,0,0x559a) || dir_frame(b,cpu->sp,1,0x559a) ||
           dir_frame(b,cpu->sp,2,0x559a) || dir_frame(b,cpu->sp,3,0x559a) ||
           dir_frame(b,cpu->sp,4,0x559a))) ||
         (cpu->pc>=0x5558u && cpu->pc<=0x558cu &&
          (dir_frame(b,cpu->sp,0,0x5520) || dir_frame(b,cpu->sp,1,0x5520) ||
           dir_frame(b,cpu->sp,2,0x5520) || dir_frame(b,cpu->sp,3,0x5520) ||
           dir_frame(b,cpu->sp,4,0x5520)))))
        return loaded_item_callback_resume(b,cpu,cycles,cpu->pc>=0x55d2u);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        if ((cpu->pc>=0x561fu && cpu->pc<=0x5623u &&
             (dir_frame(b,cpu->sp,0,0x55d1) || dir_frame(b,cpu->sp,0,0x5605))) ||
            (cpu->pc>=0x5624u && cpu->pc<=0x562fu &&
             dir_frame(b,cpu->sp,0,0x5620)) ||
            (cpu->pc>=0x55a5u && cpu->pc<=0x55a9u &&
             (dir_frame(b,cpu->sp,0,0x5557) || dir_frame(b,cpu->sp,0,0x558b))) ||
            (cpu->pc>=0x55aau && cpu->pc<=0x55b5u &&
             dir_frame(b,cpu->sp,0,0x55a6)))
            return loaded_item_row_increment(b,cpu,cycles,cpu->pc>=0x561fu);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=(cpu->pc>=0x560bu && cpu->pc<=0x561eu) ||
            (cpu->pc>=0x5251u && cpu->pc<=0x525cu) ||
            (cpu->pc>=0x5624u && cpu->pc<=0x562fu);
        bool us=(cpu->pc>=0x5591u && cpu->pc<=0x55a4u) ||
            (cpu->pc>=0x5213u && cpu->pc<=0x521eu) ||
            (cpu->pc>=0x55aau && cpu->pc<=0x55b5u);
        if ((jp && (dir_frame(b,cpu->sp,0,0x55d1) || dir_frame(b,cpu->sp,0,0x5605) || dir_frame(b,cpu->sp,1,0x55d1) || dir_frame(b,cpu->sp,1,0x5605) ||
              dir_frame(b,cpu->sp,0,0x560d) || dir_frame(b,cpu->sp,0,0x561a) ||
              dir_frame(b,cpu->sp,0,0x560f))) ||
            (us && (dir_frame(b,cpu->sp,0,0x5557) || dir_frame(b,cpu->sp,0,0x558b) || dir_frame(b,cpu->sp,1,0x5557) || dir_frame(b,cpu->sp,1,0x558b) ||
              dir_frame(b,cpu->sp,0,0x5593) || dir_frame(b,cpu->sp,0,0x55a0) ||
              dir_frame(b,cpu->sp,0,0x5595))))
            return loaded_item_row_advance(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=(cpu->pc>=0x5649u && cpu->pc<=0x5659u) ||
            (cpu->pc>=0x5669u && cpu->pc<=0x566fu) ||
            cpu->pc==0x5670u || cpu->pc==0x5672u;
        bool us=(cpu->pc>=0x55cfu && cpu->pc<=0x55dfu) ||
            (cpu->pc>=0x55efu && cpu->pc<=0x55f5u) ||
            cpu->pc==0x55f6u || cpu->pc==0x55f8u;
        if ((jp && (dir_tail_frame(b,cpu->sp,4,true) || dir_tail_frame(b,cpu->sp,3,true) ||
              dir_tail_frame(b,cpu->sp,2,true) || dir_tail_frame(b,cpu->sp,1,true) ||
              dir_tail_frame(b,cpu->sp,0,true) || dir_frame(b,cpu->sp,0,0x564a) ||
              dir_frame(b,cpu->sp,0,0x564c))) ||
            (us && (dir_tail_frame(b,cpu->sp,4,false) || dir_tail_frame(b,cpu->sp,3,false) ||
              dir_tail_frame(b,cpu->sp,2,false) || dir_tail_frame(b,cpu->sp,1,false) ||
              dir_tail_frame(b,cpu->sp,0,false) || dir_frame(b,cpu->sp,0,0x55d0) ||
              dir_frame(b,cpu->sp,0,0x55d2))))
            return loaded_item_tail_restore(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        if ((cpu->pc==0x5647u && dir_tail_frame(b,cpu->sp,4,true)) ||
            (cpu->pc==0x565au && dir_frame(b,cpu->sp,0,0x5648)) ||
            (cpu->pc==0x55cdu && dir_tail_frame(b,cpu->sp,4,false)) ||
            (cpu->pc==0x55e0u && dir_frame(b,cpu->sp,0,0x55ce)))
            return loaded_item_tail_nested(b,cpu,cycles);
        if ((cpu->pc>=0x565cu && cpu->pc<=0x5668u &&
             (dir_frame(b,cpu->sp,0,0x5648) || dir_frame(b,cpu->sp,0,0x565d))) ||
            (cpu->pc>=0x55e2u && cpu->pc<=0x55eeu &&
             (dir_frame(b,cpu->sp,0,0x55ce) || dir_frame(b,cpu->sp,0,0x55e3))))
            return loaded_item_tail_repeat(b,cpu,cycles);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x563eu && cpu->pc<=0x5646u &&
          (dir_tail_frame(b,cpu->sp,4,true))) ||
         (cpu->pc>=0x55c4u && cpu->pc<=0x55ccu &&
          dir_tail_frame(b,cpu->sp,4,false)) ||
         ((cpu->pc>=0x5662u && cpu->pc<=0x566fu) &&
          (dir_frame(b,cpu->sp,0,0x5644) || dir_frame(b,cpu->sp,0,0x5646))) ||
         ((cpu->pc>=0x55e8u && cpu->pc<=0x55f5u) &&
          (dir_frame(b,cpu->sp,0,0x55ca) || dir_frame(b,cpu->sp,0,0x55cc)))))
        return loaded_item_tail_loop(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        if ((cpu->pc>=0x551au && cpu->pc<=0x5528u && dir_frame(b,cpu->sp,0,0x5674)) ||
            (cpu->pc>=0x54a0u && cpu->pc<=0x54aeu &&
             (dir_frame(b,cpu->sp,0,0x55fa) || dir_frame(b,cpu->sp,0,0x5251) || dir_frame(b,cpu->sp,0,0x5488))) ||
            (cpu->pc>=0x551au && cpu->pc<=0x5528u &&
             (dir_frame(b,cpu->sp,0,0x529d) || dir_frame(b,cpu->sp,0,0x5502))))
            return loaded_item_vdc_callback(b,cpu,cycles,cpu->pc>=0x551au);
        if ((cpu->pc>=0x5675u && cpu->pc<=0x5684u &&
             (dir_frame(b,cpu->sp,0,0x563d) || dir_frame(b,cpu->sp,0,0x5676) ||
              dir_frame(b,cpu->sp,0,0x52a2))) ||
            (cpu->pc>=0x55fbu && cpu->pc<=0x560au &&
             (dir_frame(b,cpu->sp,0,0x55c3) || dir_frame(b,cpu->sp,0,0x55fc) ||
              dir_frame(b,cpu->sp,0,0x5254))))
            return loaded_item_vdc_tail(b,cpu,cycles,cpu->pc>=0x5675u);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((((cpu->pc>=0x5630u && cpu->pc<=0x563cu) &&
            (dir_tail_frame(b,cpu->sp,0,true) || dir_tail_frame(b,cpu->sp,1,true) ||
             dir_tail_frame(b,cpu->sp,2,true) || dir_tail_frame(b,cpu->sp,3,true) ||
             dir_tail_frame(b,cpu->sp,4,true))) ||
          ((cpu->pc>=0x55b6u && cpu->pc<=0x55c2u) &&
            (dir_tail_frame(b,cpu->sp,0,false) || dir_tail_frame(b,cpu->sp,1,false) ||
             dir_tail_frame(b,cpu->sp,2,false) || dir_tail_frame(b,cpu->sp,3,false) ||
             dir_tail_frame(b,cpu->sp,4,false))) ||
          ((cpu->pc==0x5670u || cpu->pc==0x5672u) && (dir_frame(b,cpu->sp,0,0x563d) || dir_frame(b,cpu->sp,0,0x565b))) ||
          ((cpu->pc==0x55f6u || cpu->pc==0x55f8u) && (dir_frame(b,cpu->sp,0,0x55c3) || dir_frame(b,cpu->sp,0,0x55e1))))))
        return loaded_item_callback_dispatch(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc==0x5609u && dir_frame(b,cpu->sp,0,0x5605)) ||
         (cpu->pc==0x558fu && dir_frame(b,cpu->sp,0,0x558b))))
        return loaded_item_callback_next(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc==0x55d0u && dir_frame(b,cpu->sp,4,0x559a)) ||
         (cpu->pc==0x5609u && dir_frame(b,cpu->sp,0,0x55d1) &&
          dir_frame(b,cpu->sp,6,0x559a)) ||
         (cpu->pc==0x5556u && dir_frame(b,cpu->sp,4,0x5520)) ||
         (cpu->pc==0x558fu && dir_frame(b,cpu->sp,0,0x5557) &&
          dir_frame(b,cpu->sp,6,0x5520))))
        return loaded_item_callback_next(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        cpu->pc>=0x4f7au && cpu->pc<=0x4f88u &&
        (dir_frame(b,cpu->sp,0,0x55cf) || dir_frame(b,cpu->sp,1,0x55cf) ||
         dir_frame(b,cpu->sp,2,0x55cf) || dir_frame(b,cpu->sp,0,0x5555) ||
         dir_frame(b,cpu->sp,1,0x5555) || dir_frame(b,cpu->sp,2,0x5555) || dir_frame(b,cpu->sp,0,0x5d2c) ||
         dir_frame(b,cpu->sp,1,0x5d2c) || dir_frame(b,cpu->sp,2,0x5d2c) ||
         dir_frame(b,cpu->sp,0,0x5caa) || dir_frame(b,cpu->sp,1,0x5caa) ||
         dir_frame(b,cpu->sp,2,0x5caa)))
        return loaded_item_callback_body(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x55adu && cpu->pc<=0x55cdu &&
          (dir_frame(b,cpu->sp,0,0x559a) || dir_frame(b,cpu->sp,1,0x559a) ||
           dir_frame(b,cpu->sp,2,0x559a) || dir_frame(b,cpu->sp,3,0x559a) ||
           dir_frame(b,cpu->sp,4,0x559a))) ||
         (cpu->pc>=0x5533u && cpu->pc<=0x5553u &&
          (dir_frame(b,cpu->sp,0,0x5520) || dir_frame(b,cpu->sp,1,0x5520) ||
           dir_frame(b,cpu->sp,2,0x5520) || dir_frame(b,cpu->sp,3,0x5520) ||
           dir_frame(b,cpu->sp,4,0x5520)))))
        return loaded_item_callback(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        if ((cpu->pc>=0x5599u && cpu->pc<=0x55aau &&
             (dir_frame(b,cpu->sp,0,0x555b) || dir_frame(b,cpu->sp,2,0x555b))) ||
            (cpu->pc>=0x551fu && cpu->pc<=0x5530u &&
             (dir_frame(b,cpu->sp,0,0x54e1) || dir_frame(b,cpu->sp,2,0x54e1))))
            return loaded_item_caller(b,cpu,cycles);
        if ((cpu->pc>=0x52c6u && cpu->pc<=0x52d8u && dir_frame(b,cpu->sp,0,0x55ac)) ||
            (cpu->pc>=0x526du && cpu->pc<=0x527fu && dir_frame(b,cpu->sp,0,0x5532)))
            return loaded_item_row_service(b,cpu,cycles);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x56ceu && cpu->pc<=0x56d0u && dir_frame(b,cpu->sp,0,0x5598)) ||
         (cpu->pc>=0x5654u && cpu->pc<=0x5656u && dir_frame(b,cpu->sp,0,0x551e))))
        return loaded_item_row_branch(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x56adu && cpu->pc<=0x56cdu &&
          (dir_frame(b,cpu->sp,0,0x5598) || dir_frame(b,cpu->sp,1,0x5598) ||
           dir_frame(b,cpu->sp,2,0x5598) || dir_frame(b,cpu->sp,3,0x5598))) ||
         (cpu->pc>=0x5633u && cpu->pc<=0x5653u &&
          (dir_frame(b,cpu->sp,0,0x551e) || dir_frame(b,cpu->sp,1,0x551e) ||
           dir_frame(b,cpu->sp,2,0x551e) || dir_frame(b,cpu->sp,3,0x551e)))))
        return loaded_item_advance_row(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        if ((cpu->pc>=0x53b2u && cpu->pc<=0x53e7u &&
             (dir_frame(b,cpu->sp,0,0x534e) || dir_frame(b,cpu->sp,1,0x534e) ||
              dir_frame(b,cpu->sp,2,0x534e) || dir_frame(b,cpu->sp,3,0x534e) || dir_frame(b,cpu->sp,0,0x53c6))) ||
            (cpu->pc>=0x5338u && cpu->pc<=0x536du &&
             (dir_frame(b,cpu->sp,0,0x52d8) || dir_frame(b,cpu->sp,1,0x52d8) ||
              dir_frame(b,cpu->sp,2,0x52d8) || dir_frame(b,cpu->sp,3,0x52d8) || dir_frame(b,cpu->sp,0,0x534c))))
            return loaded_item_vdc_row(b,cpu,cycles);
        if ((cpu->pc>=0x534fu && cpu->pc<=0x5353u &&
             (dir_frame(b,cpu->sp,0,0x56ac) || dir_frame(b,cpu->sp,1,0x56ac) ||
              dir_frame(b,cpu->sp,0,0x5308) || dir_frame(b,cpu->sp,1,0x5308))) ||
            (cpu->pc==0x52d9u && (dir_frame(b,cpu->sp,0,0x5632) || dir_frame(b,cpu->sp,0,0x5292))))
            return loaded_item_row_return(b,cpu,cycles);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x537cu && cpu->pc<=0x53b0u &&
          (dir_frame(b,cpu->sp,1,0x534e) || dir_frame(b,cpu->sp,2,0x534e) ||
           dir_frame(b,cpu->sp,3,0x534e))) ||
         (cpu->pc>=0x5302u && cpu->pc<=0x5336u &&
          (dir_frame(b,cpu->sp,1,0x52d8) || dir_frame(b,cpu->sp,2,0x52d8) ||
           dir_frame(b,cpu->sp,3,0x52d8)))))
        return loaded_item_plane(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x5354u && cpu->pc<=0x5376u &&
          (dir_frame(b,cpu->sp,0,0x537b) || dir_frame(b,cpu->sp,1,0x537b) ||
           dir_frame(b,cpu->sp,2,0x537b))) ||
         (cpu->pc>=0x52dau && cpu->pc<=0x52fcu &&
          (dir_frame(b,cpu->sp,0,0x5301) || dir_frame(b,cpu->sp,1,0x5301) ||
           dir_frame(b,cpu->sp,2,0x5301)))))
        return loaded_item_row_fill(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        if ((cpu->pc>=0x533eu && cpu->pc<=0x534du &&
             (dir_frame(b,cpu->sp,0,0x56ac) || dir_frame(b,cpu->sp,1,0x56ac) ||
              dir_frame(b,cpu->sp,0,0x5308) || dir_frame(b,cpu->sp,1,0x5308))) ||
            (cpu->pc>=0x52c8u && cpu->pc<=0x52d6u &&
             (dir_frame(b,cpu->sp,0,0x5632) || dir_frame(b,cpu->sp,0,0x5292))))
            return loaded_item_geometry_row(b,cpu,cycles);
        if ((cpu->pc>=0x5377u && cpu->pc<=0x537bu &&
             (dir_frame(b,cpu->sp,0,0x534e) || dir_frame(b,cpu->sp,1,0x534e))) ||
            (cpu->pc>=0x52fdu && cpu->pc<=0x5301u &&
             (dir_frame(b,cpu->sp,0,0x52d8) || dir_frame(b,cpu->sp,1,0x52d8))))
            return loaded_item_row_call(b,cpu,cycles);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x56a9u && cpu->pc<=0x56aau && dir_frame(b,cpu->sp,3,0x5598)) ||
         (cpu->pc>=0x562fu && cpu->pc<=0x5630u && dir_frame(b,cpu->sp,3,0x551e))))
        return loaded_item_geometry_call(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x5318u && cpu->pc<=0x533du &&
          (dir_frame(b,cpu->sp,0,0x56a8) || dir_frame(b,cpu->sp,0,0x5304))) ||
         (cpu->pc>=0x52a2u && cpu->pc<=0x52c7u &&
          (dir_frame(b,cpu->sp,0,0x562e) || dir_frame(b,cpu->sp,0,0x528e)))))
        return loaded_item_geometry(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        if (((cpu->pc>=0x5685u && cpu->pc<=0x56a4u) ||
             (cpu->pc>=0x560bu && cpu->pc<=0x562au)) &&
            (dir_frame(b,cpu->sp,0,0x5598) || dir_frame(b,cpu->sp,0,0x551e) ||
             dir_frame(b,cpu->sp,1,0x5598) || dir_frame(b,cpu->sp,1,0x551e) ||
             dir_frame(b,cpu->sp,2,0x5598) || dir_frame(b,cpu->sp,2,0x551e) ||
             dir_frame(b,cpu->sp,3,0x5598) || dir_frame(b,cpu->sp,3,0x551e)))
            return loaded_item_pointer_setup(b,cpu,cycles);
        if (((cpu->pc>=0x56d1u && cpu->pc<=0x56e0u && dir_frame(b,cpu->sp,0,0x56a5)) ||
             (cpu->pc>=0x5657u && cpu->pc<=0x5666u && dir_frame(b,cpu->sp,0,0x562b))))
            return loaded_item_copy_pairs(b,cpu,cycles);
        if ((cpu->pc==0x56a6u || cpu->pc==0x562cu) &&
            (dir_frame(b,cpu->sp,3,0x5598) || dir_frame(b,cpu->sp,3,0x551e)))
            return loaded_item_call_helper(b,cpu,cycles);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        if ((cpu->pc>=0x5529u && cpu->pc<=0x553eu && dir_frame(b,cpu->sp,0,0x558b)) ||
            (cpu->pc>=0x54afu && cpu->pc<=0x54c4u && dir_frame(b,cpu->sp,0,0x5511)))
            return loaded_item_indexed(b,cpu,cycles);
        if ((cpu->pc>=0x558cu && cpu->pc<=0x5599u && dir_frame(b,cpu->sp,0,0x555b)) ||
            (cpu->pc>=0x5512u && cpu->pc<=0x551fu && dir_frame(b,cpu->sp,0,0x54e1)))
            return loaded_item_call_next(b,cpu,cycles);

        if ((cpu->pc>=0x5569u && cpu->pc<=0x557du && dir_frame(b,cpu->sp,0,0x555b)) ||
            (cpu->pc>=0x54efu && cpu->pc<=0x5503u && dir_frame(b,cpu->sp,0,0x54e1)))
            return loaded_item_guard(b,cpu,cycles);
        if ((cpu->pc>=0x557eu && cpu->pc<=0x558au && dir_frame(b,cpu->sp,0,0x555b)) ||
            (cpu->pc>=0x5504u && cpu->pc<=0x5510u && dir_frame(b,cpu->sp,0,0x54e1)))
            return loaded_item_prepare(b,cpu,cycles);
    }
    if(cpu && b && b->mpr[3]==0x68 &&
       ((cpu->pc>=0x5471u && cpu->pc<=0x547cu &&
          (dir_frame(b,cpu->sp,0,0x5557) || dir_frame(b,cpu->sp,0,0x5cb5))) ||
        (cpu->pc>=0x53f7u && cpu->pc<=0x5402u &&
          (dir_frame(b,cpu->sp,0,0x54dd) || dir_frame(b,cpu->sp,0,0x5c33)))))
        return loaded_item_return(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && cpu->pc>=0x4653u && cpu->pc<=0x4671u)
        return loaded_stage_4653(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 &&
        ((cpu->pc>=0x42fbu && cpu->pc<=0x4304u) ||
         (cpu->pc>=0x4305u && cpu->pc<=0x4313u) ||
         (cpu->pc>=0x4b00u && cpu->pc<=0x4b0eu &&
          (dir_frame(b,cpu->sp,0,0x4301) || dir_frame(b,cpu->sp,0,0x465d)))))
        return loaded_stage_dispatch(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 &&
        ((cpu->pc>=0x41d8u && cpu->pc<=0x41f6u) ||
         (cpu->pc>=0x4203u && cpu->pc<=0x4213u) ||
         (cpu->pc>=0x41f8u && cpu->pc<=0x4202u &&
          (dir_frame(b,cpu->sp,0,0x41d9) || dir_frame(b,cpu->sp,0,0x41df) ||
           dir_frame(b,cpu->sp,0,0x41e7)))))
        return loaded_stage_compare(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 &&
        (cpu->pc==0x46b8u || cpu->pc==0x46b9u || cpu->pc==0x46bbu ||
         cpu->pc==0x46bdu || cpu->pc==0x46bfu || cpu->pc==0x46c2u ||
         cpu->pc==0x46c4u || cpu->pc==0x46c7u))
        return loaded_stage_stream_test(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 &&
        ((cpu->pc>=0x5e27u && cpu->pc<=0x5e5eu) ||
         (cpu->pc>=0x5e57u && cpu->pc<=0x5e8eu)) &&
        (dir_frame(b,cpu->sp,0,0x42f7) || dir_frame(b,cpu->sp,2,0x42f7) ||
         dir_frame(b,cpu->sp,0,0x46c6) || dir_frame(b,cpu->sp,2,0x46c6)))
        return loaded_stage_palette(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && cpu->pc>=0x42d3u && cpu->pc<=0x42f8u)
        return loaded_stage_parameters(b,cpu,cycles);
    if (cpu && b && b->mpr[3]==0x81 && cpu->pc>=0x74f2u && cpu->pc<=0x7508u)
        return loaded_bank_clear(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && cpu->pc>=0x468fu && cpu->pc<=0x469au)
        return loaded_stage_vblank(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
        cpu->pc>=0x6e80u && cpu->pc<=0x6e97u)
        return loaded_pad_far(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
        ((cpu->pc>=0x6e3eu && cpu->pc<=0x6e7fu) ||
         (cpu->pc>=0x7549u && cpu->pc<=0x7553u)))
        return loaded_pad_loop(b,cpu,cycles);

    if (cpu && b && b->mpr[2]==0x82 &&
        ((cpu->pc>=0x4984u && cpu->pc<=0x49bau) ||
         (cpu->pc>=0x4bb0u && cpu->pc<=0x4c0cu && dir_frame(b,cpu->sp,0,0x4986))))
        return loaded_sprite_scroll(b,cpu,cycles);

    if (cpu && b && b->mpr[2]==0x82 && cpu->pc>=0x5df5u && cpu->pc<=0x5e15u &&
        dir_frame(b,cpu->sp,0,0x5d67) && dir_frame(b,cpu->sp,3,0x4983))
        return loaded_sprite_palette(b,cpu,cycles);

    if (cpu && b && b->mpr[2]==0x82 && cpu->pc>=0x5d93u && cpu->pc<=0x5ddau)
        return loaded_sprite_expand(b,cpu,cycles);

    if (cpu && b && b->mpr[2]==0x82 && cpu->pc>=0x5d4fu && cpu->pc<=0x5d92u)
        return loaded_sprite_tick(b,cpu,cycles);

    if (cpu && b && b->mpr[2]==0x82 && cpu->pc>=0x5ddbu && cpu->pc<=0x5df4u)
        return loaded_sprite_counters(b,cpu,cycles);

    if (cpu && b && b->mpr[2]==0x82 && cpu->pc>=0x5214u && cpu->pc<=0x5245u &&
        dir_frame(b,cpu->sp,0,0x5162) && dir_frame(b,cpu->sp,3,0x49ce))
        return loaded_sprite_pointer(b,cpu,cycles);

    if (cpu && b && b->mpr[2]==0x82 && cpu->pc>=0x5246u && cpu->pc<=0x526fu &&
        dir_frame(b,cpu->sp,0,0x5162) && dir_frame(b,cpu->sp,3,0x49ce))
        return loaded_sprite_record(b,cpu,cycles);

    if (cpu && b && b->mpr[2]==0x82 && cpu->pc>=0x5322u && cpu->pc<=0x5341u &&
        dir_frame(b,cpu->sp,0,0x5162) && dir_frame(b,cpu->sp,3,0x49ce))
        return loaded_sprite_flags(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x82 && cpu->pc>=0x5316u && cpu->pc<=0x531cu &&
        dir_frame(b,cpu->sp,0,0x5162) && dir_frame(b,cpu->sp,3,0x49ce))
        return loaded_sprite_clear(b,cpu,cycles);

    if (cpu && b && b->mpr[2]==0x82 &&
        ((cpu->pc>=0x52f2u && cpu->pc<=0x52fdu) ||
         (cpu->pc>=0x52ffu && cpu->pc<=0x5309u)) &&
        dir_frame(b,cpu->sp,0,0x5162) && dir_frame(b,cpu->sp,3,0x49ce))
        return loaded_sprite_search(b,cpu,cycles);

    if (cpu && b && b->mpr[2]==0x82 && cpu->pc>=0x528eu && cpu->pc<=0x52b2u &&
        dir_frame(b,cpu->sp,0,0x5162) && dir_frame(b,cpu->sp,3,0x49ce))
        return loaded_sprite_adjust(b,cpu,cycles);

    if (cpu && b && b->mpr[2]==0x82 &&
        ((cpu->pc>=0x5280u && cpu->pc<=0x528du) ||
         (cpu->pc>=0x51d8u && cpu->pc<=0x51e7u)) &&
        dir_frame(b,cpu->sp,0,0x5162) && dir_frame(b,cpu->sp,3,0x49ce))
        return loaded_sprite_list(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x82 && cpu->pc>=0x55ffu && cpu->pc<=0x5616u &&
        (dir_frame(b,cpu->sp,0,0x5282) || dir_frame(b,cpu->sp,0,0x5318)) &&
        dir_frame(b,cpu->sp,2,0x5162))
        return loaded_sprite_list(b,cpu,cycles);

    if (cpu && b && b->mpr[2]==0x82 && cpu->pc>=0x5d1cu && cpu->pc<=0x5d4eu)
        return loaded_sprite_init_tail(b,cpu,cycles);

    if (cpu && b && b->mpr[2]==0x82 && cpu->pc>=0x5ce4u && cpu->pc<=0x5d1bu)
        return loaded_sprite_init(b,cpu,cycles);

    if (!cpu) return THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_4cbf_owns(cpu->pc))
        return theron_v1_native_stage_4cbf_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_4cfe_owns(cpu->pc))
        return theron_v1_native_stage_4cfe_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x80 && theron_v1_native_stage_45f8_bank80_owns(cpu->pc))
        return theron_v1_native_stage_45f8_bank80_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_463b_owns(cpu->pc))
        return theron_v1_native_stage_463b_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_466b_owns(cpu->pc))
        return theron_v1_native_stage_466b_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_4621_owns(cpu->pc))
        return theron_v1_native_stage_4621_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_4293_owns(cpu->pc))
        return theron_v1_native_stage_4293_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_427b_owns(cpu->pc))
        return theron_v1_native_stage_427b_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_4278_owns(cpu->pc))
        return theron_v1_native_stage_4278_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_4267_owns(cpu->pc))
        return theron_v1_native_stage_4267_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_4250_owns(cpu->pc))
        return theron_v1_native_stage_4250_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_424b_owns(cpu->pc))
        return theron_v1_native_stage_424b_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_458e_owns(cpu->pc))
        return theron_v1_native_stage_458e_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_4552_owns(cpu->pc))
        return theron_v1_native_stage_4552_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_45b1_owns(cpu->pc))
        return theron_v1_native_stage_45b1_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x80 && theron_v1_native_stage_4497_owns(cpu->pc))
        return theron_v1_native_stage_4497_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && cpu && b->mpr[2]==0x80 &&
        (cpu->pc==0x3672u || cpu->pc==0x3675u || cpu->pc==0x3678u ||
         cpu->pc==0x367bu || cpu->pc==0x367cu))
        return loaded_stage_record_3672(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 &&
        (cpu->pc==0x366fu || cpu->pc==0x36fcu || cpu->pc==0x36ffu ||
         cpu->pc==0x3702u || cpu->pc==0x3705u || cpu->pc==0x3708u ||
         cpu->pc==0x370bu || cpu->pc==0x370eu || cpu->pc==0x3711u ||
         cpu->pc==0x3714u || cpu->pc==0x3716u))
        return loaded_stage_record_36fc(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 && cpu->pc>=0x3719u && cpu->pc<=0x3738u &&
        dir_frame(b,cpu->sp,0,0x3671))
        return loaded_stage_record_3719(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 &&
        ((cpu->pc==0x3656u || cpu->pc==0x3659u || cpu->pc==0x365cu ||
          cpu->pc==0x365fu || cpu->pc==0x3662u || cpu->pc==0x3665u ||
          cpu->pc==0x3667u || cpu->pc==0x366au || cpu->pc==0x366cu) ||
         (cpu->pc>=0x3c6eu && cpu->pc<=0x3c82u && dir_frame(b,cpu->sp,0,0x3658))))
        return loaded_stage_record_3656(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 &&
        (((cpu->pc==0x3c0bu || cpu->pc==0x3c0du) && dir_frame(b,cpu->sp,0,0x3b91)) ||
         (cpu->pc>=0x3c59u && cpu->pc<=0x3c6du && (dir_frame(b,cpu->sp,0,0x3c0c) || dir_frame(b,cpu->sp,0,0x3c26) || dir_frame(b,cpu->sp,0,0x3cbb)))))
        return loaded_stage_record_3c0b(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 &&
        cpu->pc>=0x3d02u && cpu->pc<=0x3d2au &&
        (dir_frame(b,cpu->sp,0,0x3c0a) || dir_frame(b,cpu->sp,0,0x3c24)))
        return loaded_stage_record_3d02(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 &&
        cpu->pc>=0x3cbcu && cpu->pc<=0x3d02u &&
        (dir_frame(b,cpu->sp,0,0x3c0a) || dir_frame(b,cpu->sp,0,0x3c24)))
        return loaded_stage_record_3cbc(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 &&
        cpu->pc>=0x3c96u && cpu->pc<=0x3cbau &&
        (dir_frame(b,cpu->sp,0,0x3c0a) || dir_frame(b,cpu->sp,0,0x3c24)))
        return loaded_stage_record_3c96(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 &&
        cpu->pc>=0x3c0fu && cpu->pc<=0x3c27u && dir_frame(b,cpu->sp,0,0x3b91))
        return loaded_stage_record_3c0f(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 &&
        (((cpu->pc>=0x3c83u && cpu->pc<=0x3c95u) && (dir_frame(b,cpu->sp,0,0x3c0a) || dir_frame(b,cpu->sp,0,0x3c24))) ||
         ((cpu->pc>=0x3c6eu && cpu->pc<=0x3c82u) && ((dir_frame(b,cpu->sp,0,0x3c8a) || dir_frame(b,cpu->sp,0,0x3cde)) && (dir_frame(b,cpu->sp,2,0x3c0a) || dir_frame(b,cpu->sp,2,0x3c24))))))
        return loaded_stage_record_3c83(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 &&
        (((cpu->pc>=0x3bf5u && cpu->pc<=0x3c29u) && dir_frame(b,cpu->sp,0,0x3b91)) ||
         ((cpu->pc>=0x3b92u && cpu->pc<=0x3ba3u) && dir_frame(b,cpu->sp,0,0x3560))))
        return loaded_stage_record_3bf5(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 &&
        cpu->pc>=0x3c2au && cpu->pc<=0x3c58u &&
        (dir_frame(b,cpu->sp,0,0x3bf4) || dir_frame(b,cpu->sp,0,0x3c0e)))
        return loaded_stage_record_3c2a(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 &&
        cpu->pc>=0x3bdeu && cpu->pc<=0x3bf3u && dir_frame(b,cpu->sp,0,0x3b91))
        return loaded_stage_record_3bde(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 &&
        ((cpu->pc>=0x3badu && cpu->pc<=0x3bdcu && dir_frame(b,cpu->sp,0,0x3b91)) ||
         (cpu->pc>=0x3ba4u && cpu->pc<=0x3bacu && dir_frame(b,cpu->sp,0,0x3bdd))))
        return loaded_stage_record_3bad(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 && cpu->pc>=0x3549u && cpu->pc<=0x354du && dir_frame(b,cpu->sp,0,0x3141))
        return loaded_stage_record_3549(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 &&
        (cpu->pc==0x3561u || cpu->pc==0x3564u || (cpu->pc>=0x367fu && cpu->pc<=0x3691u && dir_frame(b,cpu->sp,0,0x3563))))
        return loaded_stage_record_3561(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 &&
        (cpu->pc==0x355eu || cpu->pc==0x3b86u || cpu->pc==0x3b88u ||
         cpu->pc==0x3b8bu || cpu->pc==0x3b8du || cpu->pc==0x3b90u) &&
        (cpu->pc==0x355eu || dir_frame(b,cpu->sp,0,0x3560)))
        return loaded_stage_record_355e(b,cpu,cycles);
    if (b && cpu && b->mpr[2]==0x80 &&
        (cpu->pc==0x355bu ||
         (cpu->pc==0x385fu && (dir_frame(b,cpu->sp,0,0x355d) || dir_frame(b,cpu->sp,0,0x3510))) ||
         (cpu->pc>=0x3861u && cpu->pc<=0x3868u &&
          (dir_frame(b,cpu->sp,0,0x355d) || dir_frame(b,cpu->sp,0,0x3510))) ||
         (cpu->pc>=0x3869u && cpu->pc<=0x3875u && dir_frame(b,cpu->sp,0,0x3860) &&
          (dir_frame(b,cpu->sp,2,0x355d) || dir_frame(b,cpu->sp,2,0x3510)))))
        return loaded_stage_record_355b(b,cpu,cycles);
    if (b && b->mpr[2]==0x80 &&
        (cpu->pc==0x3558u || (cpu->pc>=0x3c59u && cpu->pc<=0x3c6du &&
         dir_frame(b,cpu->sp,0,0x355a))))
        return loaded_stage_record_3558(b,cpu,cycles);
    if (b && b->mpr[2]==0x80 &&
        (cpu->pc==0x3547u || (cpu->pc>=0x354eu && cpu->pc<=0x3556u &&
         (dir_frame(b,cpu->sp,0,0x3548) || dir_frame(b,cpu->sp,0,0x3655)))))
        return loaded_stage_record_3547(b,cpu,cycles);
    if (b && b->mpr[2]==0x80 &&
        (cpu->pc==0x3545u || (cpu->pc>=0x3565u && cpu->pc<=0x3582u &&
         dir_frame(b,cpu->sp,0,0x3546))))
        return loaded_stage_record_3545(b,cpu,cycles);
    if (b && b->mpr[2]==0x80 &&
        ((cpu->pc>=0x3530u && cpu->pc<=0x3543u) ||
         (cpu->pc>=0x34ccu && cpu->pc<=0x34e0u && dir_frame(b,cpu->sp,0,0x3532))))
        return loaded_stage_record_3530(b,cpu,cycles);
    if (b && b->mpr[2]==0x80 && cpu->pc>=0x3518u && cpu->pc<=0x352du)
        return loaded_stage_record_3518(b,cpu,cycles);
    if (b && b->mpr[2]==0x80 && (cpu->pc==0x45ebu || cpu->pc==0x45eeu))
        return loaded_stage_record_45eb(b,cpu,cycles);
    if (b && b->mpr[2]==0x80 &&
        (cpu->pc==0x448cu || cpu->pc==0x448fu || cpu->pc==0x4491u ||
         cpu->pc==0x4494u || cpu->pc==0x4496u || cpu->pc==0x4481u))
        return loaded_stage_record_448c(b,cpu,cycles);
    if (b && b->mpr[2]==0x80 &&
        (cpu->pc==0x447fu || cpu->pc==0x4483u || cpu->pc==0x4484u ||
         cpu->pc==0x4486u || cpu->pc==0x4489u))
        return loaded_stage_record_447f(b,cpu,cycles);
    if (b && b->mpr[2]==0x80 &&
        (cpu->pc==0x3511u || cpu->pc==0x3514u || cpu->pc==0x3515u))
        return loaded_stage_record_3511(b,cpu,cycles);
    if (b && b->mpr[2]==0x80 &&
        (cpu->pc==0x34ffu || cpu->pc==0x3502u || cpu->pc==0x3504u ||
         cpu->pc==0x3507u || cpu->pc==0x3509u || cpu->pc==0x350cu || cpu->pc==0x350eu))
        return loaded_stage_record_34ff(b,cpu,cycles);
    if (b && b->mpr[2]==0x80 &&
        (cpu->pc==0x34f4u || cpu->pc==0x34f7u ||
         cpu->pc==0x34fau || cpu->pc==0x34fdu))
        return loaded_stage_record_34f4(b,cpu,cycles);
    if (b && b->mpr[2]==0x80 &&
        ((cpu->pc>=0x34eau && cpu->pc<=0x34f2u) ||
         (cpu->pc>=0x3785u && cpu->pc<=0x3799u && dir_frame(b,cpu->sp,0,0x34ee))))
        return loaded_stage_record_34ea(b,cpu,cycles);

    if (b && b->mpr[2]==0x80 && theron_v1_native_stage_3a2e_owns(cpu->pc))
        return theron_v1_native_stage_3a2e_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x80 && theron_v1_native_stage_dynamic_owns(cpu->pc) &&
        (cpu->pc<0x4f31u || cpu->pc>0x4f47u || dir_frame(b,cpu->sp,0,0x4ed3)))
        return theron_v1_native_stage_dynamic_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x80 && theron_v1_native_stage_4409_owns(cpu->pc))
        return theron_v1_native_stage_4409_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x80 && theron_v1_native_stage_4259_owns(cpu->pc))
        return theron_v1_native_stage_4259_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_4c16_owns(cpu->pc))
        return theron_v1_native_stage_4c16_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x80 && theron_v1_native_stage_45ca_owns(cpu->pc))
        return theron_v1_native_stage_45ca_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_406d_owns(cpu->pc))
        return theron_v1_native_stage_406d_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_4696_owns(cpu->pc))
        return theron_v1_native_stage_4696_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && theron_v1_native_stage_bank82_init_owns(cpu->pc))
        return theron_v1_native_stage_bank82_init_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;

    if (b && b->mpr[2]==0x82 && cpu->pc>=0x4860u && cpu->pc<=0x4874u)
        return theron_v1_native_graphics_4860_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x82 &&
        ((cpu->pc>=0x48afu && cpu->pc<=0x48d6u) ||
         (cpu->pc>=0x48a6u && cpu->pc<=0x48aeu && dir_frame(b,cpu->sp,0,0x48b2))))
        return theron_v1_native_graphics_48af_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x82 && cpu->pc>=0x48a6u && cpu->pc<=0x48aeu &&
        dir_frame(b,cpu->sp,0,0x4863))
        return theron_v1_native_graphics_4875_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x82 && cpu->pc>=0x4875u && cpu->pc<=0x48aeu &&
        (dir_frame(b,cpu->sp,0,0x3ad4) || dir_frame(b,cpu->sp,0,0x4878)))
        return theron_v1_native_graphics_4875_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x82 &&
        ((cpu->pc>=0x53a8u && cpu->pc<=0x53cau) ||
         (cpu->pc>=0x5617u && cpu->pc<=0x563cu)) &&
        (dir_frame(b,cpu->sp,0,0x5165) || dir_frame(b,cpu->sp,1,0x5165) ||
         dir_frame(b,cpu->sp,2,0x5165) || dir_frame(b,cpu->sp,3,0x5165) ||
         dir_frame(b,cpu->sp,4,0x5165)))
        return theron_v1_native_irq_53a8_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x82 &&
        ((cpu->pc>=0x53cdu && cpu->pc<0x555eu) ||
         (cpu->pc>=0x55ffu && cpu->pc<0x563du))) {
        for (unsigned off=0;off<=6;off++)
            if (dir_frame(b,cpu->sp,off,0x5165) &&
                dir_frame(b,cpu->sp,off+3u,0x49ce))
                return theron_v1_native_irq_dispatch_step(b,cpu,cycles) ?
                    THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    }
    if (b && b->mpr[2]==0x82 && cpu->pc>=0x533du && cpu->pc<=0x5385u &&
        ((dir_frame(b,cpu->sp,0,0x5165) && dir_frame(b,cpu->sp,3,0x49ce)) ||
         (dir_frame(b,cpu->sp,1,0x5165) && dir_frame(b,cpu->sp,4,0x49ce)) ||
         (dir_frame(b,cpu->sp,2,0x5165) && dir_frame(b,cpu->sp,5,0x49ce))))
        return theron_v1_native_irq_533d_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x82 && cpu->pc>=0x555eu && cpu->pc<=0x55f3u &&
        dir_frame(b,cpu->sp,0,0x519d))
        return loaded_irq_555e(b,cpu,cycles);
    if (b && b->mpr[2]==0x82 && cpu->pc>=0x517au && cpu->pc<=0x519eu &&
        dir_frame(b,cpu->sp,0,0x5167))
        return loaded_irq_517a(b,cpu,cycles);
    if (b && b->mpr[2]==0x82 &&
        (((cpu->pc>=0x5163u && cpu->pc<=0x5179u) &&
          (dir_frame(b,cpu->sp,0,0x49ce) || dir_frame(b,cpu->sp,1,0x49ce) ||
           dir_frame(b,cpu->sp,3,0x49ce))) ||
         ((cpu->pc>=0x5206u && cpu->pc<=0x5211u) && dir_frame(b,cpu->sp,0,0x5162)) ||
         ((cpu->pc>=0x55f4u && cpu->pc<=0x55feu) && (dir_frame(b,cpu->sp,0,0x520e) || dir_frame(b,cpu->sp,0,0x5223)))))
        return loaded_irq_scene_next(b,cpu,cycles);
    if (b && b->mpr[2]==0x82 && ((cpu->pc>=0x519fu && cpu->pc<=0x51d7u) || cpu->pc==0x51e7u) &&
        (dir_frame(b,cpu->sp,0,0x5162) || dir_frame(b,cpu->sp,1,0x5162) ||
         dir_frame(b,cpu->sp,2,0x5162)))
        return loaded_irq_519f(b,cpu,cycles);
    if (b && b->mpr[2]==0x82 && cpu->pc>=0x5120u && cpu->pc<=0x5162u &&
        (dir_frame(b,cpu->sp,0,0x49ce) || dir_frame(b,cpu->sp,1,0x49ce)))
        return loaded_irq_5120(b,cpu,cycles);
    if (b && b->mpr[2]==0x82 &&
        ((cpu->pc>=0x50f1u && cpu->pc<0x5110u) ||
         (cpu->pc==0x5110u && (dir_frame(b,cpu->sp,0,0x49c2) ||
            dir_frame(b,cpu->sp,0,0x4ced))) ||
         (cpu->pc>=0x4932u && cpu->pc<=0x4942u)))
        return loaded_irq_tile_gate(b,cpu,cycles);
    if (b && b->mpr[2]==0x82 && cpu->pc>=0x5110u && cpu->pc<=0x511eu)
        return theron_v1_native_irq_5111_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x82 && cpu->pc>=0x57c2u && cpu->pc<=0x57f0u)
        return theron_v1_native_irq_palette_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x82 && cpu->pc>=0x586eu && cpu->pc<=0x58c4u)
        return theron_v1_native_irq_sprite_alt_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x82 && cpu->pc>=0x5823u && cpu->pc<=0x586du)
        return theron_v1_native_irq_sprite_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x82 &&
        ((cpu->pc>=0x5732u && cpu->pc<=0x574cu) ||
         (cpu->pc>=0x5756u && cpu->pc<=0x57a4u)))
        return theron_v1_native_vdc_wait_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x82 && cpu->pc>=0x570au && cpu->pc<=0x5719u)
        return theron_v1_native_irq_scroll_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x82 && cpu->pc>=0x56deu && cpu->pc<=0x5709u)
        return theron_v1_native_irq_vdc_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x82 && cpu->pc>=0x563du && cpu->pc<=0x5647u)
        return loaded_irq_selector(b,cpu,cycles);
    if (cpu->pc==0x40ccu || cpu->pc==0x4af7u || cpu->pc==0x4af8u ||
        cpu->pc==0x4afbu || cpu->pc==0x4afdu || cpu->pc==0x4affu)
        return theron_v1_native_stage_scan_entry_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (cpu->pc==0x40cfu) {
        uint8_t op[3];
        for (unsigned i=0;i<3;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x40cfu+i),&op[i]))
                return THERON_LOADED_ENTRY_INVALID;
        if (op[0]!=0x20 || op[1]!=0x63 || op[2]!=0xe0 ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|cpu->sp),0x40) ||
            !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp-1u)),0xd1))
            return THERON_LOADED_ENTRY_INVALID;
        cpu->sp-=2; cpu->pc=0xe063; *cycles=7; return THERON_LOADED_ENTRY_STEP;
    }
    if ((cpu->pc==0xe063u || (cpu->pc>=0xe49au && cpu->pc<=0xe503u)) &&
        (dir_frame(b,cpu->sp,(cpu->pc==0xe4abu || cpu->pc==0xe4c2u) ? 1u : 0u,0x40d1) ||
         dir_frame(b,cpu->sp,(cpu->pc==0xe4abu || cpu->pc==0xe4c2u) ? 1u : 0u,0x6e43) ||
         loaded_direct_pad_frame(b,cpu->sp,(cpu->pc==0xe4abu || cpu->pc==0xe4c2u) ? 1u : 0u,0x7558) ||
         loaded_direct_pad_frame(b,cpu->sp,(cpu->pc==0xe4abu || cpu->pc==0xe4c2u) ? 1u : 0u,0x7556)))
        return theron_v1_native_joy_call_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x80 &&
        ((cpu->pc>=0x42beu && cpu->pc<=0x42d0u) ||
         (cpu->pc>=0x41b9u && cpu->pc<=0x41c4u && dir_frame(b,cpu->sp,0,0x42c6))))
        return theron_v1_native_idle_alternate_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x80 && cpu->pc>=0x4291u && cpu->pc<0x42beu)
        return theron_v1_native_idle_call_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x80 && theron_v1_native_stage_descriptor_owns(cpu->pc))
        return theron_v1_native_stage_descriptor_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x80 && theron_v1_native_stage_flags_owns(cpu->pc))
        return theron_v1_native_stage_flags_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (theron_v1_native_stage_far_work_owns(cpu->pc))
        return theron_v1_native_stage_far_work_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (theron_v1_native_stage_far_owns(cpu->pc) &&
        ((cpu->pc!=0x460fu && cpu->pc!=0x4612u && cpu->pc!=0x45f0u &&
          cpu->pc!=0x45f2u && cpu->pc!=0x45f5u) || (b && b->mpr[2]==0x80)))
        return theron_v1_native_stage_far_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x80 && theron_v1_native_stage_4433_owns(cpu->pc))
        return theron_v1_native_stage_4433_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x80 && b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
        ((cpu->pc>=0x49bbu && cpu->pc<=0x49ceu) ||
         (cpu->pc>=0x49e1u && cpu->pc<=0x49e7u && dir_frame(b,cpu->sp,0,0x49bc))))
        return loaded_stage_stream_49bb(b,cpu,cycles);
    if (b && b->mpr[2]==0x80 && theron_v1_native_stage_49d3_owns(cpu->pc) &&
        (cpu->pc<0x4f31u || cpu->pc>=0x4f48u || dir_frame(b,cpu->sp,0,0x4f49) ||
         dir_frame(b,cpu->sp,0,0x4f0a) || dir_frame(b,cpu->sp,0,0x4304)))
        return theron_v1_native_stage_49d3_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (theron_v1_native_stage_work_clear_owns(cpu->pc) &&
        (!(cpu->pc>=0x3177u && cpu->pc<=0x3180u) || dir_frame(b,cpu->sp,0,0x4912)))
        return theron_v1_native_stage_work_clear_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (theron_v1_native_stage_tile_owns(cpu->pc))
        return theron_v1_native_stage_tile_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (theron_v1_native_stage_restart_owns(cpu->pc))
        return theron_v1_native_stage_restart_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (theron_v1_native_stage_install_owns(cpu->pc))
        return theron_v1_native_stage_install_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (theron_v1_native_stage_call_owns(cpu->pc))
        return theron_v1_native_stage_call_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (theron_v1_native_stage_one_owns(cpu->pc))
        return theron_v1_native_stage_one_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (theron_v1_native_stage_zero_owns(cpu->pc))
        return theron_v1_native_stage_zero_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (theron_v1_native_joy_dispatch_owns(cpu->pc))
        return theron_v1_native_joy_dispatch_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x80 &&
        (cpu->pc==0x3583u || cpu->pc==0x3584u || cpu->pc==0x3586u ||
         cpu->pc==0x3589u || cpu->pc==0x358cu || cpu->pc==0x358eu ||
         cpu->pc==0x358fu || cpu->pc==0x3592u || cpu->pc==0x3594u ||
         cpu->pc==0x3595u || cpu->pc==0x3598u || cpu->pc==0x359au ||
         cpu->pc==0x359bu || cpu->pc==0x359eu || cpu->pc==0x35a0u ||
         cpu->pc==0x3653u))
        return loaded_stage_record_map_next(b,cpu,cycles);
    if (b && b->mpr[2]==0x80 &&
        (cpu->pc==0x3625u || cpu->pc==0x3628u || cpu->pc==0x3629u ||
         cpu->pc==0x362cu || cpu->pc==0x362du || cpu->pc==0x3630u ||
         cpu->pc==0x3632u || cpu->pc==0x3635u || cpu->pc==0x3637u ||
         cpu->pc==0x363au || cpu->pc==0x363cu || cpu->pc==0x363fu ||
         cpu->pc==0x3641u || cpu->pc==0x3644u || cpu->pc==0x3646u ||
         cpu->pc==0x3648u || cpu->pc==0x364au || cpu->pc==0x364cu ||
         cpu->pc==0x364eu || cpu->pc==0x3650u))
        return loaded_stage_record_bank_swap(b,cpu,cycles);
    if (b && b->mpr[2]==0x80 &&
        ((cpu->pc>=0x35f6u && cpu->pc<=0x3622u) ||
         (cpu->pc>=0x3785u && cpu->pc<=0x3799u && dir_frame(b,cpu->sp,0,0x3603)) ||
         (cpu->pc==0x385fu && dir_frame(b,cpu->sp,0,0x361b)) ||
         (cpu->pc>=0x3861u && cpu->pc<=0x3868u && dir_frame(b,cpu->sp,0,0x361b)) ||
         (cpu->pc>=0x3692u && cpu->pc<=0x369eu && dir_frame(b,cpu->sp,0,0x3620)) ||
         (cpu->pc>=0x3869u && cpu->pc<=0x3875u && dir_frame(b,cpu->sp,0,0x3860)) ||
         cpu->pc==0x3a2cu ||
         ((cpu->pc>=0x3a1au && cpu->pc<=0x3a22u) && dir_frame(b,cpu->sp,0,0x3a2d))))
        return loaded_stage_record_35f6(b,cpu,cycles);
    if (theron_v1_native_boot_return_owns(cpu->pc) &&
        (!(cpu->pc>=0x44bdu && cpu->pc<=0x44e4u) ||
         (b && b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
          dir_frame(b,cpu->sp,0,0x42bc) && dir_frame(b,cpu->sp,2,0x429c))))
        return theron_v1_native_boot_return_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x80 && theron_v1_native_stage_48ac_owns(cpu->pc))
        return theron_v1_native_stage_48ac_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x80 && theron_v1_native_stage_3879_owns(cpu->pc))
        return theron_v1_native_stage_3879_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (b && b->mpr[2]==0x80 && cpu->pc>=0x37d8u && cpu->pc<=0x3835u &&
        (dir_frame(b,cpu->sp,0,0x36d4) || dir_frame(b,cpu->sp,2,0x36d4) ||
         dir_frame(b,cpu->sp,0,0x32f3) || dir_frame(b,cpu->sp,2,0x32f3) ||
         dir_frame(b,cpu->sp,0,0x36a7) || dir_frame(b,cpu->sp,2,0x36a7)))
        return theron_v1_native_transfer_37d8_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (cpu->pc>=0x3836 && cpu->pc<=0x3854) {
        TheronV1StartupTransferResult r=theron_v1_startup_transfer_step(b,cpu,cycles);
        return r==THERON_STARTUP_TRANSFER_STEP || r==THERON_STARTUP_TRANSFER_RETURN ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    }
    if (cpu->pc==0x40b7 || cpu->pc==0x40b9 || (cpu->pc>=0x4814 && cpu->pc<=0x483e))
        return theron_v1_native_boot_pointer_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (cpu->pc==0x4014 || cpu->pc==0x4015 || cpu->pc==0x4016 ||
        cpu->pc==0x4018 || cpu->pc==0x4019 || cpu->pc==0x401b)
        return loaded_bank_return(b,cpu,cycles);
    if (cpu->pc==0x8027 || cpu->pc==0x802a || (cpu->pc>=0x3b16 && cpu->pc<=0x3b24) ||
        cpu->pc==0xe05d || (cpu->pc>=0xf034 && cpu->pc<=0xf052))
        return loaded_vector_install(b,cpu,cycles);
    if (cpu->pc==0x8024 || (cpu->pc>=0x82c1 && cpu->pc<=0x82f5))
        return loaded_cd_work_init(b,cpu,cycles);
    uint8_t mapped_region_value=0;
    bool mapped_region_known=cpu && cpu->pc>=0x5000u && cpu->pc<=0x5fffu &&
        loaded_item_region(b,&mapped_region_value);
    if (b && ((cpu->pc>=0x55d2u && cpu->pc<=0x5606u) ||
              (cpu->pc>=0x5558u && cpu->pc<=0x558cu))) {
        uint8_t region;
        if ((mapped_region_known && (region=mapped_region_value)) &&
            (region==0x57 || region==0x27)) {
            bool jp=region==0x57;
            uint16_t base=jp ? 0x55d2 : 0x5558;
            unsigned off=(uint16_t)(cpu->pc-base);
            unsigned depth=off==0 ? 4u : off<=3u ? 3u : off<=6u ? 2u : off<=9u ? 1u : 0u;
            if (off<=52u && dir_frame(b,cpu->sp,depth,jp ? 0x559a : 0x5520))
                return loaded_item_callback_resume(b,cpu,cycles,jp);
        }
    }
    if (b && ((cpu->pc>=0x561fu && cpu->pc<=0x562fu) ||
              (cpu->pc>=0x55a5u && cpu->pc<=0x55b5u))) {
        uint8_t region;
        if ((mapped_region_known && (region=mapped_region_value)) &&
            ((region==0x57 && cpu->pc>=0x561fu && cpu->pc<=0x562fu) ||
             (region==0x27 && cpu->pc>=0x55a5u && cpu->pc<=0x55b5u)) &&
            (dir_frame(b,cpu->sp,0,region==0x57 ? 0x55d1 : 0x5557) ||
             dir_frame(b,cpu->sp,0,region==0x57 ? 0x5620 : 0x55a6)))
            return loaded_item_row_increment(b,cpu,cycles,region==0x57);
    }
    if (b) {
        uint8_t region;
        if ((mapped_region_known && (region=mapped_region_value)) && (region==0x57 || region==0x27)) {
            bool jp=region==0x57;
            uint16_t base=jp ? 0x560b : 0x5591, row=jp ? 0x5251 : 0x5213;
            uint16_t inc=(uint16_t)(base+25u);
            if (((cpu->pc>=base && cpu->pc<=base+19u) &&
                 (dir_frame(b,cpu->sp,0,jp ? 0x55d1 : 0x5557) ||
                  ((cpu->pc==base+11u || cpu->pc==base+13u || cpu->pc==base+16u) &&
                   dir_frame(b,cpu->sp,1,jp ? 0x55d1 : 0x5557)))) ||
                ((cpu->pc>=row && cpu->pc<=row+11u) &&
                 (dir_frame(b,cpu->sp,0,(uint16_t)(base+2u)) ||
                  dir_frame(b,cpu->sp,0,(uint16_t)(base+15u)))) ||
                ((cpu->pc>=inc && cpu->pc<=inc+11u) &&
                 dir_frame(b,cpu->sp,0,(uint16_t)(base+4u))))
                return loaded_item_row_advance(b,cpu,cycles,jp);
        }
    }
    if (b) {
        uint8_t region;
        if ((mapped_region_known && (region=mapped_region_value)) && (region==0x57 || region==0x27)) {
            bool jp=region==0x57;
            uint16_t base=jp ? 0x5649 : 0x55cf, inc=jp ? 0x5669 : 0x55ef;
            uint16_t vdc=jp ? 0x5670 : 0x55f6;
            bool caller=cpu->pc>=base && cpu->pc<=base+16u &&
                (dir_tail_frame(b,cpu->sp,4,jp) ||
                 dir_tail_frame(b,cpu->sp,3,jp) ||
                 dir_tail_frame(b,cpu->sp,2,jp) ||
                 dir_tail_frame(b,cpu->sp,1,jp) ||
                 dir_tail_frame(b,cpu->sp,0,jp));
            bool nested=cpu->pc>=inc && cpu->pc<=inc+6u &&
                dir_frame(b,cpu->sp,0,(uint16_t)(base+1u));
            bool video=(cpu->pc==vdc || cpu->pc==vdc+2u) &&
                dir_frame(b,cpu->sp,0,(uint16_t)(base+3u));
            if (caller || nested || video)
                return loaded_item_tail_restore(b,cpu,cycles,jp);
        }
    }
    if (b && (cpu->pc==0x565cu || cpu->pc==0x565eu || cpu->pc==0x565fu ||
              cpu->pc==0x5661u || cpu->pc==0x55e2u || cpu->pc==0x55e4u ||
              cpu->pc==0x55e5u || cpu->pc==0x55e7u ||
              (cpu->pc>=0x5662u && cpu->pc<=0x5668u) ||
              (cpu->pc>=0x55e8u && cpu->pc<=0x55eeu)) &&
        (dir_frame(b,cpu->sp,0,0x5648) || dir_frame(b,cpu->sp,0,0x55ce) ||
         dir_frame(b,cpu->sp,0,0x565d) || dir_frame(b,cpu->sp,0,0x55e3)))
        return loaded_item_tail_repeat(b,cpu,cycles);
    if (b && (cpu->pc==0x5647u || cpu->pc==0x55cdu ||
              cpu->pc==0x565au || cpu->pc==0x55e0u) &&
        (dir_any_tail_frame(b,cpu->sp,4) ||
         dir_any_tail_frame(b,cpu->sp,6)))
        return loaded_item_tail_nested(b,cpu,cycles);
    if (b && ((cpu->pc>=0x563eu && cpu->pc<=0x5647u) ||
              (cpu->pc>=0x55c4u && cpu->pc<=0x55cdu) ||
              (cpu->pc>=0x5662u && cpu->pc<=0x566fu) ||
              (cpu->pc>=0x55e8u && cpu->pc<=0x55f5u)) &&
        (dir_any_tail_frame(b,cpu->sp,4) ||
         dir_any_tail_frame(b,cpu->sp,6) ||
         dir_any_tail_frame(b,cpu->sp,0) ||
         dir_frame(b,cpu->sp,0,0x5644) || dir_frame(b,cpu->sp,0,0x55ca) ||
         dir_frame(b,cpu->sp,0,0x5646) || dir_frame(b,cpu->sp,0,0x55cc)))
        return loaded_item_tail_loop(b,cpu,cycles);
    if (b && (((cpu->pc>=0x5675u && cpu->pc<=0x5684u) &&
               (dir_frame(b,cpu->sp,0,0x563d) || dir_frame(b,cpu->sp,0,0x565b) ||
                dir_frame(b,cpu->sp,0,0x5676) || dir_frame(b,cpu->sp,0,0x564c))) ||
              ((cpu->pc>=0x55fbu && cpu->pc<=0x560au) &&
               (dir_frame(b,cpu->sp,0,0x55c3) || dir_frame(b,cpu->sp,0,0x55e1) ||
                dir_frame(b,cpu->sp,0,0x55fc) || dir_frame(b,cpu->sp,0,0x55d2)))))
        return loaded_item_vdc_tail(b,cpu,cycles,cpu->pc>=0x5675u);
    if (b && ((cpu->pc>=0x551au && cpu->pc<=0x5528u &&
               dir_frame(b,cpu->sp,0,0x5674)) ||
              (cpu->pc>=0x54a0u && cpu->pc<=0x54aeu &&
               dir_frame(b,cpu->sp,0,0x55fa))))
        return loaded_item_vdc_callback(b,cpu,cycles,cpu->pc>=0x551au);
    uint8_t callback_dispatch_region;
    if (b && (mapped_region_known && (callback_dispatch_region=mapped_region_value)) &&
        ((callback_dispatch_region==0x57 && ((cpu->pc>=0x5630 && cpu->pc<=0x563c) ||
           cpu->pc==0x5670 || cpu->pc==0x5672)) ||
         (callback_dispatch_region==0x27 && ((cpu->pc>=0x55b6 && cpu->pc<=0x55c2) ||
           cpu->pc==0x55f6 || cpu->pc==0x55f8))) &&
        (dir_frame(b,cpu->sp,0,0x563d) || dir_frame(b,cpu->sp,0,0x55c3) ||
         dir_frame(b,cpu->sp,0,0x565b) || dir_frame(b,cpu->sp,0,0x55e1) ||
         dir_any_tail_frame(b,cpu->sp,0) ||
         dir_any_tail_frame(b,cpu->sp,1) ||
         dir_any_tail_frame(b,cpu->sp,2) ||
         dir_any_tail_frame(b,cpu->sp,3) ||
         dir_any_tail_frame(b,cpu->sp,4) ||
         dir_any_tail_frame(b,cpu->sp,6)))
        return loaded_item_callback_dispatch(b,cpu,cycles);
    if (b && (cpu->pc==0x55d0u || cpu->pc==0x5556u ||
              cpu->pc==0x5609u || cpu->pc==0x558fu)) {
        uint8_t region;
        if ((mapped_region_known && (region=mapped_region_value)) &&
            ((region==0x57 && (cpu->pc==0x55d0u || cpu->pc==0x5609u)) ||
             (region==0x27 && (cpu->pc==0x5556u || cpu->pc==0x558fu))) &&
            (dir_frame(b,cpu->sp,4,0x559a) || dir_frame(b,cpu->sp,4,0x5520) ||
             dir_frame(b,cpu->sp,6,0x559a) || dir_frame(b,cpu->sp,6,0x5520) ||
             dir_frame(b,cpu->sp,0,0x559a) || dir_frame(b,cpu->sp,0,0x5520) ||
             dir_frame(b,cpu->sp,0,0x55d1) || dir_frame(b,cpu->sp,0,0x5557)))
            return loaded_item_callback_next(b,cpu,cycles);
    }
    if (cpu->pc>=0x4f7au && cpu->pc<=0x4f88u && b &&
        (dir_frame(b,cpu->sp,0,0x54f3) || dir_frame(b,cpu->sp,0,0x5479) ||
         dir_frame(b,cpu->sp,1,0x54f3) || dir_frame(b,cpu->sp,1,0x5479) ||
         dir_frame(b,cpu->sp,2,0x54f3) || dir_frame(b,cpu->sp,2,0x5479) ||
         dir_frame(b,cpu->sp,0,0x5b4f) || dir_frame(b,cpu->sp,1,0x5b4f) ||
         dir_frame(b,cpu->sp,2,0x5b4f) || dir_frame(b,cpu->sp,0,0x5acd) ||
         dir_frame(b,cpu->sp,1,0x5acd) || dir_frame(b,cpu->sp,2,0x5acd) ||
         dir_frame(b,cpu->sp,0,0x55cf) || dir_frame(b,cpu->sp,0,0x5555) ||
         dir_frame(b,cpu->sp,1,0x55cf) || dir_frame(b,cpu->sp,1,0x5555) ||
         dir_frame(b,cpu->sp,2,0x55cf) || dir_frame(b,cpu->sp,2,0x5555)))
        return loaded_item_callback_body(b,cpu,cycles);
    uint8_t callback_region;
    if (b && (mapped_region_known && (callback_region=mapped_region_value)) &&
        ((callback_region==0x57 && cpu->pc>=0x55ad && cpu->pc<=0x55cd) ||
         (callback_region==0x27 && cpu->pc>=0x5533 && cpu->pc<=0x5553)) &&
        (dir_frame(b,cpu->sp,4,0x559a) || dir_frame(b,cpu->sp,4,0x5520) ||
             dir_frame(b,cpu->sp,6,0x559a) || dir_frame(b,cpu->sp,6,0x5520) ||
             dir_frame(b,cpu->sp,0,0x559a) || dir_frame(b,cpu->sp,0,0x5520) ||
         dir_frame(b,cpu->sp,1,0x559a) || dir_frame(b,cpu->sp,1,0x5520) ||
         dir_frame(b,cpu->sp,2,0x559a) || dir_frame(b,cpu->sp,2,0x5520) ||
         dir_frame(b,cpu->sp,3,0x559a) || dir_frame(b,cpu->sp,3,0x5520) ||
         dir_frame(b,cpu->sp,4,0x559a) || dir_frame(b,cpu->sp,4,0x5520)))
        return loaded_item_callback(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x52c6u && cpu->pc<=0x52d8u && dir_frame(b,cpu->sp,0,0x5284)) ||
         (cpu->pc>=0x526du && cpu->pc<=0x527fu && dir_frame(b,cpu->sp,0,0x5246))))
        return loaded_item_row_service(b,cpu,cycles);
    uint8_t service_region;
    if (b && (mapped_region_known && (service_region=mapped_region_value)) &&
        ((service_region==0x57 && cpu->pc>=0x52c6 && cpu->pc<=0x52d8) ||
         (service_region==0x27 && cpu->pc>=0x526d && cpu->pc<=0x527f)) &&
        (dir_frame(b,cpu->sp,0,service_region==0x57 ? 0x55ac : 0x5532) ||
         dir_frame(b,cpu->sp,0,service_region==0x57 ? 0x5284 : 0x5246)))
        return loaded_item_row_service(b,cpu,cycles);
    uint8_t caller_region;
    if (b && (mapped_region_known && (caller_region=mapped_region_value)) &&
        ((caller_region==0x57 && (cpu->pc==0x5599u || cpu->pc==0x559du ||
          cpu->pc==0x55a0u || cpu->pc==0x55a3u || cpu->pc==0x55a5u ||
          cpu->pc==0x55a8u || cpu->pc==0x55aau)) ||
         (caller_region==0x27 && (cpu->pc==0x551fu || cpu->pc==0x5523u ||
          cpu->pc==0x5526u || cpu->pc==0x5529u || cpu->pc==0x552bu ||
          cpu->pc==0x552eu || cpu->pc==0x5530u))))
        return loaded_item_caller(b,cpu,cycles);
    uint8_t branch_region;
    if (b && (mapped_region_known && (branch_region=mapped_region_value)) &&
        ((branch_region==0x57 && (cpu->pc==0x56ceu || cpu->pc==0x56d0u)) ||
         (branch_region==0x27 && (cpu->pc==0x5654u || cpu->pc==0x5656u))))
        return loaded_item_row_branch(b,cpu,cycles);
    uint8_t advance_region;
    if (b && (mapped_region_known && (advance_region=mapped_region_value)) &&
        ((advance_region==0x57 && cpu->pc>=0x56ad && cpu->pc<=0x56cd) ||
         (advance_region==0x27 && cpu->pc>=0x5633 && cpu->pc<=0x5653)))
        return loaded_item_advance_row(b,cpu,cycles);

    uint8_t row_return_region;
    if (b && (mapped_region_known && (row_return_region=mapped_region_value)) &&
        ((row_return_region==0x57 && cpu->pc>=0x534f && cpu->pc<=0x5353) ||
         (row_return_region==0x27 && cpu->pc==0x52d9)) &&
        (dir_frame(b,cpu->sp,0,0x56ac) || dir_frame(b,cpu->sp,1,0x56ac) ||
         dir_frame(b,cpu->sp,0,0x5632)))
        return loaded_item_row_return(b,cpu,cycles);

    uint8_t vdc_region;
    if (b && (mapped_region_known && (vdc_region=mapped_region_value)) &&
        ((vdc_region==0x57 && cpu->pc>=0x53b2 && cpu->pc<=0x53e7) ||
         (vdc_region==0x27 && cpu->pc>=0x5338 && cpu->pc<=0x536d)))
        return loaded_item_vdc_row(b,cpu,cycles);

    uint8_t plane_region;
    if (b && (mapped_region_known && (plane_region=mapped_region_value)) &&
        ((plane_region==0x57 && cpu->pc>=0x537c && cpu->pc<=0x53b0) ||
         (plane_region==0x27 && cpu->pc>=0x5302 && cpu->pc<=0x5336)) &&
        (dir_frame(b,cpu->sp,0,0x534e) || dir_frame(b,cpu->sp,1,0x534e) ||
         dir_frame(b,cpu->sp,2,0x534e) || dir_frame(b,cpu->sp,3,0x534e) ||
         dir_frame(b,cpu->sp,0,0x52d8) || dir_frame(b,cpu->sp,1,0x52d8) ||
         dir_frame(b,cpu->sp,2,0x52d8) || dir_frame(b,cpu->sp,3,0x52d8)))
        return loaded_item_plane(b,cpu,cycles);

    uint8_t fill_region;
    if (b && (mapped_region_known && (fill_region=mapped_region_value)) &&
        ((fill_region==0x57 && cpu->pc>=0x5354 && cpu->pc<=0x5376) ||
         (fill_region==0x27 && cpu->pc>=0x52da && cpu->pc<=0x52fc)))
        return loaded_item_row_fill(b,cpu,cycles);

    uint8_t row_call_region;
    if (b && (mapped_region_known && (row_call_region=mapped_region_value)) &&
        ((row_call_region==0x57 && (cpu->pc==0x5377 || cpu->pc==0x5379 || cpu->pc==0x537a)) ||
         (row_call_region==0x27 && (cpu->pc==0x52fd || cpu->pc==0x52ff || cpu->pc==0x5300))) &&
        (dir_frame(b,cpu->sp,0,0x534e) || dir_frame(b,cpu->sp,0,0x52d8) ||
         dir_frame(b,cpu->sp,1,0x534e) || dir_frame(b,cpu->sp,1,0x52d8)))
        return loaded_item_row_call(b,cpu,cycles);

    uint8_t row_region;
    if (b && (mapped_region_known && (row_region=mapped_region_value)) &&
        ((row_region==0x57 && cpu->pc>=0x533e && cpu->pc<=0x534d) ||
         (row_region==0x27 && cpu->pc>=0x52c8 && cpu->pc<=0x52d6)) &&
        (dir_frame(b,cpu->sp,0,0x56ac) || dir_frame(b,cpu->sp,0,0x5632) ||
         dir_frame(b,cpu->sp,1,0x56ac)))
        return loaded_item_geometry_row(b,cpu,cycles);

    uint8_t geometry_call_region;
    if (b && (mapped_region_known && (geometry_call_region=mapped_region_value)) &&
        ((geometry_call_region==0x57 && (cpu->pc==0x56a9 || cpu->pc==0x56aa)) ||
         (geometry_call_region==0x27 && (cpu->pc==0x562f || cpu->pc==0x5630))) &&
        (dir_frame(b,cpu->sp,3,0x5598) || dir_frame(b,cpu->sp,3,0x551e)))
        return loaded_item_geometry_call(b,cpu,cycles);

    uint8_t geometry_region;
    if (b && (mapped_region_known && (geometry_region=mapped_region_value)) &&
        ((geometry_region==0x57 && cpu->pc>=0x5318 && cpu->pc<=0x533d) ||
         (geometry_region==0x27 && cpu->pc>=0x52a2 && cpu->pc<=0x52c7)) &&
        (dir_frame(b,cpu->sp,0,0x56a8) || dir_frame(b,cpu->sp,0,0x562e) ||
         dir_frame(b,cpu->sp,0,0x5304) || dir_frame(b,cpu->sp,0,0x528e)))
        return loaded_item_geometry(b,cpu,cycles);

    if ((cpu->pc==0x56a6 || cpu->pc==0x562c) && b &&
        (dir_frame(b,cpu->sp,3,0x5598) || dir_frame(b,cpu->sp,3,0x551e)))
        return loaded_item_call_helper(b,cpu,cycles);

    uint8_t copy_region;
    if (b && (mapped_region_known && (copy_region=mapped_region_value)) &&
        ((copy_region==0x57 && cpu->pc>=0x56d1 && cpu->pc<=0x56e0) ||
         (copy_region==0x27 && cpu->pc>=0x5657 && cpu->pc<=0x5666)) &&
        (dir_frame(b,cpu->sp,0,0x56a5) || dir_frame(b,cpu->sp,0,0x562b)))
        return loaded_item_copy_pairs(b,cpu,cycles);

    uint8_t setup_region;
    if (b && (mapped_region_known && (setup_region=mapped_region_value)) &&
        ((setup_region==0x57 && cpu->pc>=0x5685 && cpu->pc<=0x56a4) ||
         (setup_region==0x27 && cpu->pc>=0x560b && cpu->pc<=0x562a)) &&
        (dir_frame(b,cpu->sp,0,0x5598) || dir_frame(b,cpu->sp,0,0x551e) ||
         dir_frame(b,cpu->sp,1,0x5598) || dir_frame(b,cpu->sp,1,0x551e) ||
         dir_frame(b,cpu->sp,2,0x5598) || dir_frame(b,cpu->sp,2,0x551e) ||
         dir_frame(b,cpu->sp,3,0x5598) || dir_frame(b,cpu->sp,3,0x551e)))
        return loaded_item_pointer_setup(b,cpu,cycles);

    uint8_t next_region;
    if (b && (mapped_region_known && (next_region=mapped_region_value)) &&
        ((next_region==0x57 && cpu->pc>=0x558c && cpu->pc<=0x5596) ||
         (next_region==0x27 && cpu->pc>=0x5512 && cpu->pc<=0x551c)) &&
        (dir_frame(b,cpu->sp,0,0x555b) || dir_frame(b,cpu->sp,0,0x54e1)))
        return loaded_item_call_next(b,cpu,cycles);

    if (cpu && b && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x5529u && cpu->pc<=0x553eu && dir_frame(b,cpu->sp,0,0x58d1)) ||
         (cpu->pc>=0x54afu && cpu->pc<=0x54c4u && dir_frame(b,cpu->sp,0,0x5857))))
        return loaded_item_indexed(b,cpu,cycles);
    uint8_t indexed_region;
    if (b && (mapped_region_known && (indexed_region=mapped_region_value)) &&
        ((indexed_region==0x57 && cpu->pc>=0x5529u && cpu->pc<=0x553eu) ||
         (indexed_region==0x27 && cpu->pc>=0x54afu && cpu->pc<=0x54c4u)) &&
        (dir_frame(b,cpu->sp,0,0x558b) || dir_frame(b,cpu->sp,0,0x5511)))
        return loaded_item_indexed(b,cpu,cycles);

    uint8_t prep_region;
    if (b && (mapped_region_known && (prep_region=mapped_region_value)) &&
        ((prep_region==0x57 && cpu->pc>=0x557eu && cpu->pc<=0x558au) ||
         (prep_region==0x27 && cpu->pc>=0x5504u && cpu->pc<=0x5510u)) &&
        (dir_frame(b,cpu->sp,0,0x555b) || dir_frame(b,cpu->sp,0,0x54e1)))
        return loaded_item_prepare(b,cpu,cycles);

    uint8_t guard_region;
    if (b && (mapped_region_known && (guard_region=mapped_region_value)) &&
        ((guard_region==0x57 && cpu->pc>=0x5569u && cpu->pc<=0x557du) ||
         (guard_region==0x27 && cpu->pc>=0x54efu && cpu->pc<=0x5503u)) &&
        (dir_frame(b,cpu->sp,0,0x555b) || dir_frame(b,cpu->sp,0,0x54e1)))
        return loaded_item_guard(b,cpu,cycles);

    uint8_t dispatch_region;
    if (b && (mapped_region_known && (dispatch_region=mapped_region_value)) &&
        ((dispatch_region==0x57 && (cpu->pc==0x5558 || cpu->pc==0x555a)) ||
         (dispatch_region==0x27 && (cpu->pc==0x54de || cpu->pc==0x54e0))) &&
        (dir_frame(b,cpu->sp,0,0x5950) || dir_frame(b,cpu->sp,0,0x58d6)))
        return loaded_item_dispatch(b,cpu,cycles);

    uint8_t item_region;
    if (b && (mapped_region_known && (item_region=mapped_region_value)) &&
        ((item_region==0x57 && cpu->pc>=0x5471u && cpu->pc<=0x547cu &&
          dir_frame(b,cpu->sp,0,0x5557)) ||
         (item_region==0x27 && cpu->pc>=0x53f7u && cpu->pc<=0x5402u &&
          dir_frame(b,cpu->sp,0,0x54dd))))
        return loaded_item_return(b,cpu,cycles);

    if ((cpu->pc==0x5758u || cpu->pc==0x56deu) && b &&
        loaded_loop_outer(b,cpu->sp,2,cpu->pc==0x5758u ? 0x5729 : 0x56af))
        return loaded_loop_item_call(b,cpu,cycles);
    if (((cpu->pc>=0x57a6u && cpu->pc<=0x57b8u) ||
         (cpu->pc>=0x572cu && cpu->pc<=0x573eu)) && b &&
        (dir_frame(b,cpu->sp,0,0x5757) || dir_frame(b,cpu->sp,0,0x56dd)))
        return loaded_loop_exchange(b,cpu,cycles);
    if (((cpu->pc>=0x5251u && cpu->pc<=0x525cu) ||
         (cpu->pc>=0x5213u && cpu->pc<=0x521eu) ||
         cpu->pc==0x5519u || cpu->pc==0x549fu || cpu->pc==0x5497u || cpu->pc==0x541du) && b &&
        (dir_frame(b,cpu->sp,0,0x5518) || dir_frame(b,cpu->sp,0,0x549e) ||
         dir_frame(b,cpu->sp,0,0x5496) || dir_frame(b,cpu->sp,0,0x541c) ||
         dir_frame(b,cpu->sp,0,0x546b) || dir_frame(b,cpu->sp,0,0x53f1) ||
         dir_frame(b,cpu->sp,0,0x5d0c) || dir_frame(b,cpu->sp,0,0x5c8a) ||
         dir_frame(b,cpu->sp,0,0x550a) || dir_frame(b,cpu->sp,0,0x5490)))
        return loaded_item_scale_next(b,cpu,cycles);
    if (((cpu->pc>=0x550cu && cpu->pc<=0x5516u) ||
         (cpu->pc>=0x5492u && cpu->pc<=0x549cu)) && b &&
        (dir_frame(b,cpu->sp,0,0x5496) || dir_frame(b,cpu->sp,0,0x541c) ||
         dir_frame(b,cpu->sp,0,0x5d0c) || dir_frame(b,cpu->sp,0,0x5c8a) ||
         dir_frame(b,cpu->sp,0,0x550a) || dir_frame(b,cpu->sp,0,0x5490)))
        return loaded_item_address_step(b,cpu,cycles);
    if (((cpu->pc>=0x5483u && cpu->pc<=0x5496u) ||
         (cpu->pc>=0x5409u && cpu->pc<=0x541cu)) && b &&
        (dir_frame(b,cpu->sp,1,0x546b) || dir_frame(b,cpu->sp,0,0x546b) ||
         dir_frame(b,cpu->sp,1,0x53f1) || dir_frame(b,cpu->sp,0,0x53f1)))
        return loaded_item_vrr(b,cpu,cycles);
    if (((cpu->pc>=0x5498u && cpu->pc<=0x54a6u) ||
         (cpu->pc>=0x541eu && cpu->pc<=0x542cu)) && b &&
        (dir_frame(b,cpu->sp,0,0x5482) || dir_frame(b,cpu->sp,0,0x5408)))
        return loaded_item_vdc_address(b,cpu,cycles);
    if (((cpu->pc>=0x547du && cpu->pc<=0x5482u) ||
         (cpu->pc>=0x5403u && cpu->pc<=0x5408u)) && b &&
        (dir_frame(b,cpu->sp,0,0x546b) || dir_frame(b,cpu->sp,1,0x546b) ||
         dir_frame(b,cpu->sp,0,0x53f1) || dir_frame(b,cpu->sp,1,0x53f1)))
        return loaded_item_iteration(b,cpu,cycles);
    if (b && (((cpu->pc>=0x5462u && cpu->pc<=0x5471u) &&
         (dir_frame(b,cpu->sp,0,0x5557) || dir_frame(b,cpu->sp,0,0x558b) ||
          dir_frame(b,cpu->sp,1,0x5557) || dir_frame(b,cpu->sp,1,0x558b) ||
          dir_frame(b,cpu->sp,2,0x5557) || dir_frame(b,cpu->sp,0,0x5cb5) ||
          dir_frame(b,cpu->sp,1,0x5cb5) || dir_frame(b,cpu->sp,2,0x5cb5))) ||
        ((cpu->pc>=0x53e8u && cpu->pc<=0x53f7u) &&
         (dir_frame(b,cpu->sp,0,0x54dd) || dir_frame(b,cpu->sp,1,0x54dd) ||
          dir_frame(b,cpu->sp,2,0x54dd) || dir_frame(b,cpu->sp,0,0x5c33) ||
          dir_frame(b,cpu->sp,1,0x5c33) || dir_frame(b,cpu->sp,2,0x5c33)))))
        return loaded_item_repeat(b,cpu,cycles);
    if (((cpu->pc>=0x54a7u && cpu->pc<=0x54b2u) ||
         (cpu->pc>=0x542du && cpu->pc<=0x5438u)) && b &&
        (dir_frame(b,cpu->sp,0,0x5461) || dir_frame(b,cpu->sp,0,0x53e7) ||
         dir_frame(b,cpu->sp,0,0x54ee) || dir_frame(b,cpu->sp,0,0x5474)))
        return loaded_item_advance(b,cpu,cycles);
    if (((cpu->pc>=0x5441u && cpu->pc<=0x5460u) ||
         (cpu->pc>=0x53c7u && cpu->pc<=0x53e6u)) && b &&
        (dir_frame(b,cpu->sp,0,0x5557) || dir_frame(b,cpu->sp,0,0x54dd) ||
         dir_frame(b,cpu->sp,0,0x5cb5) || dir_frame(b,cpu->sp,0,0x5c33)))
        return loaded_item_transfer(b,cpu,cycles);
    if (((cpu->pc>=0x5237u && cpu->pc<=0x5250u) ||
         (cpu->pc>=0x51f9u && cpu->pc<=0x5212u) ||
         cpu->pc==0x543eu || cpu->pc==0x53c4u) && b &&
        (dir_frame(b,cpu->sp,0,0x52c8) || dir_frame(b,cpu->sp,0,0x526f) ||
         dir_frame(b,cpu->sp,0,0x5557) || dir_frame(b,cpu->sp,0,0x54dd) ||
         dir_frame(b,cpu->sp,0,0x5cb5) || dir_frame(b,cpu->sp,0,0x5c33) ||
         dir_frame(b,cpu->sp,0,0x5440) || dir_frame(b,cpu->sp,0,0x53c6)))
        return loaded_item_scale(b,cpu,cycles);
    if (((cpu->pc>=0x5419u && cpu->pc<=0x543du) ||
         (cpu->pc>=0x539fu && cpu->pc<=0x53c3u)) && b &&
        (dir_frame(b,cpu->sp,0,0x5557) || dir_frame(b,cpu->sp,0,0x54dd) ||
         dir_frame(b,cpu->sp,0,0x5cb5) || dir_frame(b,cpu->sp,0,0x5c33)))
        return loaded_item_service_range(b,cpu,cycles);
    if (((cpu->pc>=0x5405u && cpu->pc<=0x5418u) ||
         (cpu->pc>=0x538bu && cpu->pc<=0x539eu)) && b &&
        (dir_frame(b,cpu->sp,1,0x5557) || dir_frame(b,cpu->sp,1,0x558b) || dir_frame(b,cpu->sp,1,0x54dd) ||
         dir_frame(b,cpu->sp,1,0x5cb5) || dir_frame(b,cpu->sp,1,0x5c33)))
        return loaded_item_service_loop(b,cpu,cycles);
    if (((cpu->pc>=0x53e8u && cpu->pc<=0x5404u) ||
         (cpu->pc>=0x536eu && cpu->pc<=0x538au)) && b &&
        (dir_frame(b,cpu->sp,0,0x5557) || dir_frame(b,cpu->sp,0,0x54dd) ||
         dir_frame(b,cpu->sp,0,0x5cb5) || dir_frame(b,cpu->sp,0,0x5c33) ||
         dir_frame(b,cpu->sp,1,0x5557) || dir_frame(b,cpu->sp,1,0x558b) || dir_frame(b,cpu->sp,1,0x54dd) ||
         dir_frame(b,cpu->sp,1,0x5cb5) || dir_frame(b,cpu->sp,1,0x5c33)))
        return loaded_item_service_prefix(b,cpu,cycles);
    if (b && b->mpr[3]==0x68) {
        bool jp=cpu->pc==0x5966u || (cpu->pc>=0x5208u && cpu->pc<=0x5236u) ||
            (cpu->pc>=0x508bu && cpu->pc<=0x5096u);
        if ((cpu->pc==0x5966u && loaded_item_post11_frame(b,cpu->sp,0,true)) ||
            (cpu->pc==0x58ecu && loaded_item_post11_frame(b,cpu->sp,0,false)))
            return loaded_item_post11(b,cpu,cycles,cpu->pc==0x5966u);
        if ((cpu->pc>=0x5208u && cpu->pc<=0x5236u && dir_frame(b,cpu->sp,0,0x5968)) ||
            (cpu->pc>=0x51d2u && cpu->pc<=0x51f8u && dir_frame(b,cpu->sp,0,0x58ee)) ||
            (cpu->pc>=0x508bu && cpu->pc<=0x5096u &&
             (dir_frame(b,cpu->sp,0,0x5223) || dir_frame(b,cpu->sp,0,0x5235))) ||
            (cpu->pc>=0x507eu && cpu->pc<=0x5084u &&
             (dir_frame(b,cpu->sp,0,0x51eb) || dir_frame(b,cpu->sp,0,0x51f7))))
            return loaded_item_post11_scan(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool caller=(cpu->pc==0x5969u || cpu->pc==0x58efu) &&
            loaded_item_post11_frame(b,cpu->sp,0,cpu->pc==0x5969u);
        bool direct=((cpu->pc>=0x5989u && cpu->pc<=0x599du && dir_frame(b,cpu->sp,0,0x596b)) ||
            (cpu->pc>=0x590fu && cpu->pc<=0x591bu && dir_frame(b,cpu->sp,0,0x58f1)));
        bool sub=((cpu->pc>=0x508bu && cpu->pc<=0x5096u && dir_frame(b,cpu->sp,0,0x599c)) ||
            (cpu->pc>=0x507eu && cpu->pc<=0x5084u && dir_frame(b,cpu->sp,0,0x591a)));
        if (caller || direct || sub)
            return loaded_item_post11_marker(b,cpu,cycles,caller ? cpu->pc==0x5969u :
                direct ? cpu->pc>=0x5989u : cpu->pc>=0x508bu);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=((cpu->pc>=0x5025u && cpu->pc<=0x502au &&
                  dir_frame(b,cpu->sp,0,0x5971)) ||
                 (cpu->pc>=0x50b7u && cpu->pc<=0x50cbu &&
                  dir_frame(b,cpu->sp,0,0x5027) && dir_frame(b,cpu->sp,2,0x5971)));
        bool us=((cpu->pc>=0x501eu && cpu->pc<=0x5023u &&
                  dir_frame(b,cpu->sp,0,0x58f7)) ||
                 (cpu->pc>=0x5097u && cpu->pc<=0x50a5u &&
                  dir_frame(b,cpu->sp,0,0x5020) && dir_frame(b,cpu->sp,2,0x58f7)));
        if (jp || us) return loaded_loop_record_test(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=(cpu->pc==0x596fu || (cpu->pc>=0x4ffbu && cpu->pc<=0x5023u)) &&
            (cpu->pc==0x596fu ? loaded_item_post11_frame(b,cpu->sp,0,true) :
             dir_frame(b,cpu->sp,0,0x5971));
        bool us=(cpu->pc==0x58f5u || (cpu->pc>=0x4ff5u && cpu->pc<=0x501cu)) &&
            (cpu->pc==0x58f5u ? loaded_item_post11_frame(b,cpu->sp,0,false) :
             dir_frame(b,cpu->sp,0,0x58f7));
        bool sub=cpu->pc>=0x4fdfu && cpu->pc<=0x4fe9u;
        if (sub) {
            jp=dir_frame(b,cpu->sp,0,0x5024) && dir_frame(b,cpu->sp,2,0x5971);
            us=dir_frame(b,cpu->sp,0,0x501d) && dir_frame(b,cpu->sp,2,0x58f7);
        }
        if (jp || us) return loaded_item_post11_prepare(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=cpu->pc==0x596cu || cpu->pc==0x596fu;
        if ((jp || cpu->pc==0x58f2u || cpu->pc==0x58f5u) &&
            loaded_item_post11_frame(b,cpu->sp,0,jp))
            return loaded_item_post11_pair_call(b,cpu,cycles,jp);
        if (((cpu->pc>=0x5529u && cpu->pc<=0x553eu &&
               (dir_frame(b,cpu->sp,0,0x596e) || dir_frame(b,cpu->sp,0,0x512f))) ||
             (cpu->pc>=0x54afu && cpu->pc<=0x54c4u &&
               (dir_frame(b,cpu->sp,0,0x58f4) || dir_frame(b,cpu->sp,0,0x50fa)))))
            return loaded_item_indexed(b,cpu,cycles);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x525eu && cpu->pc<=0x527bu;
        bool us=cpu->pc>=0x5220u && cpu->pc<=0x523du;
        if (jp || us) return loaded_loop_record_work(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && (b->mpr[3]==0x68 || b->mpr[3]==0x81) &&
        cpu->pc>=0x5dd5u && cpu->pc<=0x5e1eu)
        return loaded_record_us_coordinates(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        cpu->pc>=0x52ffu && cpu->pc<=0x5317u && dir_frame(b,cpu->sp,0,0x527c))
        return loaded_record_jp_post(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        cpu->pc>=0x528du && cpu->pc<=0x52a1u && dir_frame(b,cpu->sp,0,0x523e))
        return loaded_record_us_post(b,cpu,cycles);
    if (cpu && b && cpu->pc>=0xf2ccu && cpu->pc<=0xf308u)
        return loaded_record_jp_small(b,cpu,cycles);
    if (cpu && b && cpu->pc>=0xf12cu && cpu->pc<=0xf1e2u)
        return loaded_record_jp_font(b,cpu,cycles);
    if (cpu && b && b->mpr[3]==0x68 &&
        (cpu->pc==0xe060u || cpu->pc==0xf124u || cpu->pc==0xf127u ||
         cpu->pc==0xf129u || cpu->pc==0xf12bu ||
         (cpu->pc>=0xf1e3u && cpu->pc<=0xf27du)))
        return loaded_record_jp_coordinates(b,cpu,cycles);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68 &&
        ((cpu->pc==0x529bu && dir_frame(b,cpu->sp,0,0x528f)) ||
         (cpu->pc==0x524fu && dir_frame(b,cpu->sp,0,0x524a))))
        return loaded_record_vdc_call(b,cpu,cycles,cpu->pc==0x529bu);
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x505du && cpu->pc<=0x506cu &&
            loaded_loop_record_parent(b,cpu->sp,0,true);
        bool us=cpu->pc>=0x5053u && cpu->pc<=0x505fu &&
            loaded_loop_record_parent(b,cpu->sp,0,false);
        if (jp || us)
            return loaded_record_count_next(b,cpu,cycles,jp);
        if ((cpu->pc>=0x508bu && cpu->pc<=0x5096u && dir_frame(b,cpu->sp,0,0x505e)) ||
            (cpu->pc>=0x507eu && cpu->pc<=0x5084u && dir_frame(b,cpu->sp,0,0x5054)))
            return loaded_loop_record_increment(b,cpu,cycles,cpu->pc>=0x508bu);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool ji=cpu->pc>=0x5251u && cpu->pc<=0x525cu && dir_frame(b,cpu->sp,0,0x52aa);
        bool jr=cpu->pc>=0x5104u && cpu->pc<=0x5110u;
        bool ur=cpu->pc>=0x50d2u && cpu->pc<=0x50deu;
        if (jr || ur) {
            unsigned off=(uint16_t)(cpu->pc-(jr ? 0x5104 : 0x50d2));
            unsigned saved=off==0 ? 4u : off<=3 ? 3u : off<=6 ? 2u : off<=9 ? 1u : 0u;
            if (dir_frame(b,cpu->sp,saved,jr ? 0x505c : 0x5052))
                return loaded_record_work_return(b,cpu,cycles,jr);
        }
        if (ji) return loaded_record_work_return(b,cpu,cycles,true);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=(cpu->pc>=0x52a3u && cpu->pc<=0x52aeu) ||
            (cpu->pc>=0x5669u && cpu->pc<=0x566fu);
        bool us=cpu->pc==0x5255u || (cpu->pc>=0x524bu && cpu->pc<=0x524eu);
        if ((jp && (dir_frame(b,cpu->sp,0,0x528f) || dir_frame(b,cpu->sp,0,0x52a5))) ||
            (us && (dir_frame(b,cpu->sp,0,0x524a) || dir_frame(b,cpu->sp,0,0x50d1))))
            return loaded_record_vdc_next(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc==0x529eu || cpu->pc==0x52a0u;
        bool us=cpu->pc==0x5252u;
        if ((jp && dir_frame(b,cpu->sp,0,0x528f)) ||
            (us && dir_frame(b,cpu->sp,0,0x524a)))
            return loaded_record_vdc_write_call(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x5285u && cpu->pc<=0x529au;
        bool us=cpu->pc>=0x5247u && cpu->pc<=0x524eu;
        if ((jp && dir_frame(b,cpu->sp,0,0x5103)) ||
            (us && dir_frame(b,cpu->sp,0,0x50d1)))
            return loaded_record_row_next(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[2]==0x80 && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x527du && cpu->pc<=0x5283u;
        bool us=cpu->pc>=0x523fu && cpu->pc<=0x5245u;
        if (jp || us) {
            unsigned off=(uint16_t)(cpu->pc-(jp ? 0x527d : 0x523f));
            unsigned saved=off==0u ? 2u : (off==1u || off==3u) ? 1u : 0u;
            if (dir_frame(b,cpu->sp,saved,jp ? 0x5103 : 0x50d1))
                return loaded_record_row_resume(b,cpu,cycles,jp);
        }
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x52d9u && cpu->pc<=0x52fcu &&
            dir_frame(b,cpu->sp,0,0x527c);
        bool us=cpu->pc>=0x5280u && cpu->pc<=0x528au &&
            dir_frame(b,cpu->sp,0,0x523e);
        if (jp || us) return loaded_loop_record_output(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=cpu->pc==0x505au || (cpu->pc>=0x50f5u && cpu->pc<=0x5101u);
        bool us=cpu->pc==0x5050u || (cpu->pc>=0x50c3u && cpu->pc<=0x50cfu);
        if ((jp && ((cpu->pc==0x505au && loaded_loop_record_parent(b,cpu->sp,0,true)) ||
                    dir_frame(b,cpu->sp,0,0x58d4) ||
                    dir_frame(b,cpu->sp,0,0x505c) ||
                    dir_frame(b,cpu->sp,1,0x505c) ||
                    dir_frame(b,cpu->sp,2,0x505c) ||
                    dir_frame(b,cpu->sp,3,0x505c) ||
                    dir_frame(b,cpu->sp,4,0x505c))) ||
            (us && ((cpu->pc==0x5050u && loaded_loop_record_parent(b,cpu->sp,0,false)) ||
                    dir_frame(b,cpu->sp,0,0x585a) ||
                    dir_frame(b,cpu->sp,0,0x5052) ||
                    dir_frame(b,cpu->sp,1,0x5052) ||
                    dir_frame(b,cpu->sp,2,0x5052) ||
                    dir_frame(b,cpu->sp,3,0x5052) ||
                    dir_frame(b,cpu->sp,4,0x5052))))
            return loaded_loop_record_prepare(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x503fu && cpu->pc<0x505au &&
            loaded_loop_record_parent(b,cpu->sp,0,true);
        bool us=cpu->pc>=0x5038u && cpu->pc<0x5050u &&
            loaded_loop_record_parent(b,cpu->sp,0,false);
        if (jp || us) return loaded_loop_record_ready(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=(((cpu->pc==0x50cau || cpu->pc==0x50cbu ||
                   (cpu->pc>=0x50dfu && cpu->pc<=0x50f3u)) &&
                  dir_frame(b,cpu->sp,0,0x503c)) ||
                 (cpu->pc>=0x503au && cpu->pc<=0x503du &&
                  (dir_frame(b,cpu->sp,0,0x58d4) || dir_frame(b,cpu->sp,0,0x5971))));
        bool us=(((cpu->pc==0x50a4u || cpu->pc==0x50a5u ||
                   (cpu->pc>=0x50b3u && cpu->pc<=0x50c1u)) &&
                  dir_frame(b,cpu->sp,0,0x5035)) ||
                 (cpu->pc>=0x5033u && cpu->pc<=0x5036u &&
                  (dir_frame(b,cpu->sp,0,0x585a) || dir_frame(b,cpu->sp,0,0x58f7))));
        if (jp || us) return loaded_loop_record_test_last(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=cpu->pc>=0x508bu && cpu->pc<=0x5096u &&
            (dir_frame(b,cpu->sp,0,0x50dc) || dir_frame(b,cpu->sp,0,0x50f1));
        bool us=cpu->pc>=0x507eu && cpu->pc<=0x5084u &&
            (dir_frame(b,cpu->sp,0,0x50b0) || dir_frame(b,cpu->sp,0,0x50bf));
        if (jp || us) return loaded_loop_record_increment(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=((cpu->pc>=0x50cau && cpu->pc<=0x50deu &&
                  dir_frame(b,cpu->sp,0,0x5037)) ||
                 (cpu->pc>=0x5035u && cpu->pc<=0x503au &&
                  (dir_frame(b,cpu->sp,0,0x58d4) || dir_frame(b,cpu->sp,0,0x5971))));
        bool us=((cpu->pc>=0x50a4u && cpu->pc<=0x50b2u &&
                  dir_frame(b,cpu->sp,0,0x5030)) ||
                 (cpu->pc>=0x502eu && cpu->pc<=0x5033u &&
                  (dir_frame(b,cpu->sp,0,0x585a) || dir_frame(b,cpu->sp,0,0x58f7))));
        if (jp || us) return loaded_loop_record_test_final(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=((cpu->pc==0x5074u || cpu->pc==0x5076u) &&
                  loaded_loop_record_parent(b,cpu->sp,0,true)) ||
                 (cpu->pc>=0x50a2u && cpu->pc<=0x50b6u &&
                  dir_frame(b,cpu->sp,0,0x5075));
        bool us=((cpu->pc==0x5067u || cpu->pc==0x5069u) &&
                  loaded_loop_record_parent(b,cpu->sp,0,false)) ||
                 (cpu->pc>=0x5088u && cpu->pc<=0x5096u &&
                  dir_frame(b,cpu->sp,0,0x5068));
        if (jp || us) return loaded_loop_record_retry_first(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=((cpu->pc>=0x50a2u && cpu->pc<=0x50b6u &&
                  dir_frame(b,cpu->sp,0,0x5032)) ||
                 (cpu->pc>=0x5030u && cpu->pc<=0x5035u &&
                  (dir_frame(b,cpu->sp,0,0x58d4) || dir_frame(b,cpu->sp,0,0x5971))));
        bool us=((cpu->pc>=0x5088u && cpu->pc<=0x5096u &&
                  dir_frame(b,cpu->sp,0,0x502b)) ||
                 (cpu->pc>=0x5029u && cpu->pc<=0x502eu &&
                  (dir_frame(b,cpu->sp,0,0x585a) || dir_frame(b,cpu->sp,0,0x58f7))));
        if (jp || us) return loaded_loop_record_test_next(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=((cpu->pc>=0x5097u && cpu->pc<=0x50a1u &&
                  dir_frame(b,cpu->sp,0,0x502c)) ||
                 (cpu->pc>=0x502du && cpu->pc<=0x5030u &&
                  (dir_frame(b,cpu->sp,0,0x58d4) || dir_frame(b,cpu->sp,0,0x5971))));
        bool us=((cpu->pc>=0x5085u && cpu->pc<=0x5087u &&
                  dir_frame(b,cpu->sp,0,0x5025)) ||
                 (cpu->pc>=0x5026u && cpu->pc<=0x502au &&
                  (dir_frame(b,cpu->sp,0,0x585a) || dir_frame(b,cpu->sp,0,0x58f7))));
        if (jp || us) return loaded_loop_record_cross(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x506fu && cpu->pc<=0x5073u &&
          loaded_loop_record_parent(b,cpu->sp,0,true)) ||
         (cpu->pc>=0x5097u && cpu->pc<=0x50a1u && dir_frame(b,cpu->sp,0,0x5070))))
        return loaded_loop_record_cross(b,cpu,cycles,true);
    if (cpu && b && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x5062u && cpu->pc<=0x5066u &&
          loaded_loop_record_parent(b,cpu->sp,0,false)) ||
         (cpu->pc>=0x5085u && cpu->pc<=0x5087u && dir_frame(b,cpu->sp,0,0x5063))))
        return loaded_loop_record_cross(b,cpu,cycles,false);
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=((cpu->pc>=0x50b7u && cpu->pc<=0x50cbu) ||
                 (cpu->pc>=0x5028u && cpu->pc<=0x502au)) &&
            (dir_frame(b,cpu->sp,0,0x5027) || dir_frame(b,cpu->sp,0,0x58d4));
        bool us=((cpu->pc>=0x5097u && cpu->pc<=0x50a5u) ||
                 (cpu->pc>=0x5021u && cpu->pc<=0x5023u)) &&
            (dir_frame(b,cpu->sp,0,0x5020) || dir_frame(b,cpu->sp,0,0x585a));
        if (jp || us) return loaded_loop_record_test(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=(cpu->pc>=0x4fdfu && cpu->pc<=0x4fe9u &&
                 (dir_frame(b,cpu->sp,0,0x5024) || dir_frame(b,cpu->sp,0,0x506e))) ||
            (cpu->pc>=0x5025u && cpu->pc<=0x5027u && dir_frame(b,cpu->sp,0,0x58d4));
        bool us=(cpu->pc>=0x4fdfu && cpu->pc<=0x4fe3u &&
                 (dir_frame(b,cpu->sp,0,0x501d) || dir_frame(b,cpu->sp,0,0x5061))) ||
            (cpu->pc>=0x501eu && cpu->pc<=0x5020u && dir_frame(b,cpu->sp,0,0x585a));
        if (jp || us) return loaded_loop_record_pointer(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68) {
        bool jp=((cpu->pc>=0x4feau && cpu->pc<=0x5023u) ||
                 (cpu->pc>=0x58d2u && cpu->pc<=0x58d9u)) &&
            (dir_frame(b,cpu->sp,0,0x58d4) || dir_frame(b,cpu->sp,2,0x575a));
        bool us=((cpu->pc>=0x4fe4u && cpu->pc<=0x501cu) ||
                 (cpu->pc>=0x5858u && cpu->pc<=0x585fu)) &&
            (dir_frame(b,cpu->sp,0,0x585a) || dir_frame(b,cpu->sp,2,0x56e0));
        if (jp || us) return loaded_loop_record_service(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x5895u && cpu->pc<=0x58cfu) ||
         (cpu->pc>=0x581bu && cpu->pc<=0x5855u))) {
        bool jp=cpu->pc>=0x5895u;
        if (dir_frame(b,cpu->sp,2,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,6,jp ? 0x5729 : 0x56af))
            return loaded_loop_nested_record(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x585eu && cpu->pc<=0x5868u) ||
         (cpu->pc>=0x57e4u && cpu->pc<=0x57eeu))) {
        bool jp=cpu->pc>=0x585eu;
        unsigned off=(uint16_t)(cpu->pc-(jp ? 0x585e : 0x57e4));
        unsigned depth=off==0 ? 2u : off<=3u ? 1u : 0u;
        if (dir_frame(b,cpu->sp,depth+2u,jp ? 0x575a : 0x56e0))
            return loaded_loop_nested_select(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x586bu && cpu->pc<=0x586du) ||
         (cpu->pc>=0x57f1u && cpu->pc<=0x57f3u))) {
        bool jp=cpu->pc>=0x586bu;
        unsigned off=(uint16_t)(cpu->pc-(jp ? 0x586b : 0x57f1));
        if (dir_frame(b,cpu->sp,2u-off,jp ? 0x585d : 0x57e3))
            return loaded_loop_nested_unwind(b,cpu,cycles,jp);
    }
    if (cpu && b && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x582cu && cpu->pc<=0x583eu) ||
         (cpu->pc>=0x57b2u && cpu->pc<=0x57c4u))) {
        bool jp=cpu->pc>=0x582cu && cpu->pc<=0x583eu;
        unsigned off=(uint16_t)(cpu->pc-(jp ? 0x582c : 0x57b2));
        unsigned depth=off==0 ? 2u : off<=3u ? 1u : 0u;
        if (((dir_frame(b,cpu->sp,depth,jp ? 0x585d : 0x57e3) &&
              dir_frame(b,cpu->sp,depth+6u,jp ? 0x575a : 0x56e0) &&
              loaded_loop_outer(b,cpu->sp,depth+10u,jp ? 0x5729 : 0x56af)) ||
             (dir_frame(b,cpu->sp,depth,jp ? 0x575a : 0x56e0) &&
              loaded_loop_outer(b,cpu->sp,depth+4u,jp ? 0x5729 : 0x56af)) ||
             (dir_frame(b,cpu->sp,depth,jp ? 0x579c : 0x5722) &&
              loaded_loop_outer(b,cpu->sp,depth+5u,jp ? 0x5729 : 0x56af))))
            return loaded_loop_nested_advance(b,cpu,cycles,jp);
    }
    if (cpu && b && (((cpu->pc>=0x58f2u && cpu->pc<=0x58f6u) &&
                      dir_frame(b,cpu->sp,2,0x585d)) ||
                     ((cpu->pc>=0x5878u && cpu->pc<=0x587cu) &&
                      dir_frame(b,cpu->sp,2,0x57e3))))
        return loaded_loop_nested_return(b,cpu,cycles,cpu->pc>=0x58f2u);
    if(b) {
        for(unsigned region=0;region<2;region++) {
            bool jp=region==0;
            uint16_t base=jp ? 0x5555 : 0x54db;
            if(cpu->pc>=base && cpu->pc<=base+7u &&
               dir_frame(b,cpu->sp,0,jp ? 0x58f1 : 0x5877) &&
               loaded_loop_outer(b,cpu->sp,14,jp ? 0x5729 : 0x56af))
                return loaded_loop_nested_service(b,cpu,cycles,jp);
        }
    }
    if (b && b->mpr[3]==0x68 &&
        ((cpu->pc>=0x5558u && cpu->pc<=0x555cu && loaded_item_11_service_frame(b,cpu->sp,0,true)) ||
         (cpu->pc>=0x54deu && cpu->pc<=0x54e2u && loaded_item_11_service_frame(b,cpu->sp,0,false))))
        return loaded_item_11_dispatch(b,cpu,cycles,cpu->pc>=0x5558u);
    if (b && b->mpr[3]==0x68 &&
        (cpu->pc==0x5984u || cpu->pc==0x5987u || cpu->pc==0x590au || cpu->pc==0x590du))
        return loaded_item_11_call(b,cpu,cycles,cpu->pc>=0x5984u);
    if (cpu->pc==0x5555u || cpu->pc==0x54dbu)
        return loaded_item_service(b,cpu,cycles);
    if (cpu->pc==0x5917u || cpu->pc==0x589du ||
        cpu->pc==0x594eu || cpu->pc==0x58d4u)
        return loaded_item_second(b,cpu,cycles);
    if (((cpu->pc>=0x5927u && cpu->pc<=0x5945u) ||
         (cpu->pc>=0x58adu && cpu->pc<=0x58cbu)) && b &&
        (dir_frame(b,cpu->sp,0,0x5916) || dir_frame(b,cpu->sp,0,0x589c) ||
         dir_frame(b,cpu->sp,0,0x5947) || dir_frame(b,cpu->sp,0,0x58cd)))
        return loaded_item_more(b,cpu,cycles);
    if (((cpu->pc>=0x5888u && cpu->pc<=0x5894u) ||
         (cpu->pc>=0x580eu && cpu->pc<=0x581au)) && b &&
        (dir_frame(b,cpu->sp,0,0x5926) || dir_frame(b,cpu->sp,0,0x58acu)))
        return loaded_item_tail(b,cpu,cycles);
    if ((cpu->pc==0x5924u || cpu->pc==0x58aau ||
         (cpu->pc>=0x586eu && cpu->pc<=0x5887u) ||
         (cpu->pc>=0x57f4u && cpu->pc<=0x580du)) && b &&
        (dir_frame(b,cpu->sp,0,0x5923) || dir_frame(b,cpu->sp,0,0x58a9) ||
         dir_frame(b,cpu->sp,0,0x5916) || dir_frame(b,cpu->sp,0,0x589c) ||
         dir_frame(b,cpu->sp,0,0x5947) || dir_frame(b,cpu->sp,0,0x58cd)))
        return loaded_item_fields(b,cpu,cycles);
    if (cpu->pc==0x5946u || cpu->pc==0x5948u || cpu->pc==0x594au)
        return loaded_item_selector11(b,cpu,cycles);
    if (cpu->pc==0x5915u || cpu->pc==0x5921u ||
        cpu->pc==0x589bu || cpu->pc==0x58a7u)
        return loaded_item_setup(b,cpu,cycles);
    if (((cpu->pc>=0x575bu && cpu->pc<=0x575fu) ||
         (cpu->pc>=0x56e1u && cpu->pc<=0x56e6u)) && b &&
        loaded_loop_outer(b,cpu->sp,
            (cpu->pc==0x575bu || cpu->pc==0x56e1u) ? 2u :
            (cpu->pc<=0x575eu && cpu->pc>=0x575cu) ||
             (cpu->pc>=0x56e2u && cpu->pc<=0x56e4u) ? 1u : 0u,
            cpu->pc>=0x575bu && cpu->pc<=0x575fu ? 0x5729 : 0x56af))
        return loaded_loop_restore(b,cpu,cycles);
    if(b) {
        for(unsigned region=0;region<2;region++) {
            bool jp=region==0;
            uint16_t base=jp ? 0x5888 : 0x580e, handler=jp ? 0x58eb : 0x5871;
            if(cpu->pc>=base && cpu->pc<=base+12u &&
               dir_frame(b,cpu->sp,0,(uint16_t)(handler+3u)) &&
               loaded_loop_outer(b,cpu->sp,14,jp ? 0x5729 : 0x56af))
                return loaded_loop_nested_tail(b,cpu,cycles,jp);
        }
    }
    if(b) {
        for(unsigned region=0;region<2;region++) {
            bool jp=region==0;
            uint16_t handler=jp ? 0x58eb : 0x5871, base=jp ? 0x586e : 0x57f4;
            if((cpu->pc==handler || cpu->pc==handler+2u || cpu->pc==handler+4u) &&
               dir_frame(b,cpu->sp,2,jp ? 0x585d : 0x57e3) &&
               loaded_loop_outer(b,cpu->sp,12,jp ? 0x5729 : 0x56af))
                return loaded_loop_nested_fields(b,cpu,cycles,jp,false);
            if(cpu->pc>=base && cpu->pc<=base+25u &&
               dir_frame(b,cpu->sp,0,(uint16_t)(handler+1u)) &&
               loaded_loop_outer(b,cpu->sp,14,jp ? 0x5729 : 0x56af))
                return loaded_loop_nested_fields(b,cpu,cycles,jp,true);
        }
    }
    if (b && ((cpu->pc>=0x583fu && cpu->pc<=0x585bu) ||
              (cpu->pc>=0x57c5u && cpu->pc<=0x57e1u))) {
        bool jp=cpu->pc>=0x583fu;
        unsigned off=(uint16_t)(cpu->pc-(jp ? 0x583f : 0x57c5));
        unsigned depth=off>=6u ? 2u : off>=3u ? 1u : 0u;
        if (dir_frame(b,cpu->sp,depth+2u,jp ? 0x575a : 0x56e0) &&
            loaded_loop_outer(b,cpu->sp,depth+6u,jp ? 0x5729 : 0x56af))
            return loaded_loop_nested_pointer(b,cpu,cycles);
    }
    if (((cpu->pc>=0x57f8u && cpu->pc<=0x57ffu) ||
         (cpu->pc>=0x577eu && cpu->pc<=0x5795u) ||
         (cpu->pc>=0x5800u && cpu->pc<=0x580fu)) && b &&
        (dir_frame(b,cpu->sp,0,0x579c) || dir_frame(b,cpu->sp,0,0x5722) ||
         dir_frame(b,cpu->sp,1,0x579c) || dir_frame(b,cpu->sp,1,0x5722) ||
         dir_frame(b,cpu->sp,2,0x579c) || dir_frame(b,cpu->sp,2,0x5722) ||
         dir_frame(b,cpu->sp,0,0x575a) || dir_frame(b,cpu->sp,0,0x56e0) ||
         dir_frame(b,cpu->sp,1,0x575a) || dir_frame(b,cpu->sp,1,0x56e0) ||
         dir_frame(b,cpu->sp,2,0x575a) || dir_frame(b,cpu->sp,2,0x56e0) ||
         dir_frame(b,cpu->sp,0,0x585d) || dir_frame(b,cpu->sp,0,0x57e3) ||
         dir_frame(b,cpu->sp,1,0x585d) || dir_frame(b,cpu->sp,1,0x57e3) ||
         dir_frame(b,cpu->sp,2,0x585d) || dir_frame(b,cpu->sp,2,0x57e3)))
        return loaded_loop_dispatch(b,cpu,cycles);
    if ((cpu->pc>=0x574eu && cpu->pc<=0x5756u && b &&
         loaded_loop_outer(b,cpu->sp,cpu->pc==0x5756u ? 2u :
            cpu->pc>=0x5753u ? 1u : 0u,0x5729)) ||
        (cpu->pc>=0x56d4u && cpu->pc<=0x56dcu && b &&
         loaded_loop_outer(b,cpu->sp,cpu->pc==0x56dcu ? 2u :
            cpu->pc>=0x56d9u ? 1u : 0u,0x56af)))
        return loaded_loop_save(b,cpu,cycles);
    if (cpu->pc==0x574bu || cpu->pc==0x56d1u ||
        (cpu->pc>=0x57b9u && cpu->pc<=0x57c4u) ||
        (cpu->pc>=0x57dbu && cpu->pc<=0x57f7u) ||
        (cpu->pc>=0x5761u && cpu->pc<=0x577du && b && dir_frame(b,cpu->sp,0,0x5749)) ||
        (cpu->pc>=0x573fu && cpu->pc<=0x574au && b &&
         dir_frame(b,cpu->sp,0,0x56d3)))
        return loaded_loop_word_test(b,cpu,cycles);
    if (((cpu->pc>=0x5e40u && cpu->pc<=0x5e4cu) ||
         (cpu->pc>=0x5e70u && cpu->pc<=0x5e7cu)) && b &&
        (dir_frame(b,cpu->sp,0,0x574a) || dir_frame(b,cpu->sp,0,0x56d0)))
        return loaded_loop_copy(b,cpu,cycles);
    if ((cpu->pc>=0x5729u && cpu->pc<=0x5748u) ||
        (cpu->pc>=0x56afu && cpu->pc<=0x56ceu))
        return loaded_loop_prefix(b,cpu,cycles);
    if (cpu->pc>=0x8321u && cpu->pc<=0x8324u)
        return loaded_loop_call(b,cpu,cycles);
    if (cpu->pc>=0x5e27u && cpu->pc<=0x5e8eu)
        return loaded_bank_helper(b,cpu,cycles);
    if (cpu->pc>=0x8302u && cpu->pc<=0x831eu)
        return loaded_setup_call(b,cpu,cycles);
    if (cpu->pc==0x8021u || cpu->pc==0x8329u || cpu->pc==0x832cu || cpu->pc==0x832fu ||
        (cpu->pc>=0x82f6u && cpu->pc<=0x8300u) ||
        cpu->pc==0xe05au || cpu->pc==0xf02du || cpu->pc==0xf030u ||
        cpu->pc==0xf033u || cpu->pc==0xe0deu ||
        (cpu->pc>=0xfe92u && cpu->pc<=0xfec1u))
        return loaded_expansion_probe(b,cpu,cycles);
    if (cpu->pc==0x801bu || cpu->pc==0x810bu || cpu->pc==0x810du ||
        cpu->pc==0x8110u || cpu->pc==0xe069u ||
        (cpu->pc>=0xe267u && cpu->pc<=0xe291u &&
         dir_frame(b,cpu->sp,0,0x810f))) {
        TheronStage2EntryResult r=theron_v1_cold_stage2_loaded_geometry_step(b,cpu,cycles);
        return r==THERON_STAGE2_ENTRY_STEP ? THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    }
    if (cpu->pc>=0x3177u && cpu->pc<=0x3180u && dir_frame(b,cpu->sp,0,0x4912))
        return theron_v1_native_stage_work_clear_step(b,cpu,cycles) ?
            THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    if (cpu->pc==0x8018u || (cpu->pc>=0x3172u && cpu->pc<=0x3197u))
        return loaded_ram_init(b,cpu,cycles);
    if (cpu->pc>=0x8066u && cpu->pc<=0x80eau)
        return theron_v1_native_loaded_video_init_step(b,cpu,cycles);
    if (cpu->pc==0x8015u || cpu->pc==0x8054u || cpu->pc==0x8055u ||
        cpu->pc==0x8057u || cpu->pc==0x805au || cpu->pc==0x805cu ||
        cpu->pc==0x805eu || cpu->pc==0x805fu || cpu->pc==0x8060u ||
        cpu->pc==0x8063u || cpu->pc==0x8065u)
        return theron_v1_native_loaded_video_bank_step(b,cpu,cycles);
    static const uint8_t code[]={0x78,0xa2,0xff,0x9a,0xad,0xf5,0xff,0x1a,
        0x53,0x08,0x1a,0x1a,0x1a,0x53,0x10,0x48,0x58,0x20,0x00,0x80};
    uint8_t v;
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        (cpu->p&0x28u)) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4000u+i),&v) ||
            v!=code[i]) return THERON_LOADED_ENTRY_INVALID;
    if (cpu->pc==0x800fu || cpu->pc==0x81d4u || cpu->pc==0x81d6u ||
        cpu->pc==0x81d8u || cpu->pc==0x81dau || cpu->pc==0x81dcu ||
        cpu->pc==0x81deu || cpu->pc==0x81e0u) {
        static const uint8_t call[]={0x20,0xd4,0x81};
        static const uint8_t body[]={0xa9,0x80,0x85,0xfb,0xa9,0x19,0x85,0xf8,
            0xa9,0x02,0x85,0xfc,0x20,0x06,0xe0,0x60};
        TheronV1ColdCpu c=*cpu;
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84) return THERON_LOADED_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof call;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x800fu+i),&v) ||
                v!=call[i]) return THERON_LOADED_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof body;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x81d4u+i),&v) ||
                v!=body[i]) return THERON_LOADED_ENTRY_INVALID;
        unsigned n=0;
        if (c.pc==0x800f) {
            if (!push(b,&c,0x80) || !push(b,&c,0x11)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0x81d4; n=7;
        } else {
            uint8_t lo,hi;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
                lo!=0x11 || hi!=0x80) return THERON_LOADED_ENTRY_INVALID;
            switch (c.pc) {
            case 0x81d4: case 0x81d8: case 0x81dc:
                c.a=c.pc==0x81d4 ? 0x80u : c.pc==0x81d8 ? 0x19u : 2u;
                nz(&c,c.a); c.pc+=2; n=2; break;
            case 0x81d6: case 0x81da: case 0x81de:
                if (!theron_v1_scene_cold_bus_write(b,c.pc==0x81d6 ? 0x20fbu :
                    c.pc==0x81da ? 0x20f8u : 0x20fcu,c.a))
                    return THERON_LOADED_ENTRY_INVALID;
                c.pc+=2; n=4; break;
            case 0x81e0:
                if (!push(b,&c,0x81) || !push(b,&c,0xe2))
                    return THERON_LOADED_ENTRY_INVALID;
                c.pc=0xe006; *cpu=c; *cycles=7;
                return THERON_LOADED_ENTRY_STEP;
            default: return THERON_LOADED_ENTRY_INVALID;
            }
        }
        *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
    }
    if (cpu->pc==0x81e3u) {
        TheronV1ColdCpu c=*cpu;
        uint8_t op,lo,hi;
        if (!theron_v1_scene_cold_bus_read(b,0x81e3,&op) || op!=0x60 ||
            !dir_frame(b,c.sp,0,0x8011) || !dir_frame(b,c.sp,2,0x4013) ||
            !dir_pop(b,&c,&lo) || !dir_pop(b,&c,&hi))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
        *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_STEP;
    }
    if (cpu->pc==0xeba9u || cpu->pc==0xebbau || cpu->pc==0xebbcu ||
        cpu->pc==0xebbdu || cpu->pc==0xebbfu || cpu->pc==0xebc1u ||
        cpu->pc==0xebc4u || cpu->pc==0xebc5u || cpu->pc==0xebc7u ||
        cpu->pc==0xebd9u || cpu->pc==0xebdcu || cpu->pc==0xebdeu ||
        cpu->pc==0xebe1u || cpu->pc==0xebe3u || cpu->pc==0xebe6u ||
        cpu->pc==0xebe8u || cpu->pc==0xebebu)
        return directory_epilogue(b,cpu,cycles);
    if ((cpu->pc>=0xcc17u && cpu->pc<=0xcc9fu) ||
        (cpu->pc>=0xe600u && cpu->pc<=0xe625u))
        return directory_banked(b,cpu,cycles,false);
    if ((cpu->pc>=0xf009u && cpu->pc<=0xf02cu) ||
        (cpu->pc>=0xea3bu && cpu->pc<=0xea78u) ||
        (cpu->pc>=0xf318u && cpu->pc<=0xf326u))
        return directory_response(b,cpu,cycles);
    if (cpu->pc==0xe006u || cpu->pc==0xeb8fu || cpu->pc==0xeb91u ||
        cpu->pc==0xeb93u || cpu->pc==0xeb96u || cpu->pc==0xeb98u ||
        cpu->pc==0xeb9au || cpu->pc==0xeb9cu || cpu->pc==0xeb9eu ||
        cpu->pc==0xeba0u || cpu->pc==0xeba2u || cpu->pc==0xeba4u ||
        cpu->pc==0xeba6u || cpu->pc==0xeff1u || cpu->pc==0xeff4u ||
        cpu->pc==0xeff7u || cpu->pc==0xeff9u || cpu->pc==0xeffcu ||
        cpu->pc==0xeffeu || cpu->pc==0xf001u || cpu->pc==0xf003u ||
        cpu->pc==0xf006u)
        return directory_step(b,cpu,cycles);
    if (cpu->pc==0xf309u || cpu->pc==0xf30au || cpu->pc==0xf30bu ||
        cpu->pc==0xf30du || cpu->pc==0xf30fu || cpu->pc==0xf312u ||
        cpu->pc==0xf313u || cpu->pc==0xf315u || cpu->pc==0xf316u ||
        cpu->pc==0xf317u || cpu->pc==0xf0eeu || cpu->pc==0xf0efu ||
        cpu->pc==0xf0f1u || cpu->pc==0xf0f4u || cpu->pc==0xf0f5u ||
        cpu->pc==0xf0f7u || cpu->pc==0xf0f8u) {
        TheronV1CdInitResult r=theron_v1_syscard_cd_init_step(b,cpu,cycles);
        return r==THERON_CD_INIT_STEP ? THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    }
    /* The loaded CD_READ reaches the same command preparation as CD_EXEC.
     * The command owner checks all three live game return frames. */
    if ((cpu->pc>=0xf104u && cpu->pc<=0xf123u) ||
        (cpu->pc>=0xec16u && cpu->pc<0xec1du) ||
        (cpu->pc>=0xf327u && cpu->pc<=0xf336u)) {
        TheronV1CdCommandResult r=theron_v1_syscard_cd_command_step(b,cpu,cycles);
        if (r==THERON_CD_COMMAND_INVALID) return THERON_LOADED_ENTRY_INVALID;
        return r==THERON_CD_COMMAND_READY ? THERON_LOADED_ENTRY_RETURN : THERON_LOADED_ENTRY_STEP;
    }
    if ((cpu->pc>=0xec1du && cpu->pc<=0xec49u) ||
        cpu->pc==0xec4bu || cpu->pc==0xec4eu) {
        TheronV1CdReadPrefixResult r=theron_v1_syscard_cd_read_prefix_step(b,cpu,cycles);
        if (r==THERON_CD_READ_PREFIX_INVALID) return THERON_LOADED_ENTRY_INVALID;
        return r==THERON_CD_READ_PREFIX_HARDWARE ? THERON_LOADED_ENTRY_RETURN : THERON_LOADED_ENTRY_STEP;
    }
    if (cpu->pc==0xe900u || cpu->pc==0xe903u || cpu->pc==0xe905u ||
        cpu->pc==0xe908u || cpu->pc==0xe90au || cpu->pc==0xe90du ||
        cpu->pc==0xe911u || cpu->pc==0xe944u || cpu->pc==0xe947u ||
        cpu->pc==0xe948u || cpu->pc==0xe94bu || cpu->pc==0xe94du ||
        cpu->pc==0xe913u || cpu->pc==0xe94fu) {
        TheronV1CdHwPrefixResult r=theron_v1_syscard_cd_hw_prefix_step(b,cpu,cycles);
        if (r==THERON_CD_HW_PREFIX_INVALID) return THERON_LOADED_ENTRY_INVALID;
        return THERON_LOADED_ENTRY_STEP;
    }
    if ((cpu->pc>=0xe95au && cpu->pc<0xe985u) || cpu->pc==0xe908u) {
        TheronV1CdSelectResult r=theron_v1_syscard_cd_select_step(b,cpu,cycles);
        if (r==THERON_CD_SELECT_INVALID) return THERON_LOADED_ENTRY_INVALID;
        return THERON_LOADED_ENTRY_STEP;
    }
    if (cpu->pc>=0xea2fu && cpu->pc<=0xea3au &&
        (dir_frame(b,cpu->sp,0,0xe9f2) || dir_frame(b,cpu->sp,0,0xe9fa) ||
         dir_frame(b,cpu->sp,0,0xea14) || dir_frame(b,cpu->sp,0,0xea1c))) {
        TheronV1CdFinishResult r=theron_v1_syscard_cd_finish_step(b,cpu,cycles);
        return r==THERON_CD_FINISH_STEP ? THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    }
    if ((cpu->pc>=0xe98au && cpu->pc<=0xe9c4u) ||
        cpu->pc==0xe933u || cpu->pc==0xe936u ||
        cpu->pc==0xe985u || cpu->pc==0xe988u ||
        (cpu->pc>=0xea27u && cpu->pc<=0xea3au)) {
        TheronV1CdHandshakeResult r=theron_v1_syscard_cd_handshake_step(b,cpu,cycles);
        if (r==THERON_CD_HANDSHAKE_INVALID) return THERON_LOADED_ENTRY_INVALID;
        return THERON_LOADED_ENTRY_STEP;
    }
    if (cpu->pc>=0xe9c5u && cpu->pc<=0xea26u) {
        TheronV1CdFinishResult r=theron_v1_syscard_cd_finish_step(b,cpu,cycles);
        return r==THERON_CD_FINISH_STEP ? THERON_LOADED_ENTRY_STEP : THERON_LOADED_ENTRY_INVALID;
    }
    if (cpu->pc==0x8012u || (cpu->pc>=0x83b8u && cpu->pc<=0x83d7u) ||
        (cpu->pc>=0x83edu && cpu->pc<=0x840cu))
        return theron_v1_native_loaded_vdc_step(b,cpu,cycles);
    if (cpu->pc==0x800cu || cpu->pc==0x8243u || cpu->pc==0x8246u ||
        cpu->pc==0x8249u || cpu->pc==0x824cu || cpu->pc==0x824fu ||
        cpu->pc==0x8256u) {
        static const uint8_t call[]={0x20,0x43,0x82};
        static const uint8_t body[]={0xad,0x00,0x27,0x8d,0x57,0x82,
            0xad,0x01,0x27,0x8d,0x58,0x82,0x73,0x57,0x82,0x80,0x27,
            0x20,0x00,0x60};
        TheronV1ColdCpu c=*cpu;
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84) return THERON_LOADED_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof call;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x800cu+i),&v) ||
                v!=call[i]) return THERON_LOADED_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof body;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x8243u+i),&v) ||
                v!=body[i]) return THERON_LOADED_ENTRY_INVALID;
        unsigned n=0;
        if (c.pc==0x800c) {
            if (!push(b,&c,0x80) || !push(b,&c,0x0e)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0x8243; n=7;
        } else {
            uint8_t lo,hi;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
                lo!=0x0e || hi!=0x80) return THERON_LOADED_ENTRY_INVALID;
            switch (c.pc) {
            case 0x8243: case 0x8249:
                if (!theron_v1_scene_cold_bus_read(b,c.pc==0x8243 ? 0x2700 : 0x2701,&c.a))
                    return THERON_LOADED_ENTRY_INVALID;
                nz(&c,c.a); c.pc+=3; n=5; break;
            case 0x8246: case 0x824c:
                if (!theron_v1_scene_cold_bus_write(b,c.pc==0x8246 ? 0x8257 : 0x8258,c.a))
                    return THERON_LOADED_ENTRY_INVALID;
                c.pc+=3; n=5; break;
            case 0x824f:
                /* TII $8257,$2780,$0020. The source buffer includes the
                 * two bytes just written by the preceding stores. */
                if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x))
                    return THERON_LOADED_ENTRY_INVALID;
                for (unsigned i=0;i<32;i++)
                    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x8257u+i),&v) ||
                        !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2780u+i),v))
                        return THERON_LOADED_ENTRY_INVALID;
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|++c.sp),&c.x) ||
                    !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|++c.sp),&c.a) ||
                    !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|++c.sp),&c.y))
                    return THERON_LOADED_ENTRY_INVALID;
                c.pc=0x8256; n=17+6*32; break;
            case 0x8256:
                c.sp=(uint8_t)(c.sp+2u); c.pc=0x800f; *cpu=c; *cycles=7;
                return THERON_LOADED_ENTRY_STEP;
            default: return THERON_LOADED_ENTRY_INVALID;
            }
        }
        *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
    }
    /* The VBlank service returns to $804A. Execute its RTS using the
     * live $8009 JSR frame, leaving the next caller instruction unexecuted. */
    if (cpu->pc==0x804a) {
        uint8_t lo,hi;
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84 ||
            !theron_v1_scene_cold_bus_read(b,0x804a,&v) || v!=0x60 ||
            !theron_v1_scene_cold_bus_read(b,0x8009,&v) || v!=0x20 ||
            !theron_v1_scene_cold_bus_read(b,0x800a,&v) || v!=0x2b ||
            !theron_v1_scene_cold_bus_read(b,0x800b,&v) || v!=0x80 ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi) ||
            lo!=0x0b || hi!=0x80) return THERON_LOADED_ENTRY_INVALID;
        cpu->sp=(uint8_t)(cpu->sp+2u); cpu->pc=0x800c; *cycles=7;
        return THERON_LOADED_ENTRY_STEP;
    }
    if (cpu->pc==0x801e || cpu->pc==0x8047 || cpu->pc==0xe07b ||
        (cpu->pc>=0xe3b5 && cpu->pc<=0xe3c6) ||
        (cpu->pc>=0xe3cf && cpu->pc<=0xe3d3))
        return startup_wait_call(b,cpu,cycles);
    if (cpu->pc>=0xe3d5 && cpu->pc<=0xe3e1) {
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi))
            return THERON_LOADED_ENTRY_INVALID;
        if (lo==0xbd && hi==0xe3) return startup_wait_call(b,cpu,cycles);
    }
    if (cpu->pc==0x8039 || cpu->pc==0x803c || cpu->pc==0x803f ||
        cpu->pc==0x8042 || cpu->pc==0x8044 || cpu->pc==0xe09c ||
        cpu->pc==0xe078 || cpu->pc==0xe081 || cpu->pc==0xe099 ||
        (cpu->pc>=0xe3a4 && cpu->pc<=0xe3b4) ||
        (cpu->pc>=0xe3cb && cpu->pc<=0xe3e1) ||
        (cpu->pc>=0xe3f3 && cpu->pc<=0xe40a))
        return video_control_call(b,cpu,cycles);
    if (cpu->pc==0x8030 || cpu->pc==0x8032 || cpu->pc==0x8034 || cpu->pc==0x8036 ||
        cpu->pc==0xe06f || (cpu->pc>=0xe29d && cpu->pc<=0xe2fd) ||
        (cpu->pc>=0xe341 && cpu->pc<=0xe381))
        return geometry(b,cpu,cycles);
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x4000: c.p|=4u; ++c.pc; n=2; break;
    case 0x4001: c.x=0xff; nz(&c,c.x); c.pc=0x4003; n=2; break;
    case 0x4003: c.sp=c.x; ++c.pc; n=2; break;
    case 0x4004:
        /* System Card 3 $FFF5, also used by the earlier bank setup. */
        c.a=0x80; nz(&c,c.a); c.pc=0x4007; n=5; break;
    case 0x4007: case 0x400a: case 0x400b: case 0x400c:
        ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4008: case 0x400d:
        if (c.a!=(c.pc==0x4008 ? 0x81u : 0x84u) ||
            !theron_v1_scene_cold_bus_set_mpr(b,c.pc==0x4008 ? 3u : 4u,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=5; break;
    case 0x400f: if (!push(b,&c,c.a)) return THERON_LOADED_ENTRY_INVALID;
        ++c.pc; n=3; break;
    case 0x4010: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 0x4011:
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84 ||
            !theron_v1_scene_cold_bus_read(b,0x8000,&v) || v!=0x20 ||
            !theron_v1_scene_cold_bus_read(b,0x8001,&v) || v!=0x4b ||
            !theron_v1_scene_cold_bus_read(b,0x8002,&v) || v!=0x80 ||
            !push(b,&c,0x40) || !push(b,&c,0x13)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x8000; *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_CALL;
    case 0x8000:
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84 ||
            !theron_v1_scene_cold_bus_read(b,0x8000,&v) || v!=0x20 ||
            !theron_v1_scene_cold_bus_read(b,0x8001,&v) || v!=0x4b ||
            !theron_v1_scene_cold_bus_read(b,0x8002,&v) || v!=0x80 ||
            !push(b,&c,0x80) || !push(b,&c,0x02))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x804b; n=7; break;
    case 0x804b: case 0x804c: case 0x804e:
    case 0x8050: case 0x8052: case 0x8053: {
        static const uint8_t setup[]={0x78,0x64,0xf5,0x77,0xf3,0x67,0xf3,0x58,0x60};
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84) return THERON_LOADED_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof setup;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x804bu+i),&v) ||
                v!=setup[i]) return THERON_LOADED_ENTRY_INVALID;
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            lo!=0x02 || hi!=0x80) return THERON_LOADED_ENTRY_INVALID;
        switch (c.pc) {
        case 0x804b: c.p|=4u; ++c.pc; n=2; break;
        case 0x804c:
            if (!theron_v1_scene_cold_bus_write(b,0x20f5,0)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0x804e; n=4; break;
        case 0x804e: case 0x8050:
            if (!theron_v1_scene_cold_bus_read(b,0x20f3,&v) ||
                !theron_v1_scene_cold_bus_write(b,0x20f3,
                    (uint8_t)(v & (c.pc==0x804e ? 0x7fu : 0xbfu))))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=7; break;
        case 0x8052: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
        default:
            c.sp=(uint8_t)(c.sp+2u); c.pc=0x8003;
            n=7; break;
        }
        break;
    }
    case 0x8003: case 0x823f: case 0x8242: {
        static const uint8_t call[]={0x20,0x3f,0x82};
        static const uint8_t body[]={0x9c,0x01,0x08,0x60};
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84) return THERON_LOADED_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof call;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x8003u+i),&v) ||
                v!=call[i]) return THERON_LOADED_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof body;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x823fu+i),&v) ||
                v!=body[i]) return THERON_LOADED_ENTRY_INVALID;
        if (c.pc==0x8003) {
            if (!push(b,&c,0x80) || !push(b,&c,0x05)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0x823f; n=7;
        } else {
            uint8_t lo,hi;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
                lo!=0x05 || hi!=0x80) return THERON_LOADED_ENTRY_INVALID;
            if (c.pc==0x823f) {
                if (!theron_v1_scene_cold_bus_write(b,0x0801,0)) return THERON_LOADED_ENTRY_INVALID;
                c.pc=0x8242; n=5;
            } else {
                c.sp=(uint8_t)(c.sp+2u); c.pc=0x8006;
                n=7;
            }
        }
        break;
    }
    case 0x8006: {
        static const uint8_t call[]={0x20,0x0e,0x82};
        for (unsigned i=0;i<sizeof call;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x8006u+i),&v) ||
                v!=call[i]) return THERON_LOADED_ENTRY_INVALID;
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84 ||
            !push(b,&c,0x80) || !push(b,&c,0x08)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x820e; n=7; break;
    }
    case 0x820e: case 0x8210: case 0x8211: case 0x8213: case 0x8214:
    case 0x8215: case 0x8217: case 0x8219: case 0x821b: case 0x821d:
    case 0x821f: case 0x8221: case 0x8223: case 0x8225: case 0x8227:
    case 0x8228: case 0x822a: case 0x822c: case 0x822e: case 0x8230:
    case 0x8232: case 0x8234: case 0x8236: case 0x8238: case 0x823a:
    case 0x823c: case 0x823e: {
        static const uint8_t code[]={0xa0,0x64,0x82,0x74,0x00,0xe8,0x88,0xd0,
            0xfa,0xa9,0x80,0x85,0x00,0xa9,0x27,0x85,0x01,0xa9,0x80,
            0x85,0x02,0xa9,0x00,0x85,0x03,0x62,0x92,0x00,0xe6,0x00,
            0xd0,0x02,0xe6,0x01,0xa5,0x02,0xd0,0x02,0xc6,0x03,0xc6,
            0x02,0xa5,0x02,0x05,0x03,0xd0,0xe9,0x60};
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84) return THERON_LOADED_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof code;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x820eu+i),&v) ||
                v!=code[i]) return THERON_LOADED_ENTRY_INVALID;
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            lo!=0x08 || hi!=0x80) return THERON_LOADED_ENTRY_INVALID;
        switch (c.pc) {
        case 0x820e: c.y=0x64; nz(&c,c.y); c.pc=0x8210; n=2; break;
        case 0x8210: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags */
        case 0x8211:
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|c.x),0))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=0x8213; n=4; break;
        case 0x8213: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0x8214: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x8215:
            c.pc=(c.p&2u) ? 0x8217 : 0x8211; n=(c.p&2u) ? 2 : 4; break;
        case 0x8217: case 0x821b: case 0x821f: case 0x8223:
            c.a=c.pc==0x8217 || c.pc==0x821f ? 0x80 : c.pc==0x821b ? 0x27 : 0;
            nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x8219: case 0x821d: case 0x8221: case 0x8225:
            if (!theron_v1_scene_cold_bus_write(b,
                (uint16_t)(0x2000u+(c.pc-0x8219u)/4u),c.a))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=4; break;
        case 0x8227: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
        case 0x8228:
            if (!theron_v1_scene_cold_bus_read(b,0x2000,&lo) ||
                !theron_v1_scene_cold_bus_read(b,0x2001,&hi) ||
                (hi!=0x27 || lo<0x80) ||
                !theron_v1_scene_cold_bus_write(b,(uint16_t)(lo|((uint16_t)hi<<8)),c.a))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=0x822a; n=7; break;
        case 0x822a: case 0x822e: case 0x8234: case 0x8236: {
            uint16_t a=c.pc==0x822a ? 0x2000 : c.pc==0x822e ? 0x2001 :
                c.pc==0x8234 ? 0x2003 : 0x2002;
            if (!theron_v1_scene_cold_bus_read(b,a,&v)) return THERON_LOADED_ENTRY_INVALID;
            v=(uint8_t)(v+(c.pc<0x8234 ? 1u : 255u));
            if (!theron_v1_scene_cold_bus_write(b,a,v)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,v); c.pc+=2; n=6; break;
        }
        case 0x822c:
            c.pc=(c.p&2u) ? 0x822e : 0x8230; n=(c.p&2u) ? 2 : 4; break;
        case 0x8230: case 0x8238:
            if (!theron_v1_scene_cold_bus_read(b,0x2002,&c.a)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x8232:
            c.pc=(c.p&2u) ? 0x8234 : 0x8236; n=(c.p&2u) ? 2 : 4; break;
        case 0x823a:
            if (!theron_v1_scene_cold_bus_read(b,0x2003,&v)) return THERON_LOADED_ENTRY_INVALID;
            c.a|=v; nz(&c,c.a); c.pc=0x823c; n=4; break;
        case 0x823c:
            c.pc=(c.p&2u) ? 0x823e : 0x8227; n=(c.p&2u) ? 2 : 4; break;
        default:
            c.sp=(uint8_t)(c.sp+2u); c.pc=0x8009;
            n=7; break;
        }
        break;
    }
    case 0x8009: {
        static const uint8_t call[]={0x20,0x2b,0x80};
        for (unsigned i=0;i<sizeof call;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x8009u+i),&v) ||
                v!=call[i]) return THERON_LOADED_ENTRY_INVALID;
        if (!push(b,&c,0x80) || !push(b,&c,0x0b)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x802b; n=7; break;
    }
    case 0x802b: case 0x802d: case 0xe06c: case 0xe272: case 0xe274:
    case 0xe275: case 0xe277: case 0xe27a: case 0xe27d: case 0xe27e:
    case 0xe281: case 0xe284: case 0xe286: case 0xe288: case 0xe28b:
    case 0xe28e: case 0xe291: {
        static const uint8_t call[]={0xa9,0x00,0x20,0x6c,0xe0};
        static const uint8_t body[]={0x29,0x8f,0xa8,0xa9,0x70,0x2d,0x42,
            0x22,0x8d,0x42,0x22,0x98,0x0d,0x42,0x22,0x8d,0x42,0x22,
            0xa9,0x09,0x85,0xf7,0x8d,0x00,0x00,0xad,0x42,0x22,0x8d,0x02,0x00,0x60};
        /* System Card 3 $E06C -> $E272 is translated without a ROM.
         * Verify the pinned bytes separately in the source verifier. */
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84)
            return THERON_LOADED_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof call;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x802bu+i),&v) ||
                v!=call[i]) return THERON_LOADED_ENTRY_INVALID;
        if (b->storage.system_rom) {
            uint8_t jumps[]={0x4c,0x72,0xe2};
            for (unsigned i=0;i<sizeof jumps;i++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xe06cu+i),&v) ||
                    v!=jumps[i]) return THERON_LOADED_ENTRY_INVALID;
            for (unsigned i=0;i<sizeof body;i++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xe272u+i),&v) ||
                    v!=body[i]) return THERON_LOADED_ENTRY_INVALID;
        }
        bool nested_geometry=false;
        if (c.pc>=0xe06c) {
            uint8_t lo,hi;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
                !((lo==0x2f && hi==0x80) || (lo==0xfb && hi==0xe2) ||
                  (lo==0x0b && hi==0x80))) return THERON_LOADED_ENTRY_INVALID;
            nested_geometry=hi==0xe2;
        }
        switch (c.pc) {
        case 0x802b: c.a=0; nz(&c,c.a); c.pc=0x802d; n=2; break;
        case 0x802d:
            if (!push(b,&c,0x80) || !push(b,&c,0x2f)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0xe06c; n=7; break;
        case 0xe06c: c.pc=0xe272; n=4; break;
        case 0xe272: c.a&=0x8f; nz(&c,c.a); c.pc=0xe274; n=2; break;
        case 0xe274: c.y=c.a; nz(&c,c.y); c.pc=0xe275; n=2; break;
        case 0xe275: c.a=0x70; nz(&c,c.a); c.pc=0xe277; n=2; break;
        case 0xe277:
            if (!theron_v1_scene_cold_bus_read(b,0x2242,&v)) return THERON_LOADED_ENTRY_INVALID;
            c.a&=v; nz(&c,c.a); c.pc=0xe27a; n=5; break;
        case 0xe27a: case 0xe281:
            if (!theron_v1_scene_cold_bus_write(b,0x2242,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=c.pc==0xe27a ? 0xe27d : 0xe284; n=5; break;
        case 0xe27d: c.a=c.y; nz(&c,c.a); c.pc=0xe27e; n=2; break;
        case 0xe27e:
            if (!theron_v1_scene_cold_bus_read(b,0x2242,&v)) return THERON_LOADED_ENTRY_INVALID;
            c.a|=v; nz(&c,c.a); c.pc=0xe281; n=5; break;
        case 0xe284: c.a=9; nz(&c,c.a); c.pc=0xe286; n=2; break;
        case 0xe286:
            if (!theron_v1_scene_cold_bus_write(b,0x20f7,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0xe288; n=4; break;
        case 0xe288:
            if (!theron_v1_scene_cold_bus_write(b,0,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0xe28b; n=5; break;
        case 0xe28b:
            if (!theron_v1_scene_cold_bus_read(b,0x2242,&c.a)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a); c.pc=0xe28e; n=5; break;
        case 0xe28e:
            if (!theron_v1_scene_cold_bus_write(b,2,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0xe291; n=5; break;
        default:
            c.sp=(uint8_t)(c.sp+2u); c.pc=nested_geometry ? 0xe2fc : 0x8030;
            n=7; break;
        }
        break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
