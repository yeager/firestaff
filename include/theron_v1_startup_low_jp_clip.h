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
/* After the TAI and JSR, $C200 classifies the descriptor and calls
 * the two bank mappers. The mapper saves its own registers on this frame. */
static inline bool gr_low_jp_descriptor_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !c || (c->p&0x28u) ||
    !theron_v1_startup_low_jp_48_bitmap_frame(b) ||
    !ljw_word(b,0x21e5u,0xc1e4u) || !ljw_word(b,0x2001u,0x490au) ||
    !ljw_word(b,0x2003u,0xc1e2u)) return false;
 if((c->pc>=0xc200u && c->pc<=0xc244u) ||
    (c->pc>=0xc247u && c->pc<=0xc2beu))
  return c->sp==0xe2u && ljw_word(b,0x21e3u,0xc3a7u);
 if(c->pc>=0x44e7u && c->pc<=0x44fau) {
  unsigned off=(unsigned)(c->pc-0x44e7u);
  if(off==4u || off==6u || off==14u || off==16u) return false;
  unsigned k=off%10u;
  unsigned extra=k==0u?0u:k==1u?1u:k==8u?1u:k==9u?0u:2u;
  return c->sp==(uint8_t)(0xe0u-extra) &&
      ljw_word(b,0x21e1u,off<10u?0xc242u:0xc246u) &&
      ljw_word(b,0x21e3u,0xc3a7u);
 }
 return false;
}
/* $C247 returns through $C3A8 with the bitmap caller still live.
 * $C3CE temporarily pushes $C3D0 for the flip helper. */
static inline bool gr_low_jp_bounds_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !c || (c->p&0x28u) || !theron_v1_startup_low_jp_48_bitmap_frame(b) ||
    !ljw_word(b,0x21e5u,0xc1e4u) || !ljw_word(b,0x2001u,0x490au) ||
    !ljw_word(b,0x2003u,0xc1e2u)) return false;
 if(c->pc>=0xc2bfu && c->pc<=0xc2d1u)
  return c->sp==0xe2u && ljw_word(b,0x21e3u,0xc3d0u);
 return c->pc>=0xc3a8u && c->pc<=0xc3f6u && c->sp==0xe4u;
}
static inline bool gr_low_jp_finish_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 return b && c && !(c->p&0x28u) && c->sp<=0xe4u &&
    theron_v1_startup_low_jp_48_bitmap_frame(b) &&
    ljw_word(b,0x21e5u,0xc1e4u) && ljw_word(b,0x2001u,0x490au) &&
    ljw_word(b,0x2003u,0xc1e2u);
}
/* The clip consumes $C1E4. The bitmap caller retains the $4621
 * trampoline and its saved $01/$02 values until the far resume. */
static inline bool gr_low_jp_caller_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,uint16_t clear,uint16_t resume)
{
 if(!b || !c || (c->p&0x28u) || !theron_v1_startup_low_jp_48_bitmap_frame(b))
  return false;
 uint16_t pc=c->pc;
 if(pc==0xc1e5u || pc==0xc1e7u || pc==0xc1eeu || pc==0xc1f0u ||
    pc==0xc1f7u || pc==0xc1fau || pc==0xc1fdu)
  return c->sp==0xe6u;
 if(pc==0xc1f1u)
  return c->sp==0xe5u && lus_eq(b,0x21e6u,0x70u);
 if(pc>=clear && pc<clear+15u)
  return c->sp==0xe4u && ljw_word(b,0x21e5u,0xc1f9u);
 if(pc>=resume && pc<resume+22u) {
  unsigned off=(unsigned)(pc-resume);
  if(!(off==0u || off==1u || off==3u || off==5u || off==7u ||
       off==9u || off==11u || off==13u || off==14u ||
       off==16u || off==17u || off==19u)) return false;
  return c->sp==(off>=17u?0xe8u:off>=14u?0xe7u:0xe6u);
 }
 return false;
}
/* $C515 is reached after the low-JP clipping caller saves MPR5.
 * The bitmap setup's own JSRs may temporarily occupy the lower stack. */
static inline bool gr_low_jp_draw_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 return b && c && !(c->p&0x28u) && c->sp<=0xe3u &&
    theron_v1_startup_low_jp_48_bitmap_frame(b) &&
    ljw_word(b,0x21e4u,0xc1f3u) && lus_eq(b,0x21e6u,0x70u);
}
#endif
