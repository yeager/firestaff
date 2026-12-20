#ifndef THERON_V1_STARTUP_SPRITE_CLIP_FRAME_H
#define THERON_V1_STARTUP_SPRITE_CLIP_FRAME_H
#include "theron_v1_scene_cold_host.h"
#include "theron_v1_startup_cf3a.h"
/* The US low-bank sprite retains its saved MPR5 at $E7 and
 * the $4E82 return at $E8. The inline helper saved $01/$02
 * as data at $E5/$E6; $C1E4 remains live through $C200. */
static inline bool theron_v1_startup_us_sprite_clip_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool descriptor)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[6]!=0x69 ||
    b->mpr[7]!=0 || !theron_v1_startup_us_c100_outer(b) ||
    c->sp!=(descriptor?0xe0u:0xe2u)) return false;
 uint8_t v;
 const uint8_t frame[]={0xe4,0xc1};
 for(unsigned i=0;i<sizeof frame;i++)
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21e3u+i),&v) ||
     v!=frame[i]) return false;
 if(descriptor &&
    (!theron_v1_scene_cold_bus_read(b,0x21e1,&v) || v!=0xa7 ||
     !theron_v1_scene_cold_bus_read(b,0x21e2,&v) || v!=0xc3)) return false;
 return true;
}
/* $C3A8 resumes after $C200. $C3CE may push a temporary
 * $C3D0 return for the $C2BF flip helper. The outer $C1E4 and
 * the low-bank caller frame remain live in both cases. */
static inline bool theron_v1_startup_us_sprite_bounds_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 if(!c) return false;
 bool flip=c->pc>=0xc2bfu && c->pc<=0xc2d1u;
 if(c->sp!=(flip?0xe0u:0xe2u)) return false;
 TheronV1ColdCpu anchor=*c; anchor.sp=0xe2u;
 if(!theron_v1_startup_us_sprite_clip_frame(b,&anchor,false)) return false;
 uint8_t lo,hi;
 return !flip || (theron_v1_scene_cold_bus_read(b,0x21e1,&lo) &&
   theron_v1_scene_cold_bus_read(b,0x21e2,&hi) && lo==0xd0 && hi==0xc3);
}
/* The JP C100 sprite has the same clip call stack as the US sprite,
 * with the JP outline return and source signature. */
static inline bool theron_v1_startup_jp_sprite_clip_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool descriptor)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[6]!=0x69 ||
    b->mpr[7]!=0 || !theron_v1_startup_jp_c100_bitmap_frame(b) ||
    c->sp!=(descriptor?0xe0u:0xe2u)) return false;
 uint8_t v;
 if(!theron_v1_scene_cold_bus_read(b,0x21e3,&v) || v!=0xe4 ||
    !theron_v1_scene_cold_bus_read(b,0x21e4,&v) || v!=0xc1) return false;
 return !descriptor ||
    (theron_v1_scene_cold_bus_read(b,0x21e1,&v) && v==0xa7 &&
     theron_v1_scene_cold_bus_read(b,0x21e2,&v) && v==0xc3);
}
/* $C3A8 resumes after $C200 with the JP low-bank caller still live.
 * The $C2BF flip helper adds a temporary return word. */
static inline bool theron_v1_startup_jp_sprite_bounds_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 if(!c) return false;
 bool flip=c->pc>=0xc2bfu && c->pc<=0xc2d1u;
 if(c->sp!=(flip?0xe0u:0xe2u)) return false;
 TheronV1ColdCpu anchor=*c; anchor.sp=0xe2u;
 if(!theron_v1_startup_jp_sprite_clip_frame(b,&anchor,false)) return false;
 uint8_t lo,hi;
 return !flip || (theron_v1_scene_cold_bus_read(b,0x21e1,&lo) &&
   theron_v1_scene_cold_bus_read(b,0x21e2,&hi) && lo==0xd0 && hi==0xc3);
}
/* Once $C39E returns, $E3/$E4 hold its $C1E4 return until
 * clipping consumes it. The saved $C100 bank and outer return survive
 * the draw, clear and inline-resume calls. */
