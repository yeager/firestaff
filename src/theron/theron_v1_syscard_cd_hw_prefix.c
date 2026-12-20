#include "theron_v1_syscard_cd_seek.h"
#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_syscard_cd_recovery.h"
#include "theron_v1_syscard_cdda_play_prefix.h"
#include "theron_v1_syscard_cdda_pause_prefix.h"
#include "theron_v1_syscard_cd_hw_prefix.h"
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,
    uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&x) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&y) && x==lo && y==hi;
}
static bool cd_frame(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
    if ((frame(b,sp,0,0x50,0xec) || frame(b,sp,0,0xc8,0xec)) &&
        theron_v1_syscard_cd_service_context(b,sp,2)) return true;
    if (theron_v1_syscard_cd_seek_context(b,sp,0,0xedea)) return true;
    if (theron_v1_syscard_ad_child(b,sp,0,0xf3ca)) return true;
    if (theron_v1_syscard_cd_sense_frame(b,sp,0,0xf065)) return true;
    if (theron_v1_syscard_cdda_play_context(b,sp,0)) return true;
    if (frame(b,sp,0,0xd1,0xef) && theron_v1_syscard_cdda_pause_context(b,sp,2)) return true;
    if (frame(b,sp,0,0xb1,0xef) && theron_v1_syscard_cdda_pause_caller(b,sp,2)) return true;
    if (frame(b,sp,0,0x50,0xec) && frame(b,sp,2,0x42,0x38) &&
        (frame(b,sp,4,0x40,0x48) ||
         (theron_v1_syscard_cd_stage_bank(b) &&
          frame(b,sp,4,0xfa,0x32) && frame(b,sp,6,0x41,0x31)))) return true;
    /* $ECC6 calls $E900 on the $FE path of $EC05. */
    if (frame(b,sp,0,0xc8,0xec) && frame(b,sp,2,0x42,0x38) &&
        (frame(b,sp,4,0xf7,0x36) ||
         (theron_v1_syscard_cd_stage_bank(b) && frame(b,sp,4,0xfa,0x32))) &&
        frame(b,sp,6,0x41,0x31)) return true;

    /* $EC50 inside the descriptor's $3840/$36F5/$313F calls. */
    if (frame(b,sp,0,0x50,0xec) && frame(b,sp,2,0x42,0x38) &&
        (frame(b,sp,4,0xf7,0x36) ||
         (theron_v1_syscard_cd_stage_bank(b) && frame(b,sp,4,0xfa,0x32))) &&
        frame(b,sp,6,0x41,0x31)) return true;

    if (frame(b,sp,0,0x50,0xec) && frame(b,sp,2,0xc9,0x2c) &&
        frame(b,sp,4,0x08,0xe2) && frame(b,sp,6,0x1c,0xe1)) return true;

    if (frame(b,sp,0,0x50,0xec) && frame(b,sp,2,0xa3,0xe1) &&
        frame(b,sp,4,0x1c,0xe1)) return true;

    if (frame(b,sp,0,0x08,0xf0))
        return frame(b,sp,2,0xa8,0xeb) && frame(b,sp,4,0xe2,0x81) &&
            frame(b,sp,6,0x11,0x80) && frame(b,sp,8,0x13,0x40);
    return frame(b,sp,0,0x50,0xec) &&
        (theron_v1_syscard_cd_save_boot_context(b,sp,2) ||
         (frame(b,sp,2,0xcf,0x40) && frame(b,sp,4,0x6b,0x40)) ||
         (frame(b,sp,2,0xf7,0xeb) && (frame(b,sp,4,0xa6,0x40) || theron_v1_syscard_cd_save_exec_frame(b,sp,4))) ||
         (frame(b,sp,2,0xe2,0x81) && frame(b,sp,4,0x11,0x80) &&
          frame(b,sp,6,0x13,0x40)));
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
TheronV1CdHwPrefixResult theron_v1_syscard_cd_hw_prefix_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[7]!=0 || (cpu->p&0x28u) ||
        !cd_frame(b,cpu->sp))
        return THERON_CD_HW_PREFIX_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint8_t v;
    unsigned n;
    switch(c.pc) {
    case 0xe900:
        if (!rd(b,0x22a4,&c.a)) return THERON_CD_HW_PREFIX_INVALID;
        nz(&c,c.a); c.pc=0xe903; n=5; break;
    case 0xe903:
        c.pc=(c.p&2u) ? 0xe905 : 0xe900; n=(c.p&2u) ? 2 : 4; break;
    case 0xe905:
        if (!wr(b,0x229b,0)) return THERON_CD_HW_PREFIX_INVALID;
        c.pc=0xe908; n=5; break;
    case 0xe908: c.a=0x81; nz(&c,c.a); c.pc=0xe90a; n=2; break;
    case 0xe90a:
        if (!wr(b,0x1801,c.a)) return THERON_CD_HW_PREFIX_INVALID;
        c.pc=0xe90d; n=5; break;
    case 0xe90d:
        if (!rd(b,0x1800,&v)) return THERON_CD_HW_PREFIX_INVALID;
        /* TST #$80,$1800 copies N/V from memory and sets Z from
         * memory AND immediate. A and carry are unchanged. */
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v&0x80u) ? 0u : 2u));
        c.pc=0xe911; n=8; break;
    case 0xe911:
        c.pc=(c.p&2u) ? 0xe944 : 0xe913; n=(c.p&2u) ? 4 : 2; break;
    case 0xe944:
        if (!wr(b,0x1800,c.a)) return THERON_CD_HW_PREFIX_INVALID;
        c.pc=0xe947; n=5; break;
    case 0xe947: c.x=0; c.pc=0xe948; n=2; break; /* CLX leaves P */
    case 0xe948:
        if (!rd(b,0x1800,&c.a)) return THERON_CD_HW_PREFIX_INVALID;
        nz(&c,c.a); c.pc=0xe94b; n=5; break;
    case 0xe94b: c.a&=0x40u; nz(&c,c.a); c.pc=0xe94d; n=2; break;
    case 0xe94d:
        c.pc=(c.p&2u) ? 0xe94f : 0xe95a; n=(c.p&2u) ? 2 : 4; break;
    case 0xe913: case 0xe94f: case 0xe95a:
        *cycles=0; return THERON_CD_HW_PREFIX_BOUNDARY;
    default: return THERON_CD_HW_PREFIX_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_CD_HW_PREFIX_STEP;
}
