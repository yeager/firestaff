#ifndef THERON_V1_STARTUP_LOW_US_WAIT_NESTED_H
#define THERON_V1_STARTUP_LOW_US_WAIT_NESTED_H
#include "theron_v1_startup_low_us_wait_inline.h"

/* $C1DF invokes the same inline trampoline as the bitmap caller.
 * Its two return words are $C1E1 and $4910. */
static inline bool lub_wait_nested_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t outer[]={0x27,0x46,0x6a,0x97,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !lub_eq(b,0xc1df,0x20) || !lub_word(b,0xc1e0,0x5983) ||
    !lub_eq(b,0xc1e2,0x20) || !lub_word(b,0xc1e3,0xc39e))
  return false;
 if(!lub_wait_outer_frame(b,outer,sizeof outer)) return false;
 TheronV1ColdCpu c=*cpu;
 if(c.sp!=0xe6) return false;
 uint16_t ret,target;
 if(c.pc==0xc1df && lub_word(b,0x21e7,0x4910) && lub_word(b,0x2003,0x490a))
  { ret=0xc1e1; target=0x5983; }
 else if(c.pc==0xc1e2 && lub_word(b,0x2003,0xc1e2) && lub_word(b,0x2001,0x4910))
  { ret=0xc1e4; target=0xc39e; }
 else return false;
 if(!lub_wait_scan_push(b,&c,(uint8_t)(ret>>8)) ||
    !lub_wait_scan_push(b,&c,(uint8_t)ret)) return false;
 c.pc=target; *cpu=c; *cycles=7; return true;
}
static inline bool lub_wait_nested_helper(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 static const uint8_t outer[]={0x27,0x46,0x6a,0x97,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 if(!b || !b->bound || !cpu || !cycles || !lub_wait_bitmap_helper_owns(cpu->pc) ||
    (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !lub_eq(b,0x4036,0x50)) return false;
 unsigned off=cpu->pc-0x5983u;
 uint8_t sp=off==0 ? 0xe4 : off==1 ? 0xe5 : off<=14 ? 0xe6 :
    off<=17 ? 0xe7 : off<=20 ? 0xe8 : off==21 ? 0xe7 : 0xe6;
 if(cpu->sp!=sp || (off<=14 && !lub_word(b,0x21e5,0xc1e1)) ||
    (off<=20 && !lub_word(b,0x21e7,0x4910)) ||
    (off>=10 && (!lub_eq(b,0x2003,0xe2) || !lub_eq(b,0x2004,0xc1))) ||
    (off>=22 && (!lub_eq(b,0x2001,0x10) || !lub_eq(b,0x2002,0x49))))
  return false;
 if(!lub_wait_outer_frame(b,outer,sizeof outer)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0x5983u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
 switch(off) {
 case 0: if(!lusdt_pop(b,&c,&c.x)) return false; lub_nz(&c,c.x); ++c.pc; n=4; break;
 case 1: if(!lusdt_pop(b,&c,&c.y)) return false; lub_nz(&c,c.y); ++c.pc; n=4; break;
 case 2: ++c.x; lub_nz(&c,c.x); ++c.pc; n=2; break;
 case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2:4; break;
 case 5: ++c.y; lub_nz(&c,c.y); ++c.pc; n=2; break;
 case 6: if(!lub_w(b,0x2003,c.x)) return false; c.pc+=2; n=4; break;
 case 8: if(!lub_w(b,0x2004,c.y)) return false; c.pc+=2; n=4; break;
 case 10: if(!lub_r(b,0x2001,&c.x)) return false; lub_nz(&c,c.x); c.pc+=2; n=4; break;
 case 12: if(!lub_r(b,0x2002,&c.y)) return false; lub_nz(&c,c.y); c.pc+=2; n=4; break;
 case 14: case 17: if(!lusdt_pop(b,&c,&c.a)) return false;
  lub_nz(&c,c.a); ++c.pc; n=4; break;
 case 15: if(!lub_w(b,0x2001,c.a)) return false; c.pc+=2; n=4; break;
 case 18: if(!lub_w(b,0x2002,c.a)) return false; c.pc+=2; n=4; break;
 case 20: if(!lusdt_push(b,&c,c.y)) return false; ++c.pc; n=3; break;
 case 21: if(!lusdt_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
 case 22: c.y=1; lub_nz(&c,c.y); c.pc+=2; n=2; break;
 case 24: case 28:
  if(!lub_r(b,0x2001,&lo) || !lub_r(b,0x2002,&hi) ||
     !lub_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=7; break;
 case 26: c.x=c.a; lub_nz(&c,c.x); ++c.pc; n=2; break;
 case 27: ++c.y; lub_nz(&c,c.y); ++c.pc; n=2; break;
 case 30: c.y=c.a; lub_nz(&c,c.y); ++c.pc; n=2; break;
 case 31: if(!lub_r(b,0x2003,&lo) || !lub_r(b,0x2004,&hi) ||
     (lo|((unsigned)hi<<8))!=0xc1e2) return false;
  c.pc=0xc1e2; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The inline helper reaches the RAM-resident TAI, with the original
 * $4910 and $C1E4 words still live. The source operand is writable. */
static inline bool lub_wait_clip_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 return lub_wait_zero_frame(b,c) && c->sp==0xe4u &&
  lub_word(b,0x21e5,0xc1e4) &&
  lub_word(b,0x2001,0x4910) && lub_word(b,0x2003,0xc1e2) &&
  lub_eq(b,0xc39e,0xf3) && lub_word(b,0xc3a1,0x2062) &&
  lub_word(b,0xc3a3,0x0020) && lub_eq(b,0xc3a5,0x20) &&
  lub_word(b,0xc3a6,0xc200);
}
static inline bool lub_wait_clip_tai(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 uint8_t lo,hi;
 if(!t || t->active || (ratio!=3 && ratio!=12) || !c || c->pc!=0xc39e ||
    !lub_wait_clip_frame(b,c) || !lub_r(b,0xc39f,&lo) || !lub_r(b,0xc3a0,&hi))
  return false;
 *t=(TheronV1NativeLoadedTia){.src=(uint16_t)(lo|((unsigned)hi<<8)),
  .dst=0x2062,.mode=1,.len=32,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool lub_wait_clip_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !cpu || cpu->pc!=0xc3a5 || !lub_wait_clip_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu;
 if(!lub_wait_scan_push(b,&c,0xc3) || !lub_wait_scan_push(b,&c,0xa7)) return false;
 c.pc=0xc200; *cpu=c; *cycles=7; return true;
}
/* $C200 retains the $C3A7 and $C1E4 return words. The saved
 * $01/$02 at $E7/$E8 are data and may have any value. */
static inline bool lub_wait_clip_descriptor_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !c) return false;
 /* $44ED maps $2000 + $209F into MPR3. The sum wraps
  * on real descriptors and need not remain in the CD RAM range. */
 TheronV1SceneColdMappedBus view=*b;
 if(b->mpr[3]<0x68u || b->mpr[3]>0x87u) {
  uint8_t base,index;
  bool mapped=(c->pc>=0x44f4u && c->pc<=0x4500u) ||
      (c->pc>=0xc243u && c->pc<=0xc2beu);
  if(!mapped || !lub_r(b,0x2000,&base) || !lub_r(b,0x209f,&index) ||
     b->mpr[3]!=(uint8_t)(base+index)) return false;
  view.mpr[3]=0x68u;
 }
 return lub_wait_zero_frame(&view,c) && lub_word(b,0x21e3,0xc3a7) &&
  lub_word(b,0x21e5,0xc1e4) && lub_word(b,0x2001,0x4910) &&
  lub_word(b,0x2003,0xc1e2) && lub_eq(b,0xc3a5,0x20) &&
  lub_word(b,0xc3a6,0xc200);
}
/* The descriptor consumed its own return. The $C1E4 bitmap return
 * remains at $E5, with the saved zero-page pointer below it. */
static inline bool lub_wait_clip_bounds_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !c) return false;
 uint8_t base,index;
 if(!lub_r(b,0x2000,&base) || !lub_r(b,0x209f,&index) ||
    b->mpr[3]!=(uint8_t)(base+index) ||
    b->mpr[4]!=(uint8_t)(base+index+1u)) return false;
 TheronV1SceneColdMappedBus view=*b;
 view.mpr[3]=0x68u;
 if(!lub_wait_zero_frame(&view,c) || !lub_word(b,0x21e5,0xc1e4) ||
    !lub_word(b,0x2001,0x4910) || !lub_word(b,0x2003,0xc1e2))
  return false;
 if(c->pc>=0xc2bfu && c->pc<=0xc2d1u)
  return c->sp==0xe2u && lub_word(b,0x21e3,0xc3d0);
 return c->pc>=0xc3a8u && c->pc<=0xc3f6u && c->sp==0xe4u;
}
/* After the bounds RTS the $C1E4 return has been consumed. The
 * saved pointer at $E7/$E8 and the outer $EA frame remain live. */
static inline bool lub_wait_clip_caller_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!b || !c) return false;
 uint8_t base,index;
 if(!lub_r(b,0x2000,&base) || !lub_r(b,0x209f,&index) ||
    b->mpr[3]!=(uint8_t)(base+index) || b->mpr[4]!=(uint8_t)(base+index+1u))
  return false;
 TheronV1SceneColdMappedBus view=*b;
 view.mpr[3]=0x68u;
 /* A completed row may leave MPR5 remapped until the saved byte is
  * popped and restored by C1F4/C1F5. */
 if ((c->pc==0xc1f4u || c->pc==0xc1f5u) &&
     lub_eq(b,0x21e6u,0x70u)) view.mpr[5]=0x70u;
 if(!lub_wait_zero_frame(&view,c)) return false;
 static const uint8_t code[]={0xf0,0x10,0x73,0x90,0x20,0x97,0x28,0x04,0x00,
  0x43,0x20,0x48,0x20,0x15,0xc5,0x68,0x53,0x20,0x20,0x19,0x59,
  0xad,0x2b,0x27,0x4c,0xa5,0x59};
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0xc1e5u+i),code[i])) return false;
 uint16_t pc=c->pc;
 if(pc==0xc1f1u) return c->sp==0xe5u && lub_eq(b,0x21e6,b->mpr[5]);
 if(pc==0xc1f4u) return c->sp==0xe5u && lub_eq(b,0x21e6,0x70u);
 if(pc==0xc1f5u) return c->sp==0xe6u && c->a==0x70u && lub_eq(b,0x21e6,0x70u);
 if(pc==0xc1e5u || pc==0xc1e7u || pc==0xc1eeu || pc==0xc1f0u ||
    pc==0xc1f7u || pc==0xc1fau || pc==0xc1fdu)
  return c->sp==0xe6u;
 if(pc==0x4917u || pc==0x4918u)
  return c->sp==(pc==0x4917u?0xe8u:0xe9u) && lub_word(b,0x21ea,0x4627) &&
    lub_eq(b,0x4917,0xfa) && lub_eq(b,0x4918,0x60);
 if(pc>=0x5919u && pc<=0x5927u)
  return c->sp==0xe4u && lub_word(b,0x21e5,0xc1f9);
 if(pc>=0x59a5u && pc<=0x59b8u) {
  uint8_t sp=pc<=0x59b2u?0xe6u:pc<=0x59b5u?0xe7u:0xe8u;
  return c->sp==sp && (pc>0x59b2u || lub_word(b,0x2001,0x4910));
 }
 return false;
}
static inline bool lub_wait_clip_caller_tii(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) || !c || c->pc!=0xc1e7u ||
    !lub_wait_clip_caller_frame(b,c)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2090,.dst=0x2897,.mode=3,
  .len=4,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool lub_wait_clip_pop(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return lub_r(b,(uint16_t)(0x2100u|c->sp),v); }