static inline bool theron_v1_startup_c100_sprite_draw_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,bool clipping)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[6]!=0x69 ||
    b->mpr[7]!=0 || !(jp ? theron_v1_startup_jp_c100_bitmap_frame(b) :
      theron_v1_startup_us_c100_outer(b)) ||
    c->sp>0xe6u) return false;
 uint8_t lo,hi;
 return !clipping ||
   (c->sp<=0xe2u && theron_v1_scene_cold_bus_read(b,0x21e3,&lo) &&
    theron_v1_scene_cold_bus_read(b,0x21e4,&hi) && lo==0xe4u && hi==0xc1u);
}
static inline bool theron_v1_startup_us_sprite_draw_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool clipping)
{ return theron_v1_startup_c100_sprite_draw_frame(b,c,false,clipping); }
/* The $C200 call retains the $5981-saved pointer and the $49B4
 * mapper frame. Those three bytes are data, not return addresses. */
static inline bool theron_v1_startup_sprite_clip_parent(
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,bool);
static inline bool theron_v1_startup_sprite_clip_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp)
{
 if(!b || !b->bound || !c || c->sp!=0xe0 || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[6]!=0x69 ||
    b->mpr[7]!=0 || (c->p&0x28u)) return false;
 uint8_t lo,hi;
 if(!theron_v1_scene_cold_bus_read(b,0x21e1,&lo) ||
    !theron_v1_scene_cold_bus_read(b,0x21e2,&hi) || lo!=0xa7 || hi!=0xc3)
  return false;
 return theron_v1_startup_sprite_clip_parent(b,c,jp);
}
/* Anchor is $E0; descriptor return bytes $E1/$E2 are checked by
 * the caller when live. The remaining source frame starts at $E3. */
static inline bool theron_v1_startup_sprite_clip_parent_from(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,unsigned first)
{
 /* The selected C7 sprite retains its direct $4950/$4956 caller
  * instead of the reference mapper's $49E1/$49E7 frame. */
 uint8_t discriminator;
 if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|
      (uint8_t)(c->sp+11u)),&discriminator)) return false;
 if (discriminator==0xc7u) {
  const uint8_t selected[]={
   jp?0x21:0x27,0x46,0x6b,jp?0xe9:0xf7,0xc7,
   jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
   jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
   jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
  uint8_t v;
  for(unsigned i=first>6u?first:6u;i<6u+sizeof selected;i++) {
   if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|
       (uint8_t)(c->sp+1u+i)),&v) || v!=selected[i-6u]) return false;
  }
  return true;
 }
 const uint8_t expected[]={
  0xa7,0xc3,0xe4,0xc1,0,0,0,0x6b,
  jp?0x21:0x27,0x46,0x6b,jp?0xd7:0xd9,0x5d,
  jp?0xd6:0xe4,0xcc,jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,
  jp?0x1c:0x2f,0xcc,jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
  jp?0x04:0x07,0x42,0x3f,0x40
 };
 for(unsigned i=0;i<sizeof expected;i++) {
  if(i<first || (i>=4u && i<=6u)) continue;
  uint8_t v;
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|
      (uint8_t)(c->sp+1u+i)),&v) || v!=expected[i]) return false;
 }
 return true;
}
static inline bool theron_v1_startup_sprite_clip_parent(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp)
{ return theron_v1_startup_sprite_clip_parent_from(b,c,jp,2u); }
/* After the outer $C1E4 RTS, $E1..$E4 may be reused by nested calls.
 * The saved pointer and remaining startup frames stay live at $E5 onward. */
static inline bool theron_v1_startup_sprite_post_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp)
{
 if(!b || !b->bound || !c || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    (c->p&0x28u)) return false;
 TheronV1ColdCpu anchor=*c; anchor.sp=0xe0;
 return theron_v1_startup_sprite_clip_parent_from(b,&anchor,jp,4u);
}
/* After $C2BE RTS the descriptor return at $E1/$E2 is reusable
 * stack storage. The outer $C1E4 and saved mapper frames remain live.
 * $C3CE temporarily pushes $C3D0 for the $C2BF flip helper. */
