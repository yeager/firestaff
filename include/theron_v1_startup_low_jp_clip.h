#ifndef THERON_V1_STARTUP_LOW_JP_CLIP_H
#define THERON_V1_STARTUP_LOW_JP_CLIP_H
#include "theron_v1_startup_low_jp_wait.h"

/* $C39E is reached through the low-JP bitmap inline caller. The outer
 * trampoline and the two saved registers remain below the $C1E4 return. */
/* The scene inline caller is four bytes above the bitmap caller on the
 * stack. Both retain the same far trampoline and saved bank. */
static inline bool gr_low_jp_scene_clip_root(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xffu && b->mpr[1]==0xf8u &&
    b->mpr[2]==0x68u && b->mpr[3]>=0x68u && b->mpr[3]<=0x87u &&
    b->mpr[5]==0x70u && b->mpr[6]==0x69u && b->mpr[7]==0 &&
    ljw_word(b,0x21e6u,0x4621u) && lus_eq(b,0x21e8u,0x6au) &&
    gr_low_jp_scene_inline_word(b,0x2001u) && ljw_word(b,0x2003u,0xc1e2u) &&
    ljw_word(b,0x21e1u,0xc1e4u);
}
static inline bool gr_low_jp_scene_clip_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 static const uint8_t call[]={0x20,0xdf,0xc1};
 static const uint8_t entry[]={0x20,0x81,0x59,0x20,0x9e,0xc3};
 static const uint8_t tail[]={0x62,0x20,0x20,0x00,0x20,0x00,0xc2};
 if(!c || (c->p&0x28u) || c->sp!=0xe0u ||
    (c->pc!=0xc39eu && c->pc!=0xc3a5u) || !gr_low_jp_scene_clip_root(b))
  return false;
 uint8_t lo,hi;
 if(!lus_r(b,0x2001u,&lo) || !lus_r(b,0x2002u,&hi)) return false;
 uint16_t ptr=(uint16_t)(lo|((unsigned)hi<<8));
 for(unsigned i=0;i<sizeof call;i++) if(!lus_eq(b,(uint16_t)(ptr-2u+i),call[i])) return false;
 for(unsigned i=0;i<sizeof entry;i++) if(!lus_eq(b,(uint16_t)(0xc1dfu+i),entry[i])) return false;
 for(unsigned i=0;i<sizeof tail;i++) if(!lus_eq(b,(uint16_t)(0xc3a1u+i),tail[i])) return false;
 return true;
}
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
 if(!t || t->active || (ratio!=3 && ratio!=12) || !(gr_low_jp_clip_frame(b,c) || gr_low_jp_scene_clip_frame(b,c)) ||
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
 if(!cycles || !(gr_low_jp_clip_frame(b,cpu) || gr_low_jp_scene_clip_frame(b,cpu)) || cpu->pc!=0xc3a5u) return false;
 TheronV1ColdCpu c=*cpu;
 if(!lus_push(b,&c,0xc3u) || !lus_push(b,&c,0xa7u)) return false;
 c.pc=0xc200u; *cpu=c; *cycles=7; return true;
}
/* After the TAI and JSR, $C200 classifies the descriptor and calls
 * the two bank mappers. The mapper saves its own registers on this frame. */
static inline bool gr_low_jp_descriptor_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !c || (c->p&0x28u)) return false;
 bool scene=gr_low_jp_scene_clip_root(b);
 if(!scene && (!theron_v1_startup_low_jp_48_bitmap_frame(b) ||
    !ljw_word(b,0x21e5u,0xc1e4u) || !ljw_word(b,0x2001u,0x490au) ||
    !ljw_word(b,0x2003u,0xc1e2u))) return false;
 unsigned shift=scene?4u:0u;
 if((c->pc>=0xc200u && c->pc<=0xc244u) ||
    (c->pc>=0xc247u && c->pc<=0xc2beu))
  return c->sp==(uint8_t)(0xe2u-shift) &&
      ljw_word(b,(uint16_t)(0x21e3u-shift),0xc3a7u);
 if(c->pc>=0x44e7u && c->pc<=0x44fau) {
  unsigned off=(unsigned)(c->pc-0x44e7u);
  if(off==4u || off==6u || off==14u || off==16u) return false;
  unsigned k=off%10u;
  unsigned extra=k==0u?0u:k==1u?1u:k==8u?1u:k==9u?0u:2u;
  return c->sp==(uint8_t)(0xe0u-shift-extra) &&
      ljw_word(b,(uint16_t)(0x21e1u-shift),off<10u?0xc242u:0xc246u) &&
      ljw_word(b,(uint16_t)(0x21e3u-shift),0xc3a7u);
 }
 return false;
}
/* $C247 returns through $C3A8 with the bitmap caller still live.
 * $C3CE temporarily pushes $C3D0 for the flip helper. */
