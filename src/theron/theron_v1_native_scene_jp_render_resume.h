#ifndef THERON_V1_NATIVE_SCENE_JP_RENDER_RESUME_H
#define THERON_V1_NATIVE_SCENE_JP_RENDER_RESUME_H
#include "theron_v1_native_scene_jp_render.h"

/* Resume the clipped renderer through the mapper and the non-$0C
 * return. The $AE C6 inline record has already been consumed. */
static inline bool jb29_render_resume_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t resume[]={0xa9,0x01,0x20,0x05,0x45,0x68,0xc9,0x0c,0xd0,0x47};
    static const uint8_t exit_code[]={0x68,0x29,0x80,0x60};
    if (!cpu || !cycles || (cpu->p&0x28u) || !jb29_render_clip_frame(b) ||
        !jb29_code(b,0xaec6,resume,sizeof resume) ||
        !jb29_code(b,0xaf17,exit_code,sizeof exit_code)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n; uint8_t lo,hi;
    if (c.sp!=(c.pc==0xaf18u || c.pc==0xaf1au ? 0xf5u :
               c.pc==0xaeccu || c.pc==0xaeceu || c.pc==0xaf17u ? 0xf4u : 0xf3u))
        return false;
    switch(c.pc) {
    case 0xaec6: c.a=1; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xaec8:
        if(!jb29_mapper(b,&c,0x4505,6)) return false;
        n=39; break;
    case 0xaecb:
        if(!jb29_pop(b,&c,&c.a)) return false;
        jb29_nz(&c,c.a); ++c.pc; n=4; break;
    case 0xaecc:
        c.p=(uint8_t)((c.p&~1u)|(c.a>=0x0cu));
        jb29_nz(&c,(uint8_t)(c.a-0x0cu)); c.pc+=2; n=2; break;
    case 0xaece:
        c.pc=(c.p&2u)?0xaed0u:0xaf17u; n=(c.p&2u)?2:4; break;
    case 0xaf17:
        if(!jb29_pop(b,&c,&c.a)) return false;
        jb29_nz(&c,c.a); ++c.pc; n=4; break;
    case 0xaf18: c.a&=0x80u; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xaf1a:
        if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) ||
           !((hi==0xb2u && (lo==0xc1u || lo==0xc8u)) ||
             (hi==0xb3u && (lo==0x8au || lo==0x91u) && jb368_render_clip_origin(b)))) return false;
        c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
#endif