static inline bool theron_v1_startup_sprite_bounds_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp)
{
 if(!b || !b->bound || !c || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    (c->p&0x28u)) return false;
 bool flip=c->pc>=0xc2bfu && c->pc<=0xc2d1u;
 if(c->sp!=(flip?0xe0u:0xe2u)) return false;
 if(flip) {
  uint8_t lo,hi;
  if(!theron_v1_scene_cold_bus_read(b,0x21e1,&lo) ||
     !theron_v1_scene_cold_bus_read(b,0x21e2,&hi) || lo!=0xd0 || hi!=0xc3)
   return false;
 }
 /* Reuse the descriptor's source-owned parent frame without requiring
  * the now-popped descriptor return word. */
 TheronV1ColdCpu anchor=*c; anchor.sp=0xe0;
 return theron_v1_startup_sprite_clip_parent(b,&anchor,jp);
}

/* $59A3/$59A5 restores the saved $01/$02 after the sprite inline call.
 * The return address is computed from the live $272B extent. */
static inline bool theron_v1_startup_sprite_resume_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,uint16_t target)
{
 if(!theron_v1_startup_sprite_post_frame(b,c,jp)) return false;
 uint8_t discriminator;
 if(!theron_v1_scene_cold_bus_read(b,0x21ebu,&discriminator)) return false;
 bool selected=discriminator==0xc7u;
 uint16_t base=jp?0x59a3u:0x59a5u;
 uint16_t caller=selected?(jp?0x4950u:0x4956u):(jp?0x49e1u:0x49e7u);
 unsigned off=(uint16_t)(c->pc-base);
 if(!(off==0u || off==1u || off==3u || off==5u || off==7u ||
      off==9u || off==11u || off==13u || off==14u ||
      off==16u || off==17u || off==19u)) return false;
 if(c->sp!=(off>=17u?0xe6u:off>=14u?0xe5u:0xe4u)) return false;
 const uint8_t call[]={0x20,0xdf,0xc1};
 uint8_t v;
 for(unsigned i=0;i<sizeof call;i++)
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(caller+i),&v) || v!=call[i]) return false;
 if(off<=14u && (!theron_v1_scene_cold_bus_read(b,0x2001,&v) || v!=(uint8_t)(caller+2u)))
  return false;
 if(off<=17u && (!theron_v1_scene_cold_bus_read(b,0x2002,&v) ||
    v!=(off>=9u?(uint8_t)(target>>8):(uint8_t)((caller+2u)>>8))))
  return false;
 if(!theron_v1_scene_cold_bus_read(b,0x2003,&v) || v!=(off>=5u?(uint8_t)target:0xe2u) ||
    !theron_v1_scene_cold_bus_read(b,0x2004,&v) || v!=(off>=13u?(uint8_t)(target>>8):0xc1u))
  return false;
 return true;
}

/* $C515 is called with raw $C1F3 above the saved MPR5 byte. The
 * bitmap and tile setup may push temporary frames below these bytes. */
static inline bool theron_v1_startup_sprite_draw_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,uint8_t saved)
{
 if(!theron_v1_startup_sprite_post_frame(b,c,jp) || c->sp>=0xe2u ||
    b->mpr[5]!=saved) return false;
 uint8_t lo,hi,bank;
 return theron_v1_scene_cold_bus_read(b,0x21e2,&lo) && lo==0xf3u &&
    theron_v1_scene_cold_bus_read(b,0x21e3,&hi) && hi==0xc1u &&
    theron_v1_scene_cold_bus_read(b,0x21e4,&bank) && bank==saved;
}

/* Tile rendering can remap MPR5. The saved byte remains at $E4;
 * the caller's $C1F3 return and outer startup frame remain live. */
static inline bool theron_v1_startup_sprite_tile_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,uint8_t saved)
{
 if(!theron_v1_startup_sprite_post_frame(b,c,jp) || c->sp>=0xe2u) return false;
 uint8_t lo,hi,bank;
 return theron_v1_scene_cold_bus_read(b,0x21e2,&lo) && lo==0xf3u &&
    theron_v1_scene_cold_bus_read(b,0x21e3,&hi) && hi==0xc1u &&
    theron_v1_scene_cold_bus_read(b,0x21e4,&bank) && bank==saved;
}