static inline bool gr_low_jp_bounds_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !c || (c->p&0x28u)) return false;
 bool scene=gr_low_jp_scene_clip_root(b);
 if(!scene && (!theron_v1_startup_low_jp_48_bitmap_frame(b) ||
    !ljw_word(b,0x21e5u,0xc1e4u) || !ljw_word(b,0x2001u,0x490au) ||
    !ljw_word(b,0x2003u,0xc1e2u))) return false;
 unsigned shift=scene?4u:0u;
 if(c->pc>=0xc2bfu && c->pc<=0xc2d1u)
  return c->sp==(uint8_t)(0xe2u-shift) &&
      ljw_word(b,(uint16_t)(0x21e3u-shift),0xc3d0u);
 return c->pc>=0xc3a8u && c->pc<=0xc3f6u && c->sp==(uint8_t)(0xe4u-shift);
}
static inline bool gr_low_jp_finish_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !c || (c->p&0x28u)) return false;
 if(gr_low_jp_scene_clip_root(b)) return c->sp<=0xe0u;
 return c->sp<=0xe4u && theron_v1_startup_low_jp_48_bitmap_frame(b) &&
    ljw_word(b,0x21e5u,0xc1e4u) && ljw_word(b,0x2001u,0x490au) &&
    ljw_word(b,0x2003u,0xc1e2u);
}
/* The scene caller retains the $4621 trampoline four bytes below
 * the bitmap caller. The $C1E4 return has already been consumed. */
static inline bool gr_low_jp_scene_caller_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,uint16_t clear,uint16_t resume)
{
 if(!b || !c || (c->p&0x28u) || !b->bound) return false;
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[3]=0x69u;
 anchor.mpr[5]=0x70u;
 if(anchor.mpr[0]!=0xffu || anchor.mpr[1]!=0xf8u ||
    anchor.mpr[2]!=0x68u || anchor.mpr[6]!=0x69u || anchor.mpr[7]!=0u ||
    !ljw_word(&anchor,0x21e6u,0x4621u) || !lus_eq(&anchor,0x21e8u,0x6au))
  return false;
 uint16_t pc=c->pc;
 if(pc==0xc1f4u || pc==0xc1f5u) {
  return pc==0xc1f4u ? c->sp==0xe1u && lus_eq(b,0x21e2u,0x70u) :
                       c->sp==0xe2u && c->a==0x70u;
 }
 if(b->mpr[3]<0x68u || b->mpr[3]>0x87u || b->mpr[5]!=0x70u) return false;
 if(pc==0xc1e5u)
  return c->sp==0xe2u && gr_low_jp_scene_inline_word(b,0x2001u) &&
      ljw_word(b,0x2003u,0xc1e2u);
 if(pc==0xc1e7u || pc==0xc1eeu || pc==0xc1f0u ||
    pc==0xc1f7u || pc==0xc1fau || pc==0xc1fdu)
  return c->sp==0xe2u;
 if(pc==0xc1f1u)
  return c->sp==0xe1u && lus_eq(b,0x21e2u,0x70u);
 if(pc>=clear && pc<clear+15u)
  return c->sp==0xe0u && ljw_word(b,0x21e1u,0xc1f9u);
 if(pc>=resume && pc<resume+22u) {
  unsigned off=(unsigned)(pc-resume);
  if(!(off==0u || off==1u || off==3u || off==5u || off==7u ||
       off==9u || off==11u || off==13u || off==14u ||
       off==16u || off==17u || off==19u)) return false;
  return c->sp==(off>=17u?0xe4u:off>=14u?0xe3u:0xe2u);
 }
 return false;
}
/* The clip consumes $C1E4. The bitmap caller retains the $4621
 * trampoline and its saved $01/$02 values until the far resume. */
