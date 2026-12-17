#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_syscard_vblank_wait.h"
#include "theron_v1_syscard_cd_init.h"
#include "theron_v1_syscard_cd_command.h"
#include "theron_v1_syscard_cd_read_prefix.h"
#include "theron_v1_syscard_cd_hw_prefix.h"
#include "theron_v1_syscard_cd_select.h"
#include "theron_v1_syscard_cd_handshake.h"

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
 * 32-column, 30-row, mode-zero setup. Other geometry branches stop. */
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
    case 0xe345: REQUIRE(WRITE(0,c.a)); c.pc=0xe348; n=5; break;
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
    case 0xe358: REQUIRE(WRITE(3,c.a)); c.pc=0xe35b; n=5; break;
    case 0xe35b: c.a=0x0d; nz(&c,c.a); c.pc=0xe35d; n=2; break;
    case 0xe35d: REQUIRE(WRITE(0x20f7,c.a)); c.pc=0xe35f; n=4; break;
    case 0xe35f: REQUIRE(WRITE(0,c.a)); c.pc=0xe362; n=5; break;
    case 0xe362: REQUIRE(WRITE(2,c.x)); c.pc=0xe365; n=5; break;
    case 0xe365: REQUIRE(WRITE(3,0)); c.pc=0xe367; n=4; break;
    case 0xe367: c.a=0x0e; nz(&c,c.a); c.pc=0xe369; n=2; break;
    case 0xe369: REQUIRE(WRITE(0x20f7,c.a)); c.pc=0xe36b; n=4; break;
    case 0xe36b: REQUIRE(WRITE(0,c.a)); c.pc=0xe36e; n=5; break;
    case 0xe36e: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xe36f: case 0xe370: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xe371: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xe372: adc(&c,0x7d); c.pc=0xe374; n=2; break;
    case 0xe374: REQUIRE(WRITE(2,c.a)); c.pc=0xe377; n=5; break;
    case 0xe377: REQUIRE(WRITE(3,0)); c.pc=0xe379; n=4; break;
    case 0xe379: REQUIRE(READ(0x2244)); c.a=v; nz(&c,c.a); c.pc=0xe37c; n=5; break;
    case 0xe37c: c.a^=4; nz(&c,c.a); c.pc=0xe37e; n=2; break;
    case 0xe37e: REQUIRE(WRITE(0x0400,c.a)); c.pc=0xe381; n=5; break;
    case 0xe381: REQUIRE(pull_frame(b,&c,0xc8,0xe2)); c.pc=0xe2c9; n=7; break;
    case 0xe2c9: c.a=0x0a; nz(&c,c.a); c.pc=0xe2cb; n=2; break;
    case 0xe2cb: REQUIRE(WRITE(0x20f7,c.a)); c.pc=0xe2cd; n=4; break;
    case 0xe2cd: REQUIRE(WRITE(0,c.a)); c.pc=0xe2d0; n=5; break;
    case 0xe2d0: REQUIRE(WRITE(2,2)); c.pc=0xe2d2; n=4; break;
    case 0xe2d2: REQUIRE(READ(0x2245)); c.a=v; nz(&c,c.a); c.pc=0xe2d5; n=5; break;
    case 0xe2d5: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xe2d6: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xe2d7: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xe2d8: c.a^=0xff; nz(&c,c.a); c.pc=0xe2da; n=2; break;
    case 0xe2da: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xe2db: adc(&c,0x13); c.pc=0xe2dd; n=2; break;
    case 0xe2dd: REQUIRE(WRITE(3,c.a)); c.pc=0xe2e0; n=5; break;
    case 0xe2e0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xe2e1: REQUIRE(READ(0x2245)); adc(&c,v); c.pc=0xe2e4; n=5; break;
    case 0xe2e4: c.a^=0xff; nz(&c,c.a); c.pc=0xe2e6; n=2; break;
    case 0xe2e6: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xe2e7: c.a=0x0b; nz(&c,c.a); c.pc=0xe2e9; n=2; break;
    case 0xe2e9: REQUIRE(WRITE(0x20f7,c.a)); c.pc=0xe2eb; n=4; break;
    case 0xe2eb: REQUIRE(WRITE(0,c.a)); c.pc=0xe2ee; n=5; break;
    case 0xe2ee: REQUIRE(WRITE(2,c.x)); c.pc=0xe2f1; n=5; break;
    case 0xe2f1: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xe2f2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xe2f3: adc(&c,0x27); c.pc=0xe2f5; n=2; break;
    case 0xe2f5: REQUIRE(WRITE(3,c.a)); c.pc=0xe2f8; n=5; break;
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
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x8047u+i),&v) || v!=call[i])
            return THERON_LOADED_ENTRY_INVALID;
    if (c.pc==0x8047) {
        if (!push(b,&c,0x80) || !push(b,&c,0x49)) return THERON_LOADED_ENTRY_INVALID;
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
    if (lo!=0x49 || hi!=0x80 ||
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
        return dest==0xe900 ? THERON_LOADED_ENTRY_RETURN : THERON_LOADED_ENTRY_STEP;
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
TheronV1LoadedEntryResult theron_v1_native_loaded_entry_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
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
        return r==THERON_CD_HW_PREFIX_BOUNDARY ? THERON_LOADED_ENTRY_RETURN : THERON_LOADED_ENTRY_STEP;
    }
    if ((cpu->pc>=0xe95au && cpu->pc<0xe985u) || cpu->pc==0xe98au ||
        cpu->pc==0xe908u || cpu->pc==0xe933u) {
        bool command_written=cpu->pc==0xe984u;
        TheronV1CdSelectResult r=theron_v1_syscard_cd_select_step(b,cpu,cycles);
        if (r==THERON_CD_SELECT_INVALID) return THERON_LOADED_ENTRY_INVALID;
        return (r==THERON_CD_SELECT_BOUNDARY || command_written) ?
            THERON_LOADED_ENTRY_RETURN : THERON_LOADED_ENTRY_STEP;
    }
    if (cpu->pc==0xe985u || cpu->pc==0xe988u ||
        (cpu->pc>=0xea27u && cpu->pc<=0xea3au)) {
        TheronV1CdHandshakeResult r=theron_v1_syscard_cd_handshake_step(b,cpu,cycles);
        if (r==THERON_CD_HANDSHAKE_INVALID) return THERON_LOADED_ENTRY_INVALID;
        return r==THERON_CD_HANDSHAKE_BOUNDARY ? THERON_LOADED_ENTRY_RETURN : THERON_LOADED_ENTRY_STEP;
    }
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
    if (cpu->pc==0x8047 || cpu->pc==0xe07b ||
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
