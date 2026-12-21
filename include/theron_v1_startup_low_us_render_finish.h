#ifndef THERON_V1_STARTUP_LOW_US_RENDER_FINISH_H
#define THERON_V1_STARTUP_LOW_US_RENDER_FINISH_H
#include "theron_v1_startup_low_us_glyph_copy.h"

/* The first display wrapper retains the $D1CD caller and two extra
 * saved pointer bytes after its nested glyph has returned. */
static inline bool lus_live_finish_outer(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0xcd,0xd1,0x7d,0x45,0x5c,0xd1,0x7d,0x45,
  0x27,0x46,0x6a,0x43,0xdb,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[6]!=0x6c || b->mpr[7]!=0 || !lus_eq(b,0x4036,0x50) ||
    !lus_eq(b,0xd1ce,0x20) || !lus_eq(b,0xd1cf,0x60) ||
    !lus_eq(b,0xd1d0,0x5e)) return false;
 for(unsigned i=0;i<sizeof outer;i++)
  if(!lus_eq(b,(uint16_t)(0x2100u|(uint8_t)(0xe4u+i)),outer[i])) return false;
 return true;
}

/* The second selected glyph returns to the same epilogue with a
 * different enclosing frame. The first call's consumed return may be
 * overwritten by interrupts, so validate the still-live words only. */
static inline bool lus_second_finish_outer(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x7d,0x45,0x5c,0xd1,0x7d,0x45,0x27,0x46,
  0x6a,0x43,0xdb,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,
  0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[6]!=0x6c || b->mpr[7]!=0 || !lus_eq(b,0x4036,0x50) ||
    !lus_eq(b,0xd1ce,0x20) || !lus_eq(b,0xd1cf,0x60) ||
    !lus_eq(b,0xd1d0,0x5e)) return false;
 for(unsigned i=0;i<sizeof outer;i++)
  if(!lus_eq(b,(uint16_t)(0x21e4u+i),outer[i])) return false;
 return true;
}
static inline bool lus_second_finish_owns(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 if(!c || !lus_second_finish_outer(b)) return false;
 switch(c->pc) {
 case 0x5e7b: return c->sp==0xddu;
 case 0x5e7c: case 0x5e7e: return c->sp==0xdeu;
 case 0x5e7f: case 0x5e82: case 0x5e84: case 0x5e8b: return c->sp==0xdfu;
 case 0x5e8c: case 0x5e8e: return c->sp==0xe0u;
 case 0x5e8f: case 0x5e91: case 0x5e92: return c->sp==0xe1u;
 default: {
  unsigned off=(uint16_t)(c->pc-0x59a5u);
  return off<=19u && c->sp==(off<=13u?0xe1u:off<=16u?0xe2u:0xe3u);
 }
 }
}
static inline bool lus_display_live_finish_outer(TheronV1SceneColdMappedBus *b)
{
 return lus_live_finish_outer(b) || lus_second_finish_outer(b);
}

/* Restore the saved video bytes, then clock the wrapper's transfer.
 * The saved mapper and outer caller remain live until the following PLA. */