static inline bool gr_low_jp_caller_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,uint16_t clear,uint16_t resume)
{
 if(!b || !c || (c->p&0x28u)) return false;
 uint16_t pc=c->pc;
 /* $C1FD jumps to the far resume with the original $490A inline
  * pointer. The resume consumes the two saved zero-page bytes. */
 if(pc>=0x59a3u && pc<=0x59b6u) {
  uint8_t sp=pc<=0x59b0u?0xe6u:pc<=0x59b3u?0xe7u:0xe8u;
  bool op=pc==0x59a3u || pc==0x59a4u || pc==0x59a6u ||
   pc==0x59a8u || pc==0x59aau || pc==0x59acu || pc==0x59aeu ||
   pc==0x59b0u || pc==0x59b1u || pc==0x59b3u || pc==0x59b4u ||
   pc==0x59b6u;
  return op && c->sp==sp && theron_v1_startup_low_jp_48_bitmap_frame(b) &&
   (pc>0x59b0u || ljw_word(b,0x2001u,0x490au));
 }
 if(pc==0xc1f4u || pc==0xc1f5u) {
  TheronV1SceneColdMappedBus anchor=*b;
  anchor.mpr[3]=0x69u; anchor.mpr[5]=0x70u;
  return theron_v1_startup_low_jp_48_bitmap_frame(&anchor) &&
     (pc==0xc1f4u ? c->sp==0xe5u && lus_eq(b,0x21e6u,0x70u) :
                    c->sp==0xe6u && c->a==0x70u);
 }
 if(!theron_v1_startup_low_jp_48_bitmap_frame(b)) return false;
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
 if(!b || !c || (c->p&0x28u) ||
    !theron_v1_startup_low_jp_48_bitmap_frame(b) ||
    !ljw_word(b,0x21e4u,0xc1f3u) || !lus_eq(b,0x21e6u,0x70u)) return false;
 uint16_t pc=c->pc;
 if(pc==0xc515u || (pc>=0xc518u && pc<0xc51fu)) return c->sp==0xe3u;
 if(pc==0xc51fu || pc==0xc521u) return c->sp==0xe2u;
 if(!ljw_word(b,0x21e2u,0xc517u)) return false;
 if(pc>=0xc4abu && pc<=0xc514u) {
  /* PHA precedes the first $C597 call, PLA follows it. */
  uint8_t sp=(pc>=0xc4b5u && pc<=0xc4bau)?0xe0u:0xe1u;
  return c->sp==sp;
 }
 if(pc>=0xc597u && pc<=0xc5a4u)
  return (c->sp==0xdeu && ljw_word(b,0x21dfu,0xc4b9u)) ||
         (c->sp==0xdfu && ljw_word(b,0x21e0u,0xc4d2u));
 if(pc>=0xc567u && pc<=0xc596u)
  return (c->sp==0xdcu && ljw_word(b,0x21ddu,0xc59eu) &&
          ljw_word(b,0x21dfu,0xc4b9u)) ||
         (c->sp==0xddu && ljw_word(b,0x21deu,0xc59eu) &&
          ljw_word(b,0x21e0u,0xc4d2u));
 return false;
}

/* $C522 retains the saved bitmap pointer above the $C1F3 frame.
 * Tile setup may push three Y values and a nested mapper frame. */
