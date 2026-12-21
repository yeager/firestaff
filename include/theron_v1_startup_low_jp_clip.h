#ifndef THERON_V1_STARTUP_LOW_JP_CLIP_H
#define THERON_V1_STARTUP_LOW_JP_CLIP_H
#include "theron_v1_startup_low_jp_wait.h"

/* $C39E is reached through the low-JP bitmap inline caller. The outer
 * trampoline and the two saved registers remain below the $C1E4 return. */
static inline bool gr_low_jp_clip_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 static const uint8_t call[]={0x20,0xdf,0xc1};
 static const uint8_t entry[]={0x20,0x81,0x59,0x20,0x9e,0xc3};
 static const uint8_t tail[]={0x62,0x20,0x20,0x00,0x20,0x00,0xc2};
 if(!b || !c || (c->p&0x28u) || c->sp!=0xe4u ||
    (c->pc!=0xc39eu && c->pc!=0xc3a5u) ||
    !theron_v1_startup_low_jp_48_bitmap_frame(b) ||
    !ljw_word(b,0x21e5u,0xc1e4u) || !ljw_word(b,0x2001u,0x490au) ||
    !ljw_word(b,0x2003u,0xc1e2u) || !lus_eq(b,0xc39eu,0xf3u)) return false;
 for(unsigned i=0;i<sizeof call;i++) if(!lus_eq(b,(uint16_t)(0x4908u+i),call[i])) return false;
 for(unsigned i=0;i<sizeof entry;i++) if(!lus_eq(b,(uint16_t)(0xc1dfu+i),entry[i])) return false;
 for(unsigned i=0;i<sizeof tail;i++) if(!lus_eq(b,(uint16_t)(0xc3a1u+i),tail[i])) return false;
 return true;
}
static inline bool gr_low_jp_clip_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 uint8_t lo,hi;
 if(!t || t->active || (ratio!=3 && ratio!=12) || !gr_low_jp_clip_frame(b,c) ||
    c->pc!=0xc39eu || !lus_r(b,0xc39fu,&lo) || !lus_r(b,0xc3a0u,&hi)) return false;
 *t=(TheronV1NativeLoadedTia){.src=(uint16_t)(lo|((unsigned)hi<<8)),
    .dst=0x2062u,.mode=1u,.len=32u,.ratio=ratio,.left=17u*ratio,
    .cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool gr_low_jp_clip_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_clip_frame(b,cpu) || cpu->pc!=0xc3a5u) return false;
 TheronV1ColdCpu c=*cpu;
 if(!lus_push(b,&c,0xc3u) || !lus_push(b,&c,0xa7u)) return false;
 c.pc=0xc200u; *cpu=c; *cycles=7; return true;
}
#endif