/* Row callbacks temporarily replace MPR6 with $6D. The bitmap caller's
 * saved values at $E0/$E1 are data; the startup frame starts at $E2. */
static inline bool theron_v1_startup_sprite_row_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,uint8_t saved)
{
 if(!b || !b->bound || !c || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || (b->mpr[6]!=0x69 && b->mpr[6]!=0x6d) ||
    b->mpr[7]!=0 || (c->p&0x28u) || c->sp>=0xe2u) return false;
 uint8_t lo,hi,bank;
 TheronV1ColdCpu anchor=*c; anchor.sp=0xe0;
 return theron_v1_startup_sprite_clip_parent_from(b,&anchor,jp,4u) &&
    theron_v1_scene_cold_bus_read(b,0x21e2,&lo) && lo==0xf3u &&
    theron_v1_scene_cold_bus_read(b,0x21e3,&hi) && hi==0xc1u &&
    theron_v1_scene_cold_bus_read(b,0x21e4,&bank) && bank==saved;
}

/* Row callbacks use the same reverse trampoline as startup far calls,
 * but retain their own $C52D return above the sprite frame. */
static inline bool theron_v1_startup_sprite_row_restore(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,uint8_t saved)
{
 if (!c || c->pc!=(jp?0x4622u:0x4628u) || c->sp!=0xdcu ||
     !theron_v1_startup_sprite_row_frame(b,c,jp,saved) || b->mpr[6]!=0x6du)
  return false;
 uint8_t v;
 const uint8_t frame[]={0x69,0x2d,0xc5};
 for (unsigned i=0;i<sizeof frame;i++)
  if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|
      (uint8_t)(c->sp+1u+i)),&v) || v!=frame[i]) return false;
 return true;
}

/* After the last bitmap RTS, PLA restores the bank saved by $C1F0.
 * TAM uses the popped byte in A, so the stack byte is live only at $C1F4. */
static inline bool theron_v1_startup_sprite_restore_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,uint8_t saved)
{
 if(!theron_v1_startup_sprite_post_frame(b,c,jp)) return false;
 if(c->pc==0xc1f4u) {
  uint8_t bank;
  return c->sp==0xe3u && theron_v1_scene_cold_bus_read(b,0x21e4,&bank) &&
      bank==saved;
 }
 return c->pc==0xc1f5u && c->sp==0xe4u && c->a==saved;
}

/* The $C100 bitmap keeps its regional outline frame while tile code remaps MPR5. */
static inline bool theron_v1_startup_c100_sprite_parent(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    (b->mpr[6]!=0x69 && b->mpr[6]!=0x6d) || b->mpr[7]!=0) return false;
 /* Check the same outer frame with its saved mapping. The live bus
  * remains unchanged. */
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[5]=0x70; anchor.mpr[6]=0x69;
 return jp ? theron_v1_startup_jp_c100_bitmap_frame(&anchor) :
     theron_v1_startup_us_c100_outer(&anchor);
}
static inline bool theron_v1_startup_c100_sprite_tile_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,uint8_t saved)
{
 uint8_t lo,hi,bank;
 return theron_v1_startup_c100_sprite_parent(b,c,jp) && c->sp<0xe2 &&
    theron_v1_scene_cold_bus_read(b,0x21e2,&lo) && lo==0xf3 &&
    theron_v1_scene_cold_bus_read(b,0x21e3,&hi) && hi==0xc1 &&
    theron_v1_scene_cold_bus_read(b,0x21e4,&bank) && bank==saved && saved==0x70;
}
static inline bool theron_v1_startup_c100_sprite_row_restore(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,uint8_t saved)
{
 uint8_t v;
 const uint8_t frame[]={0x69,0x2d,0xc5};
 if(!c || c->pc!=(jp?0x4622:0x4628) || c->sp!=0xdc || b->mpr[6]!=0x6d ||
    !theron_v1_startup_c100_sprite_tile_frame(b,c,jp,saved)) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21ddu+i),&v) ||
     v!=frame[i]) return false;
 return true;
}
static inline bool theron_v1_startup_c100_sprite_restore_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,uint8_t saved)
{
 uint8_t bank;
 if(!theron_v1_startup_c100_sprite_parent(b,c,jp) || saved!=0x70) return false;
 if(c->pc==0xc1f4) return c->sp==0xe3 &&
    theron_v1_scene_cold_bus_read(b,0x21e4,&bank) && bank==saved;
 return c->pc==0xc1f5 && c->sp==0xe4 && c->a==saved;
}
/* $59A3 resumes the inline call at $C13D. $01/$02 are scratch
 * throughout the descriptor calculation, so validate their live
 * values at each instruction boundary. */