static inline bool gr_low_jp_tile_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !c || (c->p&0x28u) ||
    (b->mpr[5]!=0x70u && b->mpr[5]!=0x69u) ||
    !ljw_word(b,0x21e4u,0xc1f3u) || !lus_eq(b,0x21e6u,0x70u))
  return false;
 /* $C51C saves $22/$21 once. The $C721 cursor advances those
  * bytes and $C527 can branch back to $C522 without saving again.
  * The renderer leaves MPR5 at $69; the saved MPR5 remains $70. */
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[5]=0x70u;
 if(!theron_v1_startup_low_jp_48_bitmap_frame(&anchor)) return false;
 if(b->mpr[5]==0x70u) {
  uint8_t lo,hi;
  if(!lus_r(b,0x2021u,&lo) || !lus_r(b,0x2022u,&hi) ||
     !ljw_word(b,0x21e2u,(uint16_t)(lo|((unsigned)hi<<8)))) return false;
 } else {
  static const uint8_t save[]={0xa5u,0x22u,0x48u,0xa5u,0x21u,0x48u,
                                0x20u,0x18u,0xc6u,0xc6u,0xc4u,0xd0u,0xf9u};
  for(unsigned i=0;i<sizeof save;i++)
   if(!lus_eq(b,(uint16_t)(0xc51cu+i),save[i])) return false;
 }
 if(c->pc==0xc522u) return c->sp==0xe1u;
 if(!ljw_word(b,0x21e0u,0xc524u)) return false;
 if(c->pc>=0xc618u && c->pc<=0xc62fu) return c->sp==0xdfu;
 if(c->pc==0xc630u) return c->sp==0xdeu;
 if(c->pc==0xc632u) return c->sp==0xdeu;
 if(c->pc==0xc633u || c->pc==0xc635u) return c->sp==0xddu;
 if(c->pc>=0xc636u && c->pc<=0xc642u)
  return c->sp==0xdcu;
 if(c->pc>=0xc645u && c->pc<=0xc64bu) return c->sp==0xdcu;
 uint16_t mapper=0x44e7u;
 if(c->pc>=mapper && c->pc<mapper+10u) {
  unsigned off=(unsigned)(c->pc-mapper);
  if(off==4u || off==6u) return false;
  uint8_t sp=off==0u || off==9u?0xdau:
             off==1u || off==8u?0xd9u:0xd8u;
  return c->sp==sp && ljw_word(b,0x21dbu,0xc644u);
 }
 return false;
}
/* The tile renderer temporarily maps the bitmap planes into MPR3/5.
 * Validate the retained caller independently of those transient mappings. */
static inline bool gr_low_jp_render_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !c || (c->p&0x28u) || c->sp>0xdfu) return false;
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[3]=0x69u;
 anchor.mpr[5]=0x70u;
 return theron_v1_startup_low_jp_48_bitmap_frame(&anchor) &&
    ljw_word(b,0x21e0u,0xc524u) &&
    ljw_word(b,0x21e4u,0xc1f3u) && lus_eq(b,0x21e6u,0x70u);
}
/* Row calls may temporarily replace MPR6 with the callback bank. The
 * saved bitmap pointer and caller remain on the original stack. */
static inline bool gr_low_jp_row_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !c || (c->p&0x28u) || c->sp<0xd8u || c->sp>0xe1u ||
    (b->mpr[6]!=0x69u && b->mpr[6]!=0x6du)) return false;
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[3]=0x69u;
 anchor.mpr[5]=0x70u;
 anchor.mpr[6]=0x69u;
 return theron_v1_startup_low_jp_48_bitmap_frame(&anchor) &&
    ljw_word(b,0x21e4u,0xc1f3u) && lus_eq(b,0x21e6u,0x70u);
}
/* The row resume consumes the saved bitmap pointer before the next
 * iteration. The $C597 helper can itself call $C567. */
static inline bool gr_low_jp_row_resume_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c, unsigned phase)
{
 if(!b || !c || (c->p&0x28u) || b->mpr[6]!=0x69u) return false;
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[3]=0x69u; anchor.mpr[5]=0x70u;
 if(!theron_v1_startup_low_jp_48_bitmap_frame(&anchor) ||
    !ljw_word(b,0x21e4u,0xc1f3u) || !lus_eq(b,0x21e6u,0x70u))
  return false;
 uint16_t pc=c->pc;
 if(phase==33u) {
  if(pc==0xc52eu || pc==0xc530u) return c->sp==0xe1u;
  if(pc==0xc531u || pc==0xc532u || pc==0xc534u || pc==0xc536u)
   return c->sp==0xe2u;
  if(pc==0xc537u || pc==0xc539u || pc==0xc53bu || pc==0xc53du ||
     pc==0xc540u || pc==0xc542u || pc==0xc544u || pc==0xc546u)
   return c->sp==0xe3u;
  return false;
 }
 if(phase==35u) {
  if(pc>=0xc597u && pc<=0xc5a4u)
   return c->sp==0xe1u && ljw_word(b,0x21e2u,0xc53fu);
  if(pc>=0xc567u && pc<=0xc596u)
   return c->sp==0xdfu && ljw_word(b,0x21e0u,0xc59eu) &&
      ljw_word(b,0x21e2u,0xc53fu);
  return false;
 }
 if(phase==36u) {
  if(pc==0xc518u || pc==0xc51au || pc==0xc51cu || pc==0xc51eu)
   return c->sp==0xe3u;
  if(pc==0xc51fu || pc==0xc521u) return c->sp==0xe2u;
 }
 return false;
}
/* Scene continuation retains the $4621 trampoline after $C1E4 is consumed.
 * Mapper and renderer calls may temporarily replace MPR3 and MPR5. */
