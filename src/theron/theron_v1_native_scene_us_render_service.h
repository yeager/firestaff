#ifndef THERON_V1_NATIVE_SCENE_US_RENDER_SERVICE_H
#define THERON_V1_NATIVE_SCENE_US_RENDER_SERVICE_H
#include "theron_v1_native_scene_us_render_replay.h"

/* In scene bank $68, $5919 resets scene fields. The similarly addressed
 * cold-loader item service is in a different mapping. */
static inline bool ub0_render_service_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t reset[]={0x9c,0x27,0x27,0x9c,0x20,0x27,0x9c,0x21,0x27,
        0xa9,0xff,0x8d,0x1b,0x27,0x60};
    static const uint8_t dispatch[]={0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,0x02,
        0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20};
    if (!cpu || !cycles || (cpu->p&0x28u) || !ub0_render_clip_frame(b) ||
        !ub0_render_saved_code(b,0x21f2,(const uint8_t[]){0x1c,0xa2},2) ||
        !jb29_code(b,0xce0b,(const uint8_t[]){0x20,0x19,0x59,0xad,0x2b,0x27,0x4c,0xa5,0x59},9) ||
        !jb29_code(b,0x5919,reset,sizeof reset) ||
        !jb29_code(b,0x59a5,dispatch,sizeof dispatch)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n; uint8_t v,lo,hi;
    if (c.pc>=0x5919u && c.pc<=0x5927u) {
        if (c.sp!=0xefu || !jb29_code(b,0x21f0,(const uint8_t[]){0x0d,0xce},2))
            return false;
    } else if (c.pc>=0x59a5u && c.pc<=0x59b8u) {
        uint8_t sp=c.pc<=0x59b2u?0xf1u:c.pc<=0x59b5u?0xf2u:0xf3u;
        if(c.sp!=sp) return false;
    } else if (c.sp!=0xf1u) return false;
    switch(c.pc) {
    case 0xce0b:
        if(!jb29_push(b,&c,0xce) || !jb29_push(b,&c,0x0d)) return false;
        c.pc=0x5919; n=7; break;
    case 0x5919: case 0x591c: case 0x591f:
        if(!jb29_write(b,c.pc==0x5919u?0x2727u:c.pc==0x591cu?0x2720u:0x2721u,0))
            return false;
        c.pc+=3; n=5; break;
    case 0x5922: c.a=0xff; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5924: if(!jb29_write(b,0x271b,c.a)) return false; c.pc+=3; n=5; break;
    case 0x5927:
        if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) || lo!=0x0d || hi!=0xce)
            return false;
        c.pc=0xce0e; n=7; break;
    case 0xce0e:
        if(!jb29_read(b,0x272b,&c.a)) return false;
        jb29_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xce11: c.pc=0x59a5; n=4; break;
    case 0x59a5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x59a6:
        if(!jb29_read(b,0x2001,&v)) return false;
        ub0_adc(&c,v); c.pc+=2; n=4; break;
    case 0x59a8: case 0x59b0: case 0x59b3: case 0x59b6:
        if(!jb29_write(b,c.pc==0x59a8u?0x2003u:c.pc==0x59b0u?0x2004u:
            c.pc==0x59b3u?0x2001u:0x2002u,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x59aa: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2:4; break;
    case 0x59ac:
        if(!jb29_read(b,0x2002,&v) || !jb29_write(b,0x2002,(uint8_t)(v+1u))) return false;
        jb29_nz(&c,(uint8_t)(v+1u)); c.pc+=2; n=6; break;
    case 0x59ae:
        if(!jb29_read(b,0x2002,&c.a)) return false;
        jb29_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x59b2: case 0x59b5:
        if(!jb29_pop(b,&c,&c.a)) return false;
        jb29_nz(&c,c.a); ++c.pc; n=4; break;
    case 0x59b8:
        if(!jb29_read(b,0x2003,&lo) || !jb29_read(b,0x2004,&hi)) return false;
        c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
#endif