static inline bool lus_render_finish_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0x68,0x85,0x9f,0x68,0x8d,0x73,0x28,
  0xa2,0x05,0x73,0x09,0x2f,0x8e,0x20,0x18,0x00,0x68,0x53,0x10,
  0x68,0x53,0x20,0x8a,0x4c,0xa5,0x59};
 if(!c || (c->p&0x28u) || !b || !b->bound) return false;
 if(lus_display_live_finish_outer(b)) {
  if(b->mpr[5]!=(c->pc>=0x5e91u?0x70u:0x71u)) return false;
 } else if(c->pc<=0x5e8bu) {
  if(!lus_copy_outer(b)) return false;
 } else {
  /* Popped stack slots are free for IRQ entry. Retain only the live
   * outer frame and mapped source after each mapper restoration. */
  static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
   0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  if(b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
     b->mpr[3]!=0x6f || b->mpr[5]!=(c->pc>=0x5e91u?0x70u:0x71u) ||
     b->mpr[6]!=0x6a || b->mpr[7]!=0 || !lus_eq(b,0x4036,0x50) ||
     (!lus_eq(b,0x2001,0xb5) && !lus_eq(b,0x2001,0xbc)) || !lus_eq(b,0x2002,0xda) ||
     !lus_eq(b,0x2003,0x63) || !lus_eq(b,0x2004,0x5e)) return false;
  for(unsigned i=0;i<sizeof outer;i++)
   if(!lus_eq(b,(uint16_t)(0x21efu+i),outer[i])) return false;
 }
 for(unsigned i=0;i<sizeof code;i++)
  if(!lus_eq(b,(uint16_t)(0x5e7bu+i),code[i])) return false;
 return true;
}
static inline bool lus_render_finish_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !lus_render_finish_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 bool live=lus_display_live_finish_outer(b);
 switch(c.pc) {
 case 0x5e7b:
  if(c.sp!=(live?0xddu:0xe8u) || !lus_pop(b,&c,&c.a)) return false;
  lus_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x5e7c:
  if(c.sp!=(live?0xdeu:0xe9u) || !lus_w(b,0x209f,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x5e7e:
  if(c.sp!=(live?0xdeu:0xe9u) || !lus_pop(b,&c,&c.a)) return false;
  lus_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x5e7f:
  if(c.sp!=(live?0xdfu:0xeau) || !lus_w(b,0x2873,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0x5e82:
  if(c.sp!=(live?0xdfu:0xeau)) return false;
  c.x=5; lus_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0x5e8b: case 0x5e8e:
  if(c.sp!=(live?(c.pc==0x5e8bu?0xdfu:0xe0u):(c.pc==0x5e8bu?0xeau:0xebu)) || !lus_pop(b,&c,&c.a)) return false;
  lus_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x5e8c: case 0x5e8f:
  if(c.sp!=(live?(c.pc==0x5e8cu?0xe0u:0xe1u):(c.pc==0x5e8cu?0xebu:0xecu)) ||
     !theron_v1_scene_cold_bus_set_mpr(b,c.pc==0x5e8cu?4u:5u,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0x5e91:
  if(c.sp!=(live?0xe1u:0xecu)) return false;
  c.a=c.x; lus_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x5e92:
  if(c.sp!=(live?0xe1u:0xecu)) return false;
  c.pc=0x59a5u; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool lus_render_finish_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || c->pc!=0x5e84u || c->sp!=(lus_display_live_finish_outer(b)?0xdfu:0xeau) ||
    (ratio!=3u && ratio!=12u) || !lus_render_finish_frame(b,c)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f09,.dst=0x208e,.mode=3,
  .len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}

/* After restoring MPR4/5 the inline dispatcher advances the caller's
 * descriptor by X and restores the original pointer from the stack. */
static inline bool lus_post_map_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,
  0x02,0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20};
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
   0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 bool live=lus_display_live_finish_outer(b);
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    (!live && (b->mpr[3]!=0x6f || b->mpr[6]!=0x6a)) ||
    b->mpr[5]!=0x70 || b->mpr[7]!=0 || !lus_eq(b,0x4036,0x50)) return false;
 if(!live) {
  for(unsigned i=0;i<sizeof outer;i++)
   if(!lus_eq(b,(uint16_t)(0x21efu+i),outer[i])) return false;
 }
 for(unsigned i=0;i<sizeof code;i++)
  if(!lus_eq(b,(uint16_t)(0x59a5u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 unsigned off=(uint16_t)(c.pc-0x59a5u);
 uint8_t sp=live?(off<=13?0xe1u:off<=16?0xe2u:0xe3u):
                 (off<=13?0xecu:off<=16?0xedu:0xeeu);
 if(c.sp!=sp) return false;
 switch(off) {
 case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 1: {
  if(!lus_r(b,0x2001,&v)) return false;
  uint8_t old=c.a; unsigned sum=old+v+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
  lus_nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 3: case 11: case 14: case 17:
  if(!lus_w(b,off==3?0x2003:off==11?0x2004:off==14?0x2001:0x2002,c.a))
   return false;
  c.pc+=2; n=4; break;
 case 5: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2u:4u; break;
 case 7:
  if(!lus_r(b,0x2002,&v)) return false;
  ++v; if(!lus_w(b,0x2002,v)) return false;
  lus_nz(&c,v); c.pc+=2; n=6; break;
 case 9:
  if(!lus_r(b,0x2002,&c.a)) return false;
  lus_nz(&c,c.a); c.pc+=2; n=4; break;
 case 13: case 16:
  if(!lus_pop(b,&c,&c.a)) return false;
  lus_nz(&c,c.a); ++c.pc; n=4; break;
 case 19:
  if(!lus_r(b,0x2003,&lo) || !lus_r(b,0x2004,&hi)) return false;
  c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool lus_display_post_map_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,
  0x02,0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20};
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
   0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[5]!=0x70 || b->mpr[6]!=0x6c ||
    b->mpr[7]!=0 || !lus_eq(b,0x4036,0x50)) return false;
 static const uint8_t display_outer[]={0xcd,0xd1,0x7d,0x45,0x5c,0xd1,0x7d,0x45,
  0x27,0x46,0x6a,0x43,0xdb,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 (void)outer;
 if(!lus_second_finish_outer(b)) {
  for(unsigned i=0;i<sizeof display_outer;i++)
   if(!lus_eq(b,(uint16_t)(0x21e2u+i),display_outer[i])) return false;
 }
 for(unsigned i=0;i<sizeof code;i++)
  if(!lus_eq(b,(uint16_t)(0x59a5u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 unsigned off=(uint16_t)(c.pc-0x59a5u);
 uint8_t sp=off<=13?0xdfu:off<=16?0xe0u:0xe1u;
 if(c.sp!=sp) return false;
 switch(off) {
 case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 1: {
  if(!lus_r(b,0x2001,&v)) return false;
  uint8_t old=c.a; unsigned sum=old+v+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
  lus_nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 3: case 11: case 14: case 17:
  if(!lus_w(b,off==3?0x2003:off==11?0x2004:off==14?0x2001:0x2002,c.a))
   return false;
  c.pc+=2; n=4; break;
 case 5: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2u:4u; break;
 case 7:
  if(!lus_r(b,0x2002,&v)) return false;
  ++v; if(!lus_w(b,0x2002,v)) return false;
  lus_nz(&c,v); c.pc+=2; n=6; break;
 case 9:
  if(!lus_r(b,0x2002,&c.a)) return false;
  lus_nz(&c,c.a); c.pc+=2; n=4; break;
 case 13: case 16:
  if(!lus_pop(b,&c,&c.a)) return false;
  lus_nz(&c,c.a); ++c.pc; n=4; break;
 case 19:
  if(!lus_r(b,0x2003,&lo) || !lus_r(b,0x2004,&hi)) return false;
  c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The restored inline dispatcher resumes at $D1D5 in the first
 * display wrapper. The counter at $D1EB is writable and is not part
 * of the instruction fingerprint. */
static inline bool lus_live_caller_code(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t code[]={0xad,0xeb,0xd1,0x18,0x69,0x18,0x8d,0xeb,0xd1,
  0x73,0xba,0x20,0x8a,0x20,0x02,0x00,0x20,0xea,0xd0,0x20,0x60,0x5e};
 if(!lus_display_live_finish_outer(b) || b->mpr[5]!=0x70u) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lus_eq(b,(uint16_t)(0xd1d5u+i),code[i])) return false;
 return true;
}
static inline bool lus_live_caller_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xe3u ||
    !lus_live_caller_code(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t old;
 switch(c.pc) {
 case 0xd1d5:
  if(!lus_r(b,0xd1eb,&c.a)) return false;
  lus_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xd1d8: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xd1d9: {
  old=c.a; unsigned sum=(unsigned)old+0x18u+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
      ((~(old^0x18u)&(old^c.a)&0x80u)?0x40u:0u));
  lus_nz(&c,c.a); c.pc+=2; n=2; break;
 }
 case 0xd1db:
  if(!lus_w(b,0xd1eb,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0xd1e5:
  if(!lus_push(b,&c,0xd1) || !lus_push(b,&c,0xe7)) return false;
  c.pc=0xd0ea; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool lus_live_caller_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->pc!=0xd1deu ||
    c->sp!=0xe3u || (ratio!=3u && ratio!=12u) || !lus_live_caller_code(b))
  return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20ba,.dst=0x208a,.mode=3,
  .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
#endif