static inline bool gr_low_jp_scene_caller_root(TheronV1SceneColdMappedBus *b)
{
 if(!b || !b->bound) return false;
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[3]=0x69u;
 anchor.mpr[5]=0x70u;
 anchor.mpr[6]=0x69u;
 return anchor.mpr[0]==0xffu && anchor.mpr[1]==0xf8u &&
    anchor.mpr[2]==0x68u && anchor.mpr[7]==0u &&
    ljw_word(&anchor,0x21e6u,0x4621u) && lus_eq(&anchor,0x21e8u,0x6au);
}
static inline bool gr_low_jp_scene_draw_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !c || (c->p&0x28u) ||
    !gr_low_jp_scene_caller_root(b) ||
    !ljw_word(b,0x21e0u,0xc1f3u) || !lus_eq(b,0x21e2u,0x70u)) return false;
 uint16_t pc=c->pc;
 if(pc==0xc515u || (pc>=0xc518u && pc<0xc51fu)) return c->sp==0xdfu;
 if(pc==0xc51fu || pc==0xc521u) return c->sp==0xdeu;
 if(!ljw_word(b,0x21deu,0xc517u)) return false;
 if(pc>=0xc4abu && pc<=0xc514u) {
  /* PHA precedes the first $C597 call, PLA follows it. */
  uint8_t sp=(pc>=0xc4b5u && pc<=0xc4bau)?0xdcu:0xddu;
  return c->sp==sp;
 }
 if(pc>=0xc597u && pc<=0xc5a4u)
  return (c->sp==0xdau && ljw_word(b,0x21dbu,0xc4b9u)) ||
         (c->sp==0xdbu && ljw_word(b,0x21dcu,0xc4d2u));
 if(pc>=0xc567u && pc<=0xc596u)
  return (c->sp==0xd8u && ljw_word(b,0x21d9u,0xc59eu) &&
          ljw_word(b,0x21dbu,0xc4b9u)) ||
         (c->sp==0xd9u && ljw_word(b,0x21dau,0xc59eu) &&
          ljw_word(b,0x21dcu,0xc4d2u));
 return false;
}

/* $C522 retains the saved bitmap pointer above the $C1F3 frame.
 * Tile setup may push three Y values and a nested mapper frame. */