static inline bool theron_v1_startup_c100_sprite_resume_frame(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,uint16_t target)
{
 if(!theron_v1_startup_c100_sprite_parent(b,c,jp)) return false;
 unsigned off=(uint16_t)(c->pc-(jp?0x59a3u:0x59a5u));
 if(!(off==0u || off==1u || off==3u || off==5u || off==7u ||
      off==9u || off==11u || off==13u || off==14u ||
      off==16u || off==17u || off==19u)) return false;
 if(c->sp!=(off>=17u?0xe6u:off>=14u?0xe5u:0xe4u)) return false;
 const uint8_t call[]={0x20,0xdf,0xc1}; uint8_t v;
 for(unsigned i=0;i<sizeof call;i++)
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xc13du+i),&v) ||
     v!=call[i]) return false;
 if(off<=14u && (!theron_v1_scene_cold_bus_read(b,0x2001,&v) || v!=0x3f))
  return false;
 if(off<=17u && (!theron_v1_scene_cold_bus_read(b,0x2002,&v) ||
    v!=(off>=9u?(uint8_t)(target>>8):0xc1))) return false;
 return theron_v1_scene_cold_bus_read(b,0x2003,&v) &&
    v==(off>=5u?(uint8_t)target:0xe2u) &&
    theron_v1_scene_cold_bus_read(b,0x2004,&v) &&
    v==(off>=13u?(uint8_t)(target>>8):0xc1u);
}

/* After the US inline sprite returns, $C146 restores the bank saved by
 * $C100 and returns to the $4E83 caller. */
static inline bool theron_v1_startup_us_sprite_epilogue_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !theron_v1_startup_c100_sprite_parent(b,cpu,false)) return false;
 uint8_t v,lo,hi;
 if(!theron_v1_scene_cold_bus_read(b,0xc146,&v) || v!=0x68 ||
    !theron_v1_scene_cold_bus_read(b,0xc147,&v) || v!=0x53 ||
    !theron_v1_scene_cold_bus_read(b,0xc148,&v) || v!=0x20 ||
    !theron_v1_scene_cold_bus_read(b,0xc149,&v) || v!=0x60 ||
    !theron_v1_scene_cold_bus_read(b,0x21e7,&v) || v!=0x70) return false;
 TheronV1ColdCpu c=*cpu;
 switch(c.pc) {
 case 0xc146:
  if(c.sp!=0xe6 || !theron_v1_scene_cold_bus_read(b,0x21e7,&c.a)) return false;
  ++c.sp; c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a?0u:2u));
  ++c.pc; *cycles=4; break;
 case 0xc147:
  if(c.sp!=0xe7 || c.a!=0x70 ||
     !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
  c.pc+=2; *cycles=5; break;
 case 0xc149:
  if(c.sp!=0xe7 || b->mpr[5]!=0x70 ||
     !theron_v1_scene_cold_bus_read(b,0x21e8,&lo) || lo!=0x82 ||
     !theron_v1_scene_cold_bus_read(b,0x21e9,&hi) || hi!=0x4e) return false;
  c.sp+=2; c.pc=0x4e83; *cycles=7; break;
 default: return false;
 }
 *cpu=c; return true;
}

#endif
