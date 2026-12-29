#ifndef THERON_V1_NATIVE_SCENE_JP_B29F_WORK_H
#define THERON_V1_NATIVE_SCENE_JP_B29F_WORK_H
#include "theron_v1_native_scene_jp_b29f.h"

typedef enum {
    THERON_JP_B29F_DRAW_INVALID=-1,
    THERON_JP_B29F_DRAW_STEP,
    THERON_JP_B29F_DRAW_RETURN,
    THERON_JP_B29F_DRAW_BODY
} TheronV1JpB29fDrawResult;

/* $ADB1 has two entries from the $B2BB continuation. The zero case
 * returns through $AF1B. The nonzero case saves X before entering the
 * source renderer. The original $B027 caller remains below both frames. */
static inline TheronV1JpB29fDrawResult theron_v1_native_scene_jp_b29f_draw_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t entry[]={0x29,0xff,0xd0,0x03,0x4c,0x1b,0xaf,
        0xda,0xc9,0xfa,0xf0,0x03,0x4c,0x38,0xae};
    static const uint8_t empty[]={0x62,0x60};
    if (!cpu || !cycles || (cpu->p&0x28u) || !jb29_post_root(b) ||
        !jb29_code(b,0xadb1,entry,sizeof entry) ||
        !jb29_code(b,0xaf1b,empty,sizeof empty))
        return THERON_JP_B29F_DRAW_INVALID;
    TheronV1ColdCpu c=*cpu;
    bool saved_x=c.pc==0xadb9u || c.pc==0xadbbu || c.pc==0xadbdu;
    uint8_t sp=saved_x?0xf4u:0xf5u;
    if (c.sp!=sp) return THERON_JP_B29F_DRAW_INVALID;
    uint16_t at=(uint16_t)(0x2100u|(uint8_t)(sp+(saved_x?2u:1u)));
    uint8_t lo,hi;
    if (!jb29_read(b,at,&lo) || !jb29_read(b,(uint16_t)(at+1u),&hi) ||
        hi!=0xb2u || (lo!=0xc1u && lo!=0xc8u))
        return THERON_JP_B29F_DRAW_INVALID;
    unsigned n;
    TheronV1JpB29fDrawResult r=THERON_JP_B29F_DRAW_STEP;
    switch(c.pc) {
    case 0xadb1: c.a&=0xffu; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xadb3:
        if (!(c.p&2u)) { c.pc=0xadb8; n=4; } else { c.pc+=2; n=2; }
        break;
    case 0xadb5: c.pc=0xaf1b; n=4; break;
    case 0xaf1b: c.a=0; ++c.pc; n=2; break;
    case 0xaf1c:
        ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&lo))
            return THERON_JP_B29F_DRAW_INVALID;
        ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&hi))
            return THERON_JP_B29F_DRAW_INVALID;
        c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7;
        r=THERON_JP_B29F_DRAW_RETURN; break;
    case 0xadb8:
        if(!jb29_push(b,&c,c.x)) return THERON_JP_B29F_DRAW_INVALID;
        ++c.pc; n=3; break;
    case 0xadb9: {
        uint8_t v=0xfau;
        c.p=(uint8_t)((c.p&~1u)|(c.x>=v?1u:0u));
        jb29_nz(&c,(uint8_t)(c.x-v)); c.pc+=2; n=2; break;
    }
    case 0xadbb:
        if(c.p&2u) { c.pc=0xadc0; n=4; } else { c.pc+=2; n=2; }
        break;
    case 0xadbd: c.pc=0xae38; n=4; r=THERON_JP_B29F_DRAW_BODY; break;
    default: return THERON_JP_B29F_DRAW_INVALID;
    }
    *cpu=c; *cycles=n; return r;
}
#endif
