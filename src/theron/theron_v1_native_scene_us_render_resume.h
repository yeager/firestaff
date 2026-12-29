#ifndef THERON_V1_NATIVE_SCENE_US_RENDER_RESUME_H
#define THERON_V1_NATIVE_SCENE_US_RENDER_RESUME_H
#include "theron_v1_native_scene_us_render_clip.h"

/* Resume the clipped renderer through the mapper and the non-$0C
 * return. The $AE C6 inline record has already been consumed. */
static inline bool ub0_render_resume_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t resume[]={0xa9,0x01,0x20,0x0b,0x45,0x68,0xc9,0x0c,0xd0,0x47};
    static const uint8_t exit_code[]={0x68,0x29,0x80,0x60};
    if (!cpu || !cycles || (cpu->p&0x28u) || !ub0_render_clip_frame(b) ||
        !jb29_code(b,0xaf49,resume,sizeof resume) ||
        !jb29_code(b,0xaf9a,exit_code,sizeof exit_code)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n; uint8_t lo,hi;
    if (c.sp!=(c.pc==0xaf9bu || c.pc==0xaf9du ? 0xf5u :
               c.pc==0xaf4fu || c.pc==0xaf51u || c.pc==0xaf9au ? 0xf4u : 0xf3u))
        return false;
    switch(c.pc) {
    case 0xaf49: c.a=1; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xaf4b:
        if(!jb29_mapper(b,&c,0x450b,6)) return false;
        n=39; break;
    case 0xaf4e:
        if(!jb29_pop(b,&c,&c.a)) return false;
        jb29_nz(&c,c.a); ++c.pc; n=4; break;
    case 0xaf4f:
        c.p=(uint8_t)((c.p&~1u)|(c.a>=0x0cu));
        jb29_nz(&c,(uint8_t)(c.a-0x0cu)); c.pc+=2; n=2; break;
    case 0xaf51:
        c.pc=(c.p&2u)?0xaf53u:0xaf9au; n=(c.p&2u)?2:4; break;
    case 0xaf9a:
        if(!jb29_pop(b,&c,&c.a)) return false;
        jb29_nz(&c,c.a); ++c.pc; n=4; break;
    case 0xaf9b: c.a&=0x80u; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xaf9d:
        if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) ||
           !((hi==0xb3u && (lo==0x44u || lo==0x4bu)) ||
             (hi==0xb7u && lo==0x36u &&
              jb29_code(b,0xb0a9,(const uint8_t[]){0x1e,0xb7},2)) ||
             (hi==0xb6u && lo==0x73u &&
              jb29_code(b,0xb0a9,(const uint8_t[]){0x51,0xb6},2)) ||
             (hi==0xb5u && lo==0xa6u &&
              jb29_code(b,0xb0a9,(const uint8_t[]){0x84,0xb5},2)) ||
             (hi==0xb4u && lo==0xc7u &&
              jb29_code(b,0xb0a9,(const uint8_t[]){0xb4,0xb4},2)) ||
             (hi==0xb4u && (lo==0x0du || lo==0x14u) &&
              jb29_code(b,0xb0a9,(const uint8_t[]){0xeb,0xb3},2)))) return false;
        c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
#endif
