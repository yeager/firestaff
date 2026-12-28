#ifndef THERON_V1_STARTUP_LOW_US_4B33_H
#define THERON_V1_STARTUP_LOW_US_4B33_H
#include "theron_v1_startup_low_us_bacd.h"
#include "theron_v1_startup_sprite_target.h"
#include "theron_v1_native_scene_clip_descriptor.h"
#include "theron_v1_native_scene_clip_bounds.h"
#include "theron_v1_native_scene_clip_finish.h"
#include "theron_v1_native_scene_draw_prefix.h"

/* The clip calls follow the second bitmap's $4B32 return. */
static inline bool theron_v1_startup_low_us_4b33_frame(TheronV1SceneColdMappedBus *b)
{
 return theron_v1_startup_low_us_4b2f_frame(b) && b->mpr[6]==0x69 &&
  lus_c12c_bytes(b,0x4b33,(const uint8_t[]){0x20,0xdf,0xc1,0xc6,0x73,0x09,
      0xa2,0x70,0x40,0x20,0xdf,0xc1,0x21,0x74,0x09,0xa2,0x70,0x58},18) &&
  lus_c12c_bytes(b,0xc1df,(const uint8_t[]){0x20,0x83,0x59,0x20,0x9e,0xc3},6);
}
static inline bool theron_v1_startup_low_us_4b33_call(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_4b33_frame(b)) return false;
 if(cpu->sp!=((cpu->pc==0xc1df || cpu->pc==0xc1e2)?0xe2:0xe4)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0x4b33: case 0x4b3c:
  if(!lusdt_jsr(b,&c,0xc1df)) return false; n=7; break;
 case 0x4b36: {
  uint8_t v; if(!lub_r(b,0x2073,&v) || !lub_w(b,0x2073,(uint8_t)(v-1u))) return false;
  lub_nz(&c,(uint8_t)(v-1u)); c.pc+=2; n=6; break;
 }
 case 0x4b38: c.a|=0xa2; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4b3a: {
  bool take=(c.p&0x40u)!=0; c.pc=take?0x4b7c:0x4b3c; n=take?4:2; break;
 }
 case 0xc1df:
  if(c.sp!=0xe2 || !(lub_word(b,0x21e3,0x4b35) || lub_word(b,0x21e3,0x4b3e)) ||
     !lusdt_jsr(b,&c,0x5983)) return false; n=7; break;
 case 0xc1e2:
  if(c.sp!=0xe2 || !lub_word(b,0x2003,0xc1e2) ||
     !(lub_word(b,0x2001,0x4b35) || lub_word(b,0x2001,0x4b3e)) ||
     !lusdt_jsr(b,&c,0xc39e)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The second clip can fall through to the adjacent sprite loop. */
static inline bool theron_v1_startup_low_us_4b45_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xfa,0xda,0xbd,0x64,0x29,0xf0,0x10,
                              0xa9,0x01,0x20,0x0b,0x45};
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_4b33_frame(b) ||
    !lus_c12c_bytes(b,0x4b45,code,sizeof code) ||
    !lub_word(b,0x21e6,0x4627)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(c.sp!=(c.pc==0x4b46?0xe5:0xe4)) return false;
 switch(c.pc) {
 case 0x4b45:
  if(!lub_eq(b,0x21e5,0xff) || !lusdt_pop(b,&c,&c.x)) return false;
  lub_nz(&c,c.x); ++c.pc; n=4; break;
 case 0x4b46: if(!lusdt_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
 case 0x4b47:
  if(!lub_r(b,(uint16_t)(0x2964u+c.x),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4b4a:
  c.pc=(c.p&2u)?0x4b5c:0x4b4c; n=(c.p&2u)?4:2; break;
 case 0x4b4c: c.a=1; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4b4e: if(!lusdt_jsr(b,&c,0x450b)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool theron_v1_startup_low_us_4b33_helper(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 if(!b || !b->bound || !cpu || !cycles || !lub_wait_bitmap_helper_owns(cpu->pc) ||
    (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !lub_eq(b,0x4036,0x50)) return false;
 unsigned off=cpu->pc-0x5983u;
 uint8_t sp=off==0 ? 0xe0 : off==1 ? 0xe1 : off<=14 ? 0xe2 :
    off<=17 ? 0xe3 : off<=20 ? 0xe4 : off==21 ? 0xe3 : 0xe2;
 if(cpu->sp!=sp || (off<=14 && !lub_word(b,0x21e1,0xc1e1)) ||
    (off<=20 && !(lub_word(b,0x21e3,0x4b35) || lub_word(b,0x21e3,0x4b3e))) ||
    (off>=10 && !lub_word(b,0x2003,0xc1e2)) ||
    (off>=22 && !(lub_word(b,0x2001,0x4b35) || lub_word(b,0x2001,0x4b3e))))
  return false;
 if(!theron_v1_startup_low_us_4b33_frame(b)) return false;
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

/* $BAD9 reads the second descriptor through the inline pointer. */

/* The clip's RAM-resident TAI is clocked before the bounds routine. */
static inline bool theron_v1_startup_low_us_4b33_clip_tai(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 uint8_t lo,hi;
 if(!t || t->active || (ratio!=3 && ratio!=12) || !c || c->pc!=0xc39e ||
    c->sp!=0xe0 || !theron_v1_startup_low_us_4b33_frame(b) ||
    !lub_word(b,0x21e1,0xc1e4) || !lub_word(b,0x2003,0xc1e2) ||
    !(lub_word(b,0x2001,0x4b35) || lub_word(b,0x2001,0x4b3e)) ||
    !lub_eq(b,0xc39e,0xf3) || !lub_word(b,0xc3a1,0x2062) ||
    !lub_word(b,0xc3a3,0x0020) || !lub_r(b,0xc39f,&lo) || !lub_r(b,0xc3a0,&hi))
  return false;
 *t=(TheronV1NativeLoadedTia){.src=(uint16_t)(lo|((unsigned)hi<<8)),.dst=0x2062,
  .mode=1,.len=32,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}

static inline bool theron_v1_startup_low_us_4b33_clip_post(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!b || !cpu || !cycles || (cpu->p&0x28u)) return false;
 TheronV1SceneColdMappedBus view=*b;
 if(cpu->pc==0xc1f4 || cpu->pc==0xc1f5) view.mpr[5]=0x70;
 if(!theron_v1_startup_low_us_4b33_frame(&view) ||
    !lub_word(b,0x2003,0xc1e2) ||
    !(lub_word(b,0x2001,0x4b35) || lub_word(b,0x2001,0x4b3e)) ||
    !lus_c12c_bytes(b,0xc1e5,(const uint8_t[]){0xf0,0x10,0x73,0x90,0x20,0x97,0x28,4,0,
       0x43,0x20,0x48,0x20,0x15,0xc5,0x68,0x53,0x20,0x20,0x19,0x59,
       0xad,0x2b,0x27,0x4c,0xa5,0x59},27)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if(c.pc==0xc1f1 || c.pc==0xc1f4) {
  if(c.sp!=0xe1 || !lub_eq(b,0x21e2,0x70)) return false;
 } else if(c.sp!=0xe2) return false;
 switch(c.pc) {
 case 0xc1e5: c.pc+=(c.p&2u)?0x12u:2u; n=(c.p&2u)?4:2; break;
 case 0xc1ee: c.a=b->mpr[5]; c.pc+=2; n=4; break;
 case 0xc1f0: if(!lusdt_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 0xc1f1: if(!lusdt_jsr(b,&c,0xc515)) return false; n=7; break;
 case 0xc1f4: if(!lusdt_pop(b,&c,&c.a)) return false;
  lub_nz(&c,c.a); ++c.pc; n=4; break;
 case 0xc1f5: if(!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0xc1f7: if(!lusdt_jsr(b,&c,0x5919)) return false; n=7; break;
 case 0xc1fa: if(!lub_r(b,0x272b,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xc1fd: c.pc=0x59a5; n=4; break;
 default: return false;
 }
 (void)lo; (void)hi; *cpu=c; *cycles=n; return true;
}
/* The bitmap setup keeps the saved MPR5 and $C1F3 return above its
 * temporary frames. */
static inline bool theron_v1_startup_low_us_4b33_draw_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) ||
    (b->mpr[5]!=0x70 && b->mpr[5]!=0x69) || b->mpr[6]!=0x69 ||
    !lub_word(b,0x21e0,0xc1f3) || !lub_eq(b,0x21e2,0x70)) return false;
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[5]=0x70;
 if(!theron_v1_startup_low_us_4b33_frame(&anchor)) return false;
 uint16_t pc=c->pc;
 if(pc==0xc515 || (pc>=0xc518 && pc<0xc51f)) return c->sp==0xdf;
 if(pc==0xc51f || pc==0xc521) return c->sp==0xde;
 if(!lub_word(b,0x21de,0xc517)) return false;
 if(pc>=0xc4ab && pc<=0xc514)
  return c->sp==((pc>=0xc4b5 && pc<=0xc4ba)?0xdcu:0xddu);
 if(pc>=0xc597 && pc<=0xc5a4)
  return (c->sp==0xda && lub_word(b,0x21db,0xc4b9)) ||
         (c->sp==0xdb && lub_word(b,0x21dc,0xc4d2));
 if(pc>=0xc567 && pc<=0xc596)
  return (c->sp==0xd8 && lub_word(b,0x21d9,0xc59e) &&
          lub_word(b,0x21db,0xc4b9)) ||
         (c->sp==0xd9 && lub_word(b,0x21da,0xc59e) &&
          lub_word(b,0x21dc,0xc4d2));
 return false;
}
/* Tile and row workers can replace MPR5 and MPR6. Check the original
 * low-US caller with a temporary mapping view. */
static inline bool theron_v1_startup_low_us_4b33_draw_root(
 TheronV1SceneColdMappedBus *b)
{
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[7]!=0 ||
    !lub_word(b,0x21e0,0xc1f3) || !lub_eq(b,0x21e2,0x70)) return false;
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[5]=0x70; anchor.mpr[6]=0x69;
 return theron_v1_startup_low_us_4b33_frame(&anchor);
}
static inline bool theron_v1_startup_low_us_4b33_tile_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 if(!c || (c->p&0x28u) || !b || (b->mpr[5]!=0x70 && b->mpr[5]!=0x69) ||
    b->mpr[6]!=0x69 || !theron_v1_startup_low_us_4b33_draw_root(b)) return false;
 if(b->mpr[5]==0x70) {
  uint8_t lo,hi;
  if(!lub_r(b,0x2021,&lo) || !lub_r(b,0x2022,&hi) ||
     !lub_word(b,0x21de,(uint16_t)(lo|((unsigned)hi<<8)))) return false;
 } else if(!lus_c12c_bytes(b,0xc51c,(const uint8_t[]){0xa5,0x22,0x48,0xa5,
      0x21,0x48,0x20,0x18,0xc6,0xc6,0xc4,0xd0,0xf9},13)) return false;
 if(c->pc==0xc522) return c->sp==0xdd;
 if(!lub_word(b,0x21dc,0xc524)) return false;
 if(c->pc>=0xc618 && c->pc<=0xc62f) return c->sp==0xdb;
 if(c->pc==0xc630 || c->pc==0xc632) return c->sp==0xda;
 if(c->pc==0xc633 || c->pc==0xc635) return c->sp==0xd9;
 if((c->pc>=0xc636 && c->pc<=0xc642) || (c->pc>=0xc645 && c->pc<=0xc64b))
  return c->sp==0xd8;
 if(c->pc>=0x44ed && c->pc<0x44f7) {
  unsigned off=c->pc-0x44ed;
  if(off==4 || off==6) return false;
  uint8_t sp=off==0 || off==9?0xd6:off==1 || off==8?0xd5:0xd4;
  return c->sp==sp && lub_word(b,0x21d7,0xc644);
 }
 return false;
}
static inline bool theron_v1_startup_low_us_4b33_render_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && !(c->p&0x28u) && c->sp<=0xdb && b && b->mpr[6]==0x69 &&
  theron_v1_startup_low_us_4b33_draw_root(b) && lub_word(b,0x21dc,0xc524);
}
static inline bool theron_v1_startup_low_us_4b33_row_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && !(c->p&0x28u) && c->sp>=0xd4 && c->sp<=0xdd && b &&
  (b->mpr[6]==0x69 || b->mpr[6]==0x6d) &&
  theron_v1_startup_low_us_4b33_draw_root(b);
}
static inline bool theron_v1_startup_low_us_4b33_row_resume_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned phase)
{
 if(!c || (c->p&0x28u) || !b || b->mpr[6]!=0x69 ||
    !theron_v1_startup_low_us_4b33_draw_root(b)) return false;
 uint16_t pc=c->pc;
 if(phase==33u) {
  if(pc==0xc52e || pc==0xc530) return c->sp==0xdd;
  if(pc==0xc531 || pc==0xc532 || pc==0xc534 || pc==0xc536) return c->sp==0xde;
  if(pc==0xc537 || pc==0xc539 || pc==0xc53b || pc==0xc53d || pc==0xc540 ||
     pc==0xc542 || pc==0xc544 || pc==0xc546) return c->sp==0xdf;
 } else if(phase==35u) {
  if(pc>=0xc597 && pc<=0xc5a4) return c->sp==0xdd && lub_word(b,0x21de,0xc53f);
  if(pc>=0xc567 && pc<=0xc596) return c->sp==0xdb && lub_word(b,0x21dc,0xc59e) &&
    lub_word(b,0x21de,0xc53f);
 } else if(phase==36u) {
  if(pc==0xc518 || pc==0xc51a || pc==0xc51c || pc==0xc51e) return c->sp==0xdf;
  if(pc==0xc51f || pc==0xc521) return c->sp==0xde;
 }
 return false;
}
static inline bool theron_v1_startup_low_us_4b33_clip_tii(
 TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) || !c || c->pc!=0xc1e7 ||
    c->sp!=0xe2 || !theron_v1_startup_low_us_4b33_frame(b) ||
    !lub_word(b,0x2003,0xc1e2) ||
    !(lub_word(b,0x2001,0x4b35) || lub_word(b,0x2001,0x4b3e)) ||
    !lus_c12c_bytes(b,0xc1e7,(const uint8_t[]){0x73,0x90,0x20,0x97,0x28,4,0},7))
  return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2090,.dst=0x2897,.mode=3,.len=4,
  .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool theron_v1_startup_low_us_4b33_clip_clear_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x9c,0x27,0x27,0x9c,0x20,0x27,0x9c,0x21,
   0x27,0xa9,0xff,0x8d,0x1b,0x27,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xe0 ||
    !theron_v1_startup_low_us_4b33_frame(b) || !lub_word(b,0x21e1,0xc1f9) ||
    !lus_c12c_bytes(b,0x5919,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 switch(c.pc) {
 case 0x5919: case 0x591c: case 0x591f: case 0x5924:
  if(!lub_w(b,c.pc==0x5919?0x2727:c.pc==0x591c?0x2720:
      c.pc==0x591f?0x2721:0x271b,c.pc==0x5924?c.a:0)) return false;
  c.pc+=3; n=5; break;
 case 0x5922: c.a=0xff; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x5927:
  if(!lusdt_pop(b,&c,&lo) || !lusdt_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0xc1f9) return false;
  c.pc=0xc1fa; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

static inline bool theron_v1_startup_low_us_4b33_zero_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !theron_v1_startup_low_us_4b33_frame(b) ||
    !cpu || (cpu->p&0x28u) ||
    !lus_c12c_bytes(b,0x59a5,(const uint8_t[]){0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,0x02,0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20},22)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 if(c.pc==0xba0f || c.pc==0xba11) {
  if(c.sp!=0xe0 || !(lub_word(b,0x2001,0x4b35) || lub_word(b,0x2001,0x4b3e))) return false;
  if(c.pc==0xba0f) { c.a=6; lub_nz(&c,c.a); c.pc+=2; n=2; }
  else { c.pc=0x59a5; n=4; }
 } else {
  uint8_t sp=c.pc<=0x59b2?0xe0:c.pc<=0x59b5?0xe1:0xe2;
  /* The clip postamble jumps here without a JSR. Its two saved bytes
   * remain on the stack, two slots above the bitmap-call frame. */
  bool post_frame=c.sp==(uint8_t)(sp+2u) && lub_word(b,0x21e3,0x0000) &&
      lub_eq(b,0x21e5,0xff) && lub_word(b,0x21e6,0x4627);
  if(c.pc<0x59a5 || c.pc>0x59b8 || (c.sp!=sp && !post_frame)) return false;
  if(post_frame && c.pc==0x59a5 && !lub_word(b,0x2003,0xc1e2)) return false;
  if(c.pc<=0x59b2 && !(lub_word(b,0x2001,0x4b35) || lub_word(b,0x2001,0x4b3e))) return false;
  switch(c.pc) {
  case 0x59a5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x59a6:
   if(!lub_r(b,0x2001,&v)) return false;
   lub_wait_scan_add(&c,v); c.pc+=2; n=4; break;
  case 0x59a8: if(!lub_w(b,0x2003,c.a)) return false; c.pc+=2; n=4; break;
  case 0x59aa:
   if(!(c.p&1u)) { c.pc=0x59ae; n=4; } else { c.pc+=2; n=2; } break;
  case 0x59ac:
   if(!lub_r(b,0x2002,&v)) return false;
   ++v; if(!lub_w(b,0x2002,v)) return false;
   lub_nz(&c,v); c.pc+=2; n=6; break;
  case 0x59ae: if(!lub_r(b,0x2002,&c.a)) return false;
   lub_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0x59b0: if(!lub_w(b,0x2004,c.a)) return false; c.pc+=2; n=4; break;
  case 0x59b2: case 0x59b5:
   ++c.sp; if(!lub_r(b,(uint16_t)(0x2100u|c.sp),&c.a)) return false;
   lub_nz(&c,c.a); ++c.pc; n=4; break;
  case 0x59b3: case 0x59b6:
   if(!lub_w(b,c.pc==0x59b3?0x2001:0x2002,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0x59b8:
   if(!lub_r(b,0x2003,&lo) || !lub_r(b,0x2004,&hi) ||
      false) return false;
   c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

/* The clip changes MPR3 to the descriptor's bank. Its saved inline
 * return remains above all of the clip's temporary stack frames. */
static inline bool theron_v1_startup_low_us_4b33_clip_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[6]!=0x69 ||
    b->mpr[5]!=0x70 || !lub_word(b,0x21e1,0xc1e4) ||
    !lub_word(b,0x2003,0xc1e2) ||
    !(lub_word(b,0x2001,0x4b35) || lub_word(b,0x2001,0x4b3e)))
  return false;
 TheronV1SceneColdMappedBus view=*b;
 if(b->mpr[3]<0x68 || b->mpr[3]>0x87) {
  uint8_t base,index;
  if(!lub_r(b,0x2000,&base) || !lub_r(b,0x209f,&index) ||
     b->mpr[3]!=(uint8_t)(base+index) ||
     b->mpr[4]!=(uint8_t)(base+index+1u)) return false;
  view.mpr[3]=0x68;
 }
 if(!theron_v1_startup_low_us_4b33_frame(&view)) return false;
 if(c->pc>=0xc200 && c->pc<0xc247)
  return c->sp==0xde && lub_word(b,0x21df,0xc3a7);
 if(c->pc>=0x44ed && c->pc<=0x4500)
  return c->sp<=0xde && c->sp>=0xd8;
 if(c->pc>=0xc247 && c->pc<=0xc2be) return c->sp<=0xde && c->sp>=0xd8;
 if(c->pc>=0xc2bf && c->pc<=0xc2d1)
  return c->sp==0xde && lub_word(b,0x21df,0xc3d0);
 if(c->pc>=0xc3a8 && c->pc<=0xc3f6) return c->sp==0xe0;
 return false;
}
static inline bool theron_v1_startup_low_us_4b33_clip_call(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *cycles)
{
 if(!b || !c || !cycles || c->pc!=0xc3a5 || c->sp!=0xe0 ||
    !theron_v1_startup_low_us_4b33_frame(b) ||
    !lub_word(b,0x21e1,0xc1e4) || !lub_word(b,0x2003,0xc1e2) ||
    !(lub_word(b,0x2001,0x4b35) || lub_word(b,0x2001,0x4b3e)) ||
    !lus_c12c_bytes(b,0xc3a5,(const uint8_t[]){0x20,0x00,0xc2},3) ||
    !lusdt_jsr(b,c,0xc200)) return false;
 *cycles=7; return true;
}
static inline bool theron_v1_startup_low_us_4b33_clip_descriptor_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *cycles)
{
 return theron_v1_startup_low_us_4b33_clip_frame(b,c) &&
  ((c->pc>=0xc200 && c->pc<0xc247) || (c->pc>=0x44ed && c->pc<=0x4500)) &&
  theron_v1_startup_sprite_target_step(b,c,cycles,false);
}
static inline TheronV1NativeClipBoundsResult theron_v1_startup_low_us_4b33_bounds_step(
 const TheronV1NativeSceneClipBoundsSource *source,TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles)
{
 if(!theron_v1_startup_low_us_4b33_clip_frame(b,c))
  return THERON_NATIVE_CLIP_BOUNDS_INVALID;
 return theron_v1_native_scene_clip_bounds_step(source,b,c,cycles);
}
static inline TheronV1NativeSceneClipFinishResult theron_v1_startup_low_us_4b33_finish_step(
 const TheronV1NativeSceneClipFinishSource *source,TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles)
{
 if(!b || !c || !b->bound || b->mpr[6]!=0x69 || b->mpr[5]!=0x70 ||
    !lub_word(b,0x21e1,0xc1e4) || !lub_word(b,0x2003,0xc1e2) ||
    !(lub_word(b,0x2001,0x4b35) || lub_word(b,0x2001,0x4b3e)))
  return THERON_NATIVE_CLIP_FINISH_INVALID;
 TheronV1SceneColdMappedBus view=*b; view.mpr[3]=0x68;
 if(!theron_v1_startup_low_us_4b33_frame(&view)) return THERON_NATIVE_CLIP_FINISH_INVALID;
 return theron_v1_native_scene_clip_finish_step(source,b,c,cycles);
}
/* $C3F8 calls the live $C2D2 clip routine. Its return word stays at
 * $21DF while the routine and its nested calls execute. */
static inline bool theron_v1_startup_low_us_4b33_finish_clip_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return b && b->bound && c && !(c->p&0x28u) && b->mpr[2]==0x68 &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && c->pc>=0xc2d2 && c->pc<0xc39e &&
  c->sp<=0xde && (c->pc!=0xc2d2 || c->sp==0xde) && lub_word(b,0x21df,0xc3fa) && lub_word(b,0x21e1,0xc1e4) &&
  lub_word(b,0x2003,0xc1e2) &&
  (lub_word(b,0x2001,0x4b35) || lub_word(b,0x2001,0x4b3e));
}
/* $C407 calls the second clipping entry at $C2EB. The preceding
 * $C2D2 call has returned, so this frame replaces $C3FA with $C409. */
static inline bool theron_v1_startup_low_us_4b33_finish_second_clip_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return b && b->bound && c && !(c->p&0x28u) && b->mpr[2]==0x68 &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && c->pc>=0xc2eb && c->pc<0xc39e &&
  c->sp<=0xde && (c->pc!=0xc2eb || c->sp==0xde) && lub_word(b,0x21df,0xc409) && lub_word(b,0x21e1,0xc1e4) &&
  lub_word(b,0x2003,0xc1e2) &&
  (lub_word(b,0x2001,0x4b35) || lub_word(b,0x2001,0x4b3e));
}
/* $C423 calls the nested clip entry at $C321. Its return word
 * replaces the preceding $C409 frame and resumes at $C426. */
static inline bool theron_v1_startup_low_us_4b33_finish_nested_clip_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return b && b->bound && c && !(c->p&0x28u) && b->mpr[2]==0x68 &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && c->pc>=0xc321 && c->pc<0xc39e &&
  c->sp==0xde && lub_word(b,0x21df,0xc425) && lub_word(b,0x21e1,0xc1e4) &&
  lub_word(b,0x2003,0xc1e2) &&
  (lub_word(b,0x2001,0x4b35) || lub_word(b,0x2001,0x4b3e));
}
/* $C4A5 calls the final clipping entry at $C364 and resumes at $C4A8. */
static inline bool theron_v1_startup_low_us_4b33_finish_final_clip_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return b && b->bound && c && !(c->p&0x28u) && b->mpr[2]==0x68 &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && c->pc>=0xc364 && c->pc<0xc39e &&
  c->sp==0xde && lub_word(b,0x21df,0xc4a7) && lub_word(b,0x21e1,0xc1e4) &&
  lub_word(b,0x2003,0xc1e2) &&
  (lub_word(b,0x2001,0x4b35) || lub_word(b,0x2001,0x4b3e));
}
/* $C484 calls $5B0F. The multiply routine uses no stack temporaries,
 * and its RTS returns to $C487 with the outer $C1E4 frame intact. */
static inline bool theron_v1_startup_low_us_4b33_finish_multiply_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return b && b->bound && c && !(c->p&0x28u) && b->mpr[2]==0x68 &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && c->pc>=0x5b0f && c->pc<=0x5b30 &&
  c->sp==0xde && lub_word(b,0x21df,0xc486) && lub_word(b,0x21e1,0xc1e4) &&
  lub_word(b,0x2003,0xc1e2) &&
  (lub_word(b,0x2001,0x4b35) || lub_word(b,0x2001,0x4b3e));
}
#endif