static inline bool lub_wait_clip_caller_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !lub_wait_clip_caller_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 static const uint8_t helper[]={0x9c,0x27,0x27,0x9c,0x20,0x27,0x9c,0x21,
  0x27,0xa9,0xff,0x8d,0x1b,0x27,0x60};
 switch(c.pc) {
 case 0xc1e5: c.pc+=(c.p&2u)?0x12u:2u; n=(c.p&2u)?4:2; break;
 case 0xc1ee: c.a=b->mpr[5]; ++c.pc; ++c.pc; n=4; break;
 case 0xc1f0: if(!lub_wait_scan_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 0xc1f1:
  if(!lub_wait_scan_push(b,&c,0xc1) || !lub_wait_scan_push(b,&c,0xf3)) return false;
  c.pc=0xc515; n=7; break;
 case 0xc1f4: if(!lub_wait_clip_pop(b,&c,&c.a)) return false;
  lub_nz(&c,c.a); ++c.pc; n=4; break;
 case 0xc1f5: if(!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0xc1f7:
  if(!lub_wait_scan_push(b,&c,0xc1) || !lub_wait_scan_push(b,&c,0xf9)) return false;
  c.pc=0x5919; n=7; break;
 case 0x5919: case 0x591c: case 0x591f: case 0x5924: {
  for(unsigned i=0;i<sizeof helper;i++)
   if(!lub_eq(b,(uint16_t)(0x5919u+i),helper[i])) return false;
  uint16_t dest=c.pc==0x5919u?0x2727u:c.pc==0x591cu?0x2720u:
      c.pc==0x591fu?0x2721u:0x271bu;
  if(!lub_w(b,dest,c.pc==0x5924u?c.a:0)) return false;
  c.pc+=3; n=5; break;
 }
 case 0x5922: c.a=0xff; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x5927:
  if(!lub_wait_clip_pop(b,&c,&lo) || !lub_wait_clip_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 case 0xc1fa: if(!lub_r(b,0x272b,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xc1fd: c.pc=0x59a5; n=4; break;
 case 0x59a5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x59a6: if(!lub_r(b,0x2001,&v)) return false;
  lub_wait_scan_add(&c,v); c.pc+=2; n=4; break;
 case 0x59a8: if(!lub_w(b,0x2003,c.a)) return false; c.pc+=2; n=4; break;
 case 0x59aa: c.pc=(c.p&1u)?0x59acu:0x59aeu; n=(c.p&1u)?2:4; break;
 case 0x59ac: if(!lub_r(b,0x2002,&v)) return false;
  ++v; if(!lub_w(b,0x2002,v)) return false; lub_nz(&c,v); c.pc+=2; n=6; break;
 case 0x59ae: if(!lub_r(b,0x2002,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0x59b0: if(!lub_w(b,0x2004,c.a)) return false; c.pc+=2; n=4; break;
 case 0x59b2: case 0x59b5: if(!lub_wait_clip_pop(b,&c,&c.a)) return false;
  lub_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x59b3: case 0x59b6:
  if(!lub_w(b,c.pc==0x59b3u?0x2001u:0x2002u,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x4917: if(!lub_wait_clip_pop(b,&c,&c.x)) return false;
  lub_nz(&c,c.x); ++c.pc; n=4; break;
 case 0x4918: if(!lub_wait_clip_pop(b,&c,&lo) || !lub_wait_clip_pop(b,&c,&hi) ||
  (lo|((unsigned)hi<<8))!=0x4627u) return false;
  c.pc=0x4628; n=7; break;
 case 0x59b8: if(!lub_r(b,0x2003,&lo) || !lub_r(b,0x2004,&hi)) return false;
  c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* $4918 returns to the far wrapper, which restores $6A and resumes
 * the $DB93 caller. The mapper may contain a wrapped bank number. */
static inline bool lub_wait_clip_post_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t code[]={
  0x20,0xe3,0x45,0xb6,0x08,0xa5,0xb9,0x29,0x08,0xf0,0x28,
  0xa5,0xba,0xf0,0x24,0xad,0x05,0x2e,0xf0,0x05,0x20,0x50,0xc6,
  0x80,0x14,0xad,0x03,0x2e,0xf0,0x0c,0xad,0xf8,0x2d,0xf0,0x05,
  0x20,0xe3,0x45,0xf2,0x91,0x80,0x03,0x20,0x61,0xc6,
  0xa5,0xb9,0x09,0x40,0x85,0xb9};
 uint8_t base,index;
 if(!b || !b->bound || !c || (c->p&0x28u) || c->sp!=0xeeu ||
    c->pc<0xdb98u || c->pc>0xdbc4u ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
    !lub_r(b,0x2000,&base) || !lub_r(b,0x209f,&index) ||
    b->mpr[3]!=(uint8_t)(base+index) || b->mpr[4]!=(uint8_t)(base+index+1u) ||
    !lub_eq(b,0x4036,0x50)) return false;
 switch(c->pc) {
 case 0xdb98: case 0xdb9a: case 0xdb9c: case 0xdb9e: case 0xdba0:
 case 0xdba2: case 0xdba5: case 0xdba7: case 0xdbaa: case 0xdbac:
 case 0xdbaf: case 0xdbb1: case 0xdbb4: case 0xdbb6: case 0xdbbb:
 case 0xdbbd: case 0xdbc0: case 0xdbc2: case 0xdbc4: break;
 default: return false;
 }
 for(unsigned i=0;i<sizeof outer;i++) if(!lub_eq(b,(uint16_t)(0x21efu+i),outer[i])) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!lub_eq(b,(uint16_t)(0xdb93u+i),code[i])) return false;
 return true;
}
static inline bool lub_wait_clip_post_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !lub_wait_clip_post_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xdb98: case 0xdb9e: case 0xdba2: case 0xdbac: case 0xdbb1: case 0xdbc0: {
  uint16_t addr=c.pc==0xdb98?0x20b9:c.pc==0xdb9e?0x20ba:
   c.pc==0xdba2?0x2e05:c.pc==0xdbac?0x2e03:c.pc==0xdbb1?0x2df8:0x20b9;
  if(!lub_r(b,addr,&c.a)) return false;
  lub_nz(&c,c.a); n=(addr>=0x2d00)?5:4; c.pc+=n==5?3:2; break;
 }
 case 0xdb9a: c.a&=8u; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdb9c: case 0xdba0: case 0xdba5: case 0xdbaf: case 0xdbb4: {
  uint16_t dest=c.pc==0xdb9c || c.pc==0xdba0?0xdbc6:
   c.pc==0xdba5?0xdbac:c.pc==0xdbaf?0xdbbd:0xdbbb;
  c.pc=(c.p&2u)?dest:(uint16_t)(c.pc+2u); n=(c.p&2u)?4:2; break;
 }
 case 0xdba7: case 0xdbbd: {
  uint16_t raw=(uint16_t)(c.pc+2u);
  if(!lub_w(b,0x21ee,(uint8_t)(raw>>8)) || !lub_w(b,0x21ed,(uint8_t)raw)) return false;
  c.sp=0xec; c.pc=c.pc==0xdba7?0xc650:0xc661; n=7; break;
 }
 case 0xdbaa: case 0xdbbb: c.pc=0xdbc0; n=4; break;
 case 0xdbc2: c.a|=0x40u; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdbc4: if(!lub_w(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 /* $DBB6 is an inline far call, owned by a separate gateway. */
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* $C650/$C661 are reached by the selected $DBA7/$DBBD calls.
 * The saved caller word sits above the unchanged $457D frame. */
static inline bool lub_wait_clip_sub_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0x20,0x2c,0xc1,0xa6,0xdb,0xca,0x20,0xe3,0x45,0x23,0x0b,0xa9,0x01,
  0x8d,0xfb,0x2e,0x60,0xad,0xfa,0x2d,0xf0,0x14,0xa9,0x05,0x8d,0x0a,
  0x2e,0x20,0xe3,0x45,0xb2,0x0a,0x20,0xbf,0xca,0x62,0x20,0xe3,0x45,
  0x5e,0x72,0x60,0xa6,0xdb,0xca,0x20,0x62,0x5b};
 if(!b || !cpu || !cycles || cpu->sp!=0xecu) return false;
 bool first=lub_word(b,0x21ed,0xdba9);
 if(!first && !lub_word(b,0x21ed,0xdbbf)) return false;
 /* Reuse the outer-frame and mapped-bank checks at the caller's depth. */
 TheronV1ColdCpu outer=*cpu; outer.pc=0xdb98; outer.sp=0xee;
 if(!lub_wait_clip_post_frame(b,&outer)) return false;
 if(!lub_eq(b,first?0xdba7:0xdbbd,0x20) ||
    !lub_word(b,first?0xdba8:0xdbbe,first?0xc650:0xc661)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0xc650u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xc650:
  if(!first || !lub_w(b,0x21ec,0xc6) || !lub_w(b,0x21eb,0x52)) return false;
  c.sp=0xea; c.pc=0xc12c; n=7; break;
 case 0xc661:
  if(first || !lub_r(b,0x2dfa,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xc664:
  if(first) return false;
  c.pc=(c.p&2u)?0xc67au:0xc666u; n=(c.p&2u)?4:2; break;
 case 0xc666:
  if(first) return false;
  c.a=5; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xc668:
  if(first || !lub_w(b,0x2e0a,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0xc67a:
  if(first || !lub_r(b,0x20db,&c.x)) return false;
  lub_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xc67c:
  if(first) return false;
  --c.x; lub_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xc67d:
  if(first || !lub_w(b,0x21ec,0xc6) || !lub_w(b,0x21eb,0x7f)) return false;
  c.sp=0xea; c.pc=0x5b62; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The selected $C67D call resumes the clip decoder at $C680.
 * Its caller retains the $DBBF return and the outer $457D frame. */
static inline bool lub_wait_clip_sub_return(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa9,0x00,0x8d,0x0a,0x2e,0x20,0x11,0x51,
  0x85,0x8a,0xa5,0x8a,0xc9,0x09,0xd0,0x08,
  0xa9,0x04,0x8d,0x0a,0x2e,0x4c,0xac,0xc6,
  0xc9,0x07,0xd0,0x08,0xa9,0x02,0x8d,0x0a,0x2e,0x4c,0xac,0xc6,
  0xa9,0xff,0x85,0x36,0xa9,0xff,0x85,0x37,
  0xa5,0x36,0xc9,0xff,0xd0,0x11,0xa5,0x37,0xc9,0xff,0xd0,0x0b,
  0x20,0xbf,0xca,0xee,0x26,0x29,0x20,0x50,0xc6,0x80,0x05,
  0xa9,0x00,0x20,0x80,0xc3,0x60};
 static const uint8_t leaf[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
 if(!b || !cpu || !cycles || (cpu->p&0x28u) ||
    !lub_word(b,0x21ed,0xdbbfu) || !lub_eq(b,0xc67d,0x20) ||
    !lub_word(b,0xc67e,0x5b62)) return false;
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 if(b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x6a || b->mpr[7]!=0) return false;
 for(unsigned i=0;i<sizeof outer;i++)
  if(!lub_eq(b,(uint16_t)(0x21efu+i),outer[i])) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0xc680u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi,v;
 if(c.pc==0xc6b8u || c.pc==0xcabfu) {
  static const uint8_t callcode[]={0x20,0xe3,0x45,0x65,0xb7,0x20,0xe3,0x45,
   0x2f,0x72,0xee,0x26,0x29,0x20,0x2c,0x45,0x60};
  for(unsigned i=0;i<sizeof callcode;i++)
   if(!lub_eq(b,(uint16_t)(0xcabfu+i),callcode[i])) return false;
  if(c.pc==0xc6b8u) {
   if(c.sp!=0xecu || !lub_eq(b,0xc6b8,0x20) || !lub_word(b,0xc6b9,0xcabf))
    return false;
  } else if(c.sp!=0xeau || !lub_word(b,0x21eb,0xc6bau)) return false;
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!lub_wait_scan_push(b,&c,(uint8_t)(ret>>8)) ||
     !lub_wait_scan_push(b,&c,(uint8_t)ret)) return false;
  c.pc=c.pc==0xc6b8u?0xcabfu:0x45e3u; n=7;
 } else if(c.pc>=0x5111u && c.pc<=0x5117u) {
  if(c.sp!=0xeau || !lub_word(b,0x21eb,0xc687u)) return false;
  for(unsigned i=0;i<sizeof leaf;i++)
   if(!lub_eq(b,(uint16_t)(0x5111u+i),leaf[i])) return false;
  switch(c.pc) {
  case 0x5111: if(!lub_r(b,0x2037,&c.a)) return false;
   lub_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0x5113: c.a&=0x3c; lub_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x5115: case 0x5116: c.p=(uint8_t)((c.p&~1u)|(c.a&1u));
   c.a>>=1; lub_nz(&c,c.a); ++c.pc; n=2; break;
  case 0x5117: if(!lub_wait_clip_pop(b,&c,&lo) || !lub_wait_clip_pop(b,&c,&hi) ||
    (lo|((unsigned)hi<<8))!=0xc687u) return false;
   c.pc=0xc688; n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=0xecu) return false;
  switch(c.pc) {
  case 0xc680: c.a=0; lub_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xc682: if(!lub_w(b,0x2e0a,c.a)) return false; c.pc+=3; n=5; break;
  case 0xc685:
   if(!lub_wait_scan_push(b,&c,0xc6) || !lub_wait_scan_push(b,&c,0x87)) return false;
   c.pc=0x5111; n=7; break;
  case 0xc688: if(!lub_w(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
  case 0xc68a: if(!lub_r(b,0x208a,&c.a)) return false;
   lub_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xc68c: v=(uint8_t)(c.a-9u); c.p=(uint8_t)((c.p&~1u)|(c.a>=9u));
   lub_nz(&c,v); c.pc+=2; n=2; break;
  case 0xc68e: c.pc=(c.p&2u)?0xc690u:0xc698u; n=(c.p&2u)?2:4; break;
  case 0xc690: case 0xc69c: c.a=c.pc==0xc690u?4:2;
   lub_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xc692: case 0xc69e: if(!lub_w(b,0x2e0a,c.a)) return false;
   c.pc+=3; n=5; break;
  case 0xc695: case 0xc6a1: c.pc=0xc6acu; n=4; break;
  case 0xc698: case 0xc6ae: case 0xc6b4: {
   uint8_t rhs=c.pc==0xc698u?7:0xff;
   c.p=(uint8_t)((c.p&~1u)|(c.a>=rhs)); lub_nz(&c,(uint8_t)(c.a-rhs));
   c.pc+=2; n=2; break;
  }
  case 0xc69a: case 0xc6b0: case 0xc6b6: {
   bool take=!(c.p&2u); uint16_t pc=c.pc;
   c.pc=take?(pc==0xc69au?0xc6a4u:0xc6c3u):(uint16_t)(pc+2u);
   n=take?4:2; break;
  }
  case 0xc6a4: case 0xc6a8: c.a=0xff; lub_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xc6a6: case 0xc6aa: if(!lub_w(b,c.pc==0xc6a6u?0x2036:0x2037,c.a))
   return false;
   c.pc+=2; n=4; break;
  case 0xc6ac: case 0xc6b2: if(!lub_r(b,c.pc==0xc6acu?0x2036:0x2037,&c.a))
   return false;
   lub_nz(&c,c.a); c.pc+=2; n=4; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

/* The selected $DB93 call returns to the $DBC6 exit with the same
 * $457D frame and the descriptor-selected MPR3/MPR4 pair. */
static inline bool lub_wait_clip_exit_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *cpu)
{
 if(!cpu || cpu->sp!=0xeeu || cpu->pc<0xdbc6u || cpu->pc>0xdbe7u)
  return false;
 TheronV1ColdCpu outer=*cpu; outer.pc=0xdb98u;
 return lub_wait_clip_post_frame(b,&outer);
}
static inline bool lub_wait_clip_exit_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0xa5,0xb9,0x29,0x80,0xf0,0x16,0xa9,0x01,0xa6,0xbb,0x20,0xaf,0xd6,
  0x20,0xe3,0x45,0x85,0x6c,0xa5,0xba,0xf0,0x06,0xa5,0xb9,0x09,0x40,
  0x85,0xb9,0xa6,0xbb,0x9e,0x70,0x29,0x60};
 if(!cycles || !lub_wait_clip_exit_frame(b,cpu)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0xdbc6u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 switch(c.pc) {
 case 0xdbc6: case 0xdbd8: case 0xdbdc:
  if(!lub_r(b,c.pc==0xdbd8u?0x20bau:0x20b9u,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xdbc8: c.a&=0x80u; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdbca: case 0xdbda:
  c.pc=(c.p&2u)?(c.pc==0xdbca?0xdbe2u:0xdbe2u):(uint16_t)(c.pc+2u);
  n=(c.p&2u)?4:2; break;
 case 0xdbcc: c.a=1; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdbce: case 0xdbe2:
  if(!lub_r(b,0x20bb,&c.x)) return false;
  lub_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xdbd6: if(!lub_w(b,0x206c,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xdbde: c.a|=0x40u; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdbe0: if(!lub_w(b,0x20b9,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xdbe4: if(!lub_w(b,(uint16_t)(0x2970u+c.x),0)) return false;
  c.pc+=3; n=5; break;
 case 0xdbe7:
  if(!lub_r(b,0x21ef,&lo) || !lub_r(b,0x21f0,&hi) ||
     (lo|((unsigned)hi<<8))!=0x457du) return false;
  c.sp+=2; c.pc=0x457e; n=7; break;
 /* $DBD0 and $DBD3 require separate callee ownership. */
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

#endif