static inline bool gr_low_jp_scene_tile_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !c || (c->p&0x28u) ||
    (b->mpr[5]!=0x70u && b->mpr[5]!=0x69u) ||
    !ljw_word(b,0x21e0u,0xc1f3u) || !lus_eq(b,0x21e2u,0x70u))
  return false;
 /* $C51C saves $22/$21 once. The $C721 cursor advances those
  * bytes and $C527 can branch back to $C522 without saving again.
  * The renderer leaves MPR5 at $69; the saved MPR5 remains $70. */
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[5]=0x70u;
 if(!gr_low_jp_scene_caller_root(&anchor)) return false;
 if(b->mpr[5]==0x70u) {
  uint8_t lo,hi;
  if(!lus_r(b,0x2021u,&lo) || !lus_r(b,0x2022u,&hi) ||
     !ljw_word(b,0x21deu,(uint16_t)(lo|((unsigned)hi<<8)))) return false;
 } else {
  static const uint8_t save[]={0xa5u,0x22u,0x48u,0xa5u,0x21u,0x48u,
                                0x20u,0x18u,0xc6u,0xc6u,0xc4u,0xd0u,0xf9u};
  for(unsigned i=0;i<sizeof save;i++)
   if(!lus_eq(b,(uint16_t)(0xc51cu+i),save[i])) return false;
 }
 if(c->pc==0xc522u) return c->sp==0xddu;
 if(!ljw_word(b,0x21dcu,0xc524u)) return false;
 if(c->pc>=0xc618u && c->pc<=0xc62fu) return c->sp==0xdbu;
 if(c->pc==0xc630u) return c->sp==0xdau;
 if(c->pc==0xc632u) return c->sp==0xdau;
 if(c->pc==0xc633u || c->pc==0xc635u) return c->sp==0xd9u;
 if(c->pc>=0xc636u && c->pc<=0xc642u)
  return c->sp==0xd8u;
 if(c->pc>=0xc645u && c->pc<=0xc64bu) return c->sp==0xd8u;
 uint16_t mapper=0x44e7u;
 if(c->pc>=mapper && c->pc<mapper+10u) {
  unsigned off=(unsigned)(c->pc-mapper);
  if(off==4u || off==6u) return false;
  uint8_t sp=off==0u || off==9u?0xd6u:
             off==1u || off==8u?0xd5u:0xd4u;
  return c->sp==sp && ljw_word(b,0x21d7u,0xc644u);
 }
 return false;
}
/* The tile renderer temporarily maps the bitmap planes into MPR3/5.
 * Validate the retained caller independently of those transient mappings. */
static inline bool gr_low_jp_scene_render_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !c || (c->p&0x28u) || c->sp>0xdbu) return false;
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[3]=0x69u;
 anchor.mpr[5]=0x70u;
 return gr_low_jp_scene_caller_root(&anchor) &&
    ljw_word(b,0x21dcu,0xc524u) &&
    ljw_word(b,0x21e0u,0xc1f3u) && lus_eq(b,0x21e2u,0x70u);
}
/* Row calls may temporarily replace MPR6 with the callback bank. The
 * saved bitmap pointer and caller remain on the original stack. */
static inline bool gr_low_jp_scene_row_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !c || (c->p&0x28u) || c->sp<0xd4u || c->sp>0xddu ||
    (b->mpr[6]!=0x69u && b->mpr[6]!=0x6du)) return false;
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[3]=0x69u;
 anchor.mpr[5]=0x70u;
 anchor.mpr[6]=0x69u;
 return gr_low_jp_scene_caller_root(&anchor) &&
    ljw_word(b,0x21e0u,0xc1f3u) && lus_eq(b,0x21e2u,0x70u);
}
/* The row resume consumes the saved bitmap pointer before the next
 * iteration. The $C597 helper can itself call $C567. */
static inline bool gr_low_jp_scene_row_resume_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c, unsigned phase)
{
 if(!b || !c || (c->p&0x28u) || b->mpr[6]!=0x69u) return false;
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[3]=0x69u; anchor.mpr[5]=0x70u;
 if(!gr_low_jp_scene_caller_root(&anchor) ||
    !ljw_word(b,0x21e0u,0xc1f3u) || !lus_eq(b,0x21e2u,0x70u))
  return false;
 uint16_t pc=c->pc;
 if(phase==33u) {
  if(pc==0xc52eu || pc==0xc530u) return c->sp==0xddu;
  if(pc==0xc531u || pc==0xc532u || pc==0xc534u || pc==0xc536u)
   return c->sp==0xdeu;
  if(pc==0xc537u || pc==0xc539u || pc==0xc53bu || pc==0xc53du ||
     pc==0xc540u || pc==0xc542u || pc==0xc544u || pc==0xc546u)
   return c->sp==0xdfu;
  return false;
 }
 if(phase==35u) {
  if(pc>=0xc597u && pc<=0xc5a4u)
   return c->sp==0xddu && ljw_word(b,0x21deu,0xc53fu);
  if(pc>=0xc567u && pc<=0xc596u)
   return c->sp==0xdbu && ljw_word(b,0x21dcu,0xc59eu) &&
      ljw_word(b,0x21deu,0xc53fu);
  return false;
 }
 if(phase==36u) {
  if(pc==0xc518u || pc==0xc51au || pc==0xc51cu || pc==0xc51eu)
   return c->sp==0xdfu;
  if(pc==0xc51fu || pc==0xc521u) return c->sp==0xdeu;
 }
 return false;
}
#endif
