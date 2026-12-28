#ifndef THERON_V1_STARTUP_LOW_JP_POST_H
#define THERON_V1_STARTUP_LOW_JP_POST_H
#include "theron_v1_startup_low_jp_loop.h"
#include "theron_v1_startup_extra_glyph.h"
#include "theron_v1_startup_ground_return.h"

/* The low-JP wrapper calls the additional glyph with its own saved mapper
 * frame. Nested glyph calls are separate handoffs. */
static inline bool theron_v1_startup_low_jp_post_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_low_jp_frame(b,false) ||
    !gr_return_code(b,true)) return false;
 if(cpu->pc==0x5e52u) {
  if(cpu->sp!=0xe8u || !gr_glyph_hash(b,0xa48c,47,0x51c6d0c0u) ||
     !gr_glyph_hash(b,0xa496,0x45,0x16c2f20au) ||
     !gr_glyph_hash(b,0xa3fb,12,0x632dedfeu)) return false;
  if(!gr_jsr(b,cpu,0xa48cu)) return false;
  *cycles=7; return true;
 }
 return gr_extra_glyph_step(b,cpu,cycles,true,0xe6u);
}
/* Restore the low-JP wrapper after the additional glyph returns.
 * The saved mapper bytes are consumed once; IRQs may reuse popped slots. */
static inline bool gr_low_jp_return_outer(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 && b->mpr[6]==0x6a && b->mpr[7]==0 &&
  gr_code(b,0x21ef,outer,sizeof outer) && gr_return_code(b,true) &&
  gr_glyph_hash(b,0x59a3,22,0xf736c13bu);
}
static inline bool gr_low_jp_return_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->pc!=0x5e5eu ||
    c->sp!=0xeau || (ratio!=3u && ratio!=12u) || !gr_low_jp_return_outer(b) ||
    b->mpr[5]!=0x71u || (!gr_word(b,0x2001,0xdaa2u) && !gr_word(b,0x2001,0xdaa9u)) ||
    !gr_word(b,0x2003,0x5e3du)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f2c,.dst=0x208e,.mode=3,
  .len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool gr_low_jp_return_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_low_jp_return_outer(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=0x5e55u && c.pc<=0x5e6cu) {
  unsigned d=c.pc-0x5e3au;
  uint8_t sp=d==27?0xe8u:d<=30?0xe9u:d<=43?0xeau:d<=46?0xebu:0xecu;
  if(c.sp!=sp || b->mpr[5]!=(d<=47?0x71u:0x70u) ||
     (!gr_word(b,0x2001,0xdaa2u) && !gr_word(b,0x2001,0xdaa9u)) || !gr_word(b,0x2003,0x5e3du)) return false;
  switch(d) {
  case 27: case 30: case 43: case 46:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 28: case 31:
   if(!theron_v1_scene_cold_bus_write(b,d==28?0x209f:0x2873,c.a)) return false;
   c.pc+=d==28?2u:3u; n=d==28?4u:5u; break;
  case 34: c.x=5; gr_nz(&c,c.x); c.pc+=2; n=2; break;
  case 44: case 47:
   if((d==47 && c.a!=0x70u) ||
      !theron_v1_scene_cold_bus_set_mpr(b,d==44?4u:5u,c.a)) return false;
   c.pc+=2; n=5; break;
  case 49: c.a=c.x; gr_nz(&c,c.a); ++c.pc; n=2; break;
  case 50: c.pc=0x59a3u; n=4; break;
  default: return false;
  }
 } else if(c.pc==0xdaaeu) {
  if(c.sp!=0xeeu || b->mpr[5]!=0x70u || !gr_code(b,0xdaae,
       (const uint8_t[]){0x80,0x2e},2)) return false;
  c.pc=0xdadeu; n=4;
 } else if(c.pc>=0x59a3u && c.pc<=0x59b6u) {
  unsigned d=c.pc-0x59a3u;
  if(c.sp!=(d<=13?0xecu:d<=16?0xedu:0xeeu) || b->mpr[5]!=0x70u)
   return false;
  switch(d) {
  case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 1:
   if(!theron_v1_scene_cold_bus_read(b,0x2001,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 3: case 11: case 14: case 17:
   if(!theron_v1_scene_cold_bus_write(b,d==3?0x2003:d==11?0x2004:d==14?0x2001:0x2002,c.a))
    return false;
   c.pc+=2; n=4; break;
  case 5: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2u:4u; break;
  case 7:
   if(!theron_v1_scene_cold_bus_read(b,0x2002,&v)) return false;
   ++v;
   if(!theron_v1_scene_cold_bus_write(b,0x2002,v)) return false;
   gr_nz(&c,v); c.pc+=2; n=6; break;
  case 9:
   if(!theron_v1_scene_cold_bus_read(b,0x2002,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 13: case 16:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 19:
   if(!theron_v1_scene_cold_bus_read(b,0x2003,&lo) ||
      !theron_v1_scene_cold_bus_read(b,0x2004,&hi)) return false;
   c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
  default: return false;
  }
 } else return false;
 *cpu=c; *cycles=n; return true;
}
/* The second outline's reverse gateway resumes at $DAE9. The empty
 * branch shares $DB31; the nonempty branch prepares the next far call. */
static inline bool gr_low_jp_outline_resume_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,0xba,0xf0,0x44,0xa0,0x01,0xbd,0xb3,
  0x29,0x1d,0xbb,0x29,0x30,0x05,0xbd,0x63,0x29,0xf0,0x02,0xa0,0x0c,
  0xa9,0x37,0xa2,0x48,0x20,0xdd,0x45,0x93,0x0a};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeeu ||
    !gr_low_jp_return_outer(b) || b->mpr[5]!=0x70u ||
    !gr_code(b,0xdae9,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xdae9:
  if(!theron_v1_scene_cold_bus_read(b,0x20ba,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xdaeb: c.pc+=(c.p&2u)?0x46u:2u; n=(c.p&2u)?4:2; break;
 case 0xdaed: case 0xdafcu:
  c.y=c.pc==0xdaed?1u:0x0cu; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xdaef: case 0xdaf2: case 0xdaf7:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)((c.pc==0xdaef?0x29b3u:
      c.pc==0xdaf2?0x29bbu:0x2963u)+c.x),&v)) return false;
  c.a=c.pc==0xdaf2?(uint8_t)(c.a|v):v;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xdaf5: case 0xdafa: {
  bool take=c.pc==0xdaf5?(c.p&0x80u)!=0:(c.p&2u)!=0;
  if(take) c.pc=c.pc==0xdaf5?0xdafcu:0xdafeu;
  else c.pc+=2;
  n=take?4:2; break;
 }
 case 0xdafe: c.a=0x37; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdb00: c.x=0x48; gr_nz(&c,c.x); c.pc+=2; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The selected descriptor resumes in the shared command dispatch.
 * Stop before the next far or local JSR. */
static inline bool gr_low_jp_dispatch_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t head[]={0xa5,0xb9,0x29,0x20,0xf0,0x1e,0xa9,0x01,
  0xa4,0xba,0xf0,0x02,0xa9,0x05,0xa6,0xbb,0x48};
 static const uint8_t tail[]={0xa5,0xba,0xf0,0x0b,0xa6,0xbb,0x20,0x8e,0xd6,
  0xa5,0xb9,0x09,0x40,0x85,0xb9,0xa6,0xbb,0xbd,0x47,0x29,0x38,
  0xe5,0x3f,0x29,0x03,0x85,0x8a,0xa5,0xb9,0x29,0x04,0xf0,0x0f};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeeu ||
    !gr_low_jp_return_outer(b) || b->mpr[5]!=0x70u ||
    !gr_code(b,0xdb31,head,sizeof head) || !gr_code(b,0xdb55,tail,sizeof tail))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xdb31: case 0xdb55: case 0xdb5e: case 0xdb70:
  if(!theron_v1_scene_cold_bus_read(b,c.pc==0xdb55?0x20ba:0x20b9,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xdb60: c.a|=0x40u; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdb62:
  if(!theron_v1_scene_cold_bus_write(b,0x20b9,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xdb33: case 0xdb72:
  c.a&=c.pc==0xdb33?0x20u:0x04u; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdb35: case 0xdb3b: case 0xdb57: case 0xdb74: {
  bool z=(c.p&2u)!=0;
  if(c.pc==0xdb35) c.pc=z?0xdb55u:0xdb37u;
  else if(c.pc==0xdb3b) c.pc=z?0xdb3fu:0xdb3du;
  else if(c.pc==0xdb57) c.pc=z?0xdb64u:0xdb59u;
  else c.pc=z?0xdb85u:0xdb76u;
  n=z?4:2; break;
 }
 case 0xdb37: case 0xdb3d: c.a=c.pc==0xdb37?1u:5u;
  gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdb39: case 0xdb3f: case 0xdb59: case 0xdb64:
  if(!theron_v1_scene_cold_bus_read(b,c.pc==0xdb39?0x20ba:0x20bb,
                                    c.pc==0xdb39?&c.y:&c.x)) return false;
  gr_nz(&c,c.pc==0xdb39?c.y:c.x); c.pc+=2; n=4; break;
 case 0xdb41: if(!gr_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 0xdb66:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2947u+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xdb69: c.p|=1u; ++c.pc; n=2; break;
 case 0xdb6a:
  if(!theron_v1_scene_cold_bus_read(b,0x203f,&v)) return false;
  gr_adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
 case 0xdb6c: c.a&=3u; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdb6e:
  if(!theron_v1_scene_cold_bus_write(b,0x208a,c.a)) return false;
  c.pc+=2; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* Resume the low-JP command after the split at $DB42/$DB76/$DB85.
 * Local and far calls remain explicit handoffs. */
static inline bool gr_low_jp_command_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0xbd,0x43,0x29,0x38,0xe5,0x3f,0x29,0x03,0xa4,0x8a,
  0x20,0xdd,0x45,0xb0,0x08,0xa5,0xb9,0x29,0x08,0xf0,0x28,
  0xa5,0xba,0xf0,0x24,0xad,0x04,0x2e,0xf0,0x05,0x20,0x3d,0xc6,
  0x80,0x14,0xad,0x02,0x2e,0xf0,0x0c,0xad,0xf7,0x2d,0xf0,0x05,
  0x20,0xdd,0x45,0xf2,0x91,0x80,0x03,0x20,0x4e,0xc6,
  0xa5,0xb9,0x09,0x40,0x85,0xb9};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeeu ||
    !gr_low_jp_return_outer(b) || b->mpr[5]!=0x70u ||
    !gr_code(b,0xdb76,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xdb76:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2943u+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xdb79:
  c.p|=1u; ++c.pc; n=2; break;
 case 0xdb7a: {
  if(!theron_v1_scene_cold_bus_read(b,0x203f,&v)) return false;
  uint8_t a=c.a; gr_adc(&c,(uint8_t)~v); (void)a; c.pc+=2; n=4; break;
 }
 case 0xdb7c: case 0xdb87:
  c.a&=c.pc==0xdb7c?3u:8u; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdb7e: c.y=0; /* replaced by actual zero-page load below */
  if(!theron_v1_scene_cold_bus_read(b,0x208a,&c.y)) return false;
  gr_nz(&c,c.y); c.pc+=2; n=4; break;
 case 0xdb83: c.pc=(c.p&1u)?0xdb85u:0xdb8du; n=(c.p&1u)?2:4; break;
 case 0xdb85: case 0xdb8b:
  if(!theron_v1_scene_cold_bus_read(b,c.pc==0xdb85?0x20b9:0x20ba,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xdb89: case 0xdb8d: case 0xdb92: case 0xdb9c: case 0xdba1:
  if(c.pc==0xdb89) c.pc=(c.p&2u)?0xdbb3u:0xdb8bu;
  else if(c.pc==0xdb8d) c.pc=(c.p&2u)?0xdbb3u:0xdb8fu;
  else if(c.pc==0xdb92) c.pc=(c.p&2u)?0xdb99u:0xdb94u;
  else if(c.pc==0xdb9c) c.pc=(c.p&2u)?0xdbaau:0xdb9eu;
  else c.pc=(c.p&2u)?0xdba8u:0xdba3u;
  n=(c.pc==0xdbb3u || c.pc==0xdb99u || c.pc==0xdbaau || c.pc==0xdba8u)?4:2;
  break;
 case 0xdb8f: case 0xdb99: case 0xdb9e:
  if(!theron_v1_scene_cold_bus_read(b,c.pc==0xdb8f?0x2e04u:
      c.pc==0xdb99?0x2e02u:0x2df7u,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xdb97: case 0xdba8: c.pc=c.pc==0xdb97?0xdbadu:0xdbadu; n=4; break;
 case 0xdbad:
  if(!theron_v1_scene_cold_bus_read(b,0x20b9,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xdbaf: c.a|=0x40; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdbb1:
  if(!theron_v1_scene_cold_bus_write(b,0x20b9,c.a)) return false;
  c.pc+=2; n=4; break;
 /* $DB80/$DB94/$DBA3/$DBAA are separate call boundaries. */
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The upper command branch either clears the indexed flag and returns
 * through the saved trampoline or calls the object renderer. */
static inline bool gr_low_jp_upper_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,0xb9,0x29,0x80,0xf0,0x16,0xa9,0x01,
  0xa6,0xbb,0x20,0x9c,0xd6};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeeu ||
    !gr_low_jp_return_outer(b) || b->mpr[5]!=0x70u ||
    !gr_code(b,0xdbb3,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xdbb3:
  if(!theron_v1_scene_cold_bus_read(b,0x20b9,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xdbb5: c.a&=0x80u; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdbb7: c.pc=(c.p&2u)?0xdbcfu:0xdbb9u; n=(c.p&2u)?4:2; break;
 case 0xdbb9: c.a=1; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdbbb:
  if(!theron_v1_scene_cold_bus_read(b,0x20bb,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xdbbd:
  if(!gr_jsr(b,&c,0xd69cu)) return false;
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The $DB5B local call preserves X around the $5B97 predicate.
 * A nonzero predicate reaches the separate far call at $D695. */
static inline bool gr_low_jp_local_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t call[]={0x20,0x8e,0xd6,0xa5,0xb9,0x09,0x40,0x85,0xb9};
 static const uint8_t body[]={0xda,0x20,0x97,0x5b,0xa8,0xf0,0x05,
  0x20,0xdd,0x45,0xed,0x92,0xfa,0x60};
 static const uint8_t predicate[]={0x8a,0x1a,0xa8,0xc5,0xdb,0xd0,0x03,
  0xa9,0x01,0x60,0x62,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_low_jp_return_outer(b) ||
    b->mpr[5]!=0x70u || !gr_code(b,0xdb5b,call,sizeof call) ||
    !gr_code(b,0xd68e,body,sizeof body) || !gr_code(b,0x5b97,predicate,sizeof predicate))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 if(c.pc==0xdb5bu) {
  if(c.sp!=0xeeu || !gr_jsr(b,&c,0xd68e)) return false;
  n=7;
 } else {
  uint8_t depth=c.pc==0xd68eu || c.pc==0xd69bu ? 2u :
   c.pc>=0x5b97u && c.pc<=0x5ba2u ? 5u : 3u;
  if(c.sp!=(uint8_t)(0xeeu-depth) ||
     !gr_word(b,0x21edu,0xdb5du)) return false;
  if(depth==5u && !gr_word(b,0x21eau,0xd691u)) return false;
  switch(c.pc) {
  case 0xd68e: if(!gr_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
  case 0xd68f: if(!gr_jsr(b,&c,0x5b97)) return false; n=7; break;
  case 0xd692: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 0xd693: c.pc=(c.p&2u)?0xd69au:0xd695u; n=(c.p&2u)?4:2; break;
  case 0xd69a: if(!gr_pop(b,&c,&c.x)) return false;
   gr_nz(&c,c.x); ++c.pc; n=4; break;
  case 0xd69b:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
      (lo|((unsigned)hi<<8))!=0xdb5du) return false;
   c.pc=0xdb5eu; n=7; break;
  case 0x5b97: c.a=c.x; gr_nz(&c,c.a); ++c.pc; n=2; break;
  case 0x5b98: ++c.a; gr_nz(&c,c.a); ++c.pc; n=2; break;
  case 0x5b99: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 0x5b9a:
   if(!theron_v1_scene_cold_bus_read(b,0x20db,&v)) return false;
   c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); gr_nz(&c,(uint8_t)(c.a-v));
   c.pc+=2; n=4; break;
  case 0x5b9c: c.pc=(c.p&2u)?0x5b9eu:0x5ba1u; n=(c.p&2u)?2:4; break;
  case 0x5b9e: c.a=1; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x5ba1: c.a=0; ++c.pc; n=2; break;
  case 0x5ba0: case 0x5ba2:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
      (lo|((unsigned)hi<<8))!=0xd691u) return false;
   c.pc=0xd692u; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
/* Resume the inline caller after the $C12C copy. The synthetic $4577
 * return belongs to the inline helper and remains above the original caller. */
static inline bool gr_low_jp_c130_frame(TheronV1SceneColdMappedBus *b)
{
 return gr_low_jp_return_outer(b) && b->mpr[5]==0x70u &&
  ((gr_word(b,0x21e9u,0x4577u) && gr_word(b,0x21ebu,0xc63fu) &&
    gr_word(b,0x21edu,0xdb96u)) ||
   (gr_word(b,0x21e7u,0x4577u) && gr_word(b,0x21e9u,0xc63fu) &&
    gr_word(b,0x21ebu,0xc6adu) && gr_word(b,0x21edu,0xdbacu) &&
    gr_code(b,0xc6abu,(const uint8_t[]){0x20,0x3d,0xc6},3))) &&
  gr_code(b,0xc63du,(const uint8_t[]){0x20,0x2c,0xc1},3) &&
  gr_code(b,0xc12cu,(const uint8_t[]){0x20,0x3a,0x45,0x06},4);
}
static inline bool gr_low_jp_c130_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa9,1,0x85,0xbb,0xad,0x1a,0x2e,0xc9,0xff,0xd0,8,
  0xad,0x1b,0x2e,0xc9,0xff,0xd0,1,0x60,0x73,0x1a,0x2e,0x36,0x20,2,0,
  0x20,0x42,0x51};
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !((cpu->sp==0xe8u && gr_word(b,0x21e9u,0x4577u) &&
       gr_word(b,0x21ebu,0xc63fu) && gr_word(b,0x21edu,0xdb96u)) ||
      (cpu->sp==0xe6u && gr_word(b,0x21e7u,0x4577u) &&
       gr_word(b,0x21e9u,0xc63fu) && gr_word(b,0x21ebu,0xc6adu) &&
       gr_word(b,0x21edu,0xdbacu))) ||
    !gr_low_jp_c130_frame(b) || !gr_code(b,0xc130u,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0xc130: c.a=1; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xc132: if(!lus_w(b,0x20bb,c.a)) return false; c.pc+=2; n=4; break;
 case 0xc134: case 0xc13b:
  if(!lus_r(b,c.pc==0xc134?0x2e1a:0x2e1b,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xc137: case 0xc13e:
  v=c.a; c.p=(uint8_t)((c.p&~1u)|(v==0xffu)); gr_nz(&c,(uint8_t)(v-0xffu));
  c.pc+=2; n=2; break;
 case 0xc139: case 0xc140:
  if(!(c.p&2u)) { c.pc=0xc143u; n=4; }
  else { c.pc+=2; n=2; } break;
 case 0xc142:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=0x4577u)
   return false;
  c.pc=0x4578u; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_low_jp_c130_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->pc!=0xc143u ||
    !((c->sp==0xe8u && gr_word(b,0x21e9u,0x4577u) &&
       gr_word(b,0x21ebu,0xc63fu) && gr_word(b,0x21edu,0xdb96u)) ||
      (c->sp==0xe6u && gr_word(b,0x21e7u,0x4577u) &&
       gr_word(b,0x21e9u,0xc63fu) && gr_word(b,0x21ebu,0xc6adu) &&
       gr_word(b,0x21edu,0xdbacu))) ||
    (ratio!=3u && ratio!=12u) || !gr_low_jp_c130_frame(b) ||
    !gr_code(b,0xc143u,(const uint8_t[]){0x73,0x1a,0x2e,0x36,0x20,2,0},7))
  return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2e1a,.dst=0x2036,.mode=3,.len=2,
  .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
/* The $48B0 entry uses the current $68 mapping and the far wrapper's
 * adjusted return address. */
static inline bool gr_low_jp_48b0_frame(TheronV1SceneColdMappedBus *b)
{
 return gr_low_jp_return_outer(b) && b->mpr[5]==0x70u &&
  gr_word(b,0x21eau,0x4621u) && lus_eq(b,0x21ecu,0x6au) &&
  gr_word(b,0x21edu,0xdb84u) &&
  gr_code(b,0xdb80u,(const uint8_t[]){0x20,0xdd,0x45,0xb0,0x08},5) &&
  gr_code(b,0x48b0u,(const uint8_t[]){0x85,0x8a,0x20,0x26,0x45,0xa9,0x07},7);
}
/* The $48B5 continuation runs after the VBlank wait restores P.
 * Keep the saved X on the real stack at the next local call. */
static inline bool gr_low_jp_48b5_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa9,0x07,0xc0,0x80,0x90,0x02,0xa9,0x01,
  0x85,0x07,0xda,0xa9,0x01,0x20,0x05,0x45};
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_low_jp_48b0_frame(b) ||
    !gr_code(b,0x48b5u,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(c.sp!=(c.pc>=0x48c0u?0xe8u:0xe9u)) return false;
 switch(c.pc) {
 case 0x48b5: c.a=7; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x48b7: c.p=(uint8_t)((c.p&~1u)|(c.y>=0x80u));
  gr_nz(&c,(uint8_t)(c.y-0x80u)); c.pc+=2; n=2; break;
 case 0x48b9: if(!(c.p&1u)) { c.pc=0x48bdu; n=4; }
  else { c.pc+=2; n=2; } break;
 case 0x48bb: c.a=1; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x48bd: if(!lus_w(b,0x2007u,c.a)) return false; c.pc+=2; n=4; break;
 case 0x48bf: if(!gr_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
 case 0x48c0: c.a=1; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x48c2: if(!gr_jsr(b,&c,0x4505u)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* $4505 is the mapper subroutine called by the $48C2 local JSR.
 * Its temporary stack saves are above the caller's saved X. */
static inline bool gr_low_jp_4505_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 static const uint8_t code[]={0x08,0x48,0x18,0x65,0x00,0x53,0x40,0x68,0x28,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || !b || !b->bound ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[5]!=0x70 || b->mpr[7]!=0 ||
    !gr_code(b,0x21efu,outer,sizeof outer) ||
    !gr_word(b,0x21eau,0x4621u) || !lus_eq(b,0x21ecu,0x6au) ||
    !gr_word(b,0x21edu,0xdb84u) ||
    !gr_code(b,0x48c2u,(const uint8_t[]){0x20,0x05,0x45},3) ||
    !gr_code(b,0x4505u,code,sizeof code) || !gr_word(b,0x21e7u,0x48c4u))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 unsigned off=(uint16_t)(c.pc-0x4505u);
 unsigned depth=off==0u || off==9u?0u:off==1u || off==8u?1u:2u;
 if(c.sp!=(uint8_t)(0xe6u-depth)) return false;
 switch(off) {
 case 0: if(!gr_push(b,&c,(uint8_t)(c.p|0x10u))) return false;
  ++c.pc; n=3; break;
 case 1: if(!gr_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 3: if(!lus_r(b,0x2000u,&v)) return false;
  gr_adc(&c,v); c.pc+=2; n=4; break;
 case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return false;
  c.pc+=2; n=5; break;
 case 7: if(!gr_pop(b,&c,&c.a)) return false; gr_nz(&c,c.a); ++c.pc; n=4; break;
 case 8: if(!gr_pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
 case 9: if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
   (lo|((unsigned)hi<<8))!=0x48c4u) return false;
  c.pc=0x48c5u; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* Populate the mutable inline descriptor before the $48A8 call.
 * The mapper has already restored P and left the caller's X on stack. */
static inline bool gr_low_jp_48c5_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 static const uint8_t code[]={0x8a,0x10,0x04,0xa9,0x00,0x80,0x03,0xbd,
  0x3c,0x4f,0x8d,0xff,0x48,0x98,0x10,0x01,0xc2,0xb9,0x13,0x49,
  0x8d,0x00,0x49,0x8d,0x0f,0x49,0xb9,0x17,0x49,0x8d,0x01,0x49,
  0x8d,0x10,0x49,0xa6,0x8a,0xbd,0x1b,0x49,0x8d,0x0b,0x49,
  0xbd,0x1f,0x49,0x8d,0x0c,0x49,0xbd,0x23,0x49,0x8d,0x0d,0x49,
  0x20,0xa8,0x48};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xe8u || !b || !b->bound ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[5]!=0x70 || b->mpr[7]!=0 ||
    !gr_code(b,0x21efu,outer,sizeof outer) || !gr_word(b,0x21eau,0x4621u) ||
    !lus_eq(b,0x21ecu,0x6au) || !gr_word(b,0x21edu,0xdb84u) ||
    !gr_code(b,0x48c5u,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0x48c5: c.a=c.x; gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x48c6: if(!(c.p&0x80u)) { c.pc=0x48ccu; n=4; }
  else { c.pc+=2; n=2; } break;
 case 0x48c8: c.a=0; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x48ca: c.pc=0x48cfu; n=4; break;
 case 0x48cc: case 0x48d6: case 0x48df: case 0x48ea: case 0x48f0: case 0x48f6: {
  uint16_t a=c.pc==0x48ccu?0x4f3cu:c.pc==0x48d6u?0x4913u:
   c.pc==0x48dfu?0x4917u:c.pc==0x48eau?0x491bu:
   c.pc==0x48f0u?0x491fu:0x4923u;
  if(!lus_r(b,(uint16_t)(a+((c.pc==0x48d6u || c.pc==0x48dfu)?c.y:c.x)),&v))
   return false;
  c.a=v; gr_nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 0x48cf: case 0x48d9: case 0x48dc: case 0x48e2: case 0x48e5:
 case 0x48ed: case 0x48f3: case 0x48f9: {
  uint16_t a=c.pc==0x48cfu?0x48ffu:c.pc==0x48d9u?0x4900u:
   c.pc==0x48dcu?0x490fu:c.pc==0x48e2u?0x4901u:c.pc==0x48e5u?0x4910u:
   c.pc==0x48edu?0x490bu:c.pc==0x48f3u?0x490cu:0x490du;
  if(!lus_w(b,a,c.a)) return false; c.pc+=3; n=5; break;
 }
 case 0x48d2: c.a=c.y; gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x48d3: if(!(c.p&0x80u)) { c.pc=0x48d6u; n=4; }
  else { c.pc+=2; n=2; } break;
 case 0x48d5: c.y=0; ++c.pc; n=2; break;
 case 0x48e8: if(!lus_r(b,0x208au,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0x48fc: if(!gr_jsr(b,&c,0x48a8u)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The descriptor builder calls the shared mapper and jumps to $B920.
 * The $48FE JSR return remains available to the inline helper. */
static inline bool gr_low_jp_48a8_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 static const uint8_t setup[]={0xa9,8,0x20,0xfb,0x44,0x4c,0x20,0xb9};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || !b || !b->bound ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[7]!=0 ||
    !gr_code(b,0x21efu,outer,sizeof outer) || !gr_word(b,0x21e7u,0x48feu) ||
    !gr_word(b,0x21eau,0x4621u) || !lus_eq(b,0x21ecu,0x6au) ||
    !gr_word(b,0x21edu,0xdb84u) ||
    !gr_code(b,0x48fcu,(const uint8_t[]){0x20,0xa8,0x48},3) ||
    !gr_code(b,0x48a8u,setup,sizeof setup) ||
    !gr_code(b,0x44fbu,map,sizeof map)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=0x48a8u && c.pc<=0x48adu) {
  if(c.sp!=0xe6u) return false;
  switch(c.pc) {
  case 0x48a8: c.a=8; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x48aa: if(!gr_jsr(b,&c,0x44fbu)) return false; n=7; break;
  case 0x48ad: if(b->mpr[5]!=0x70u) return false; c.pc=0xb920u; n=4; break;
  default: return false;
  }
 } else {
  unsigned off=(uint16_t)(c.pc-0x44fbu);
  unsigned depth=off==0u || off==9u?0u:off==1u || off==8u?1u:2u;
  if(c.sp!=(uint8_t)(0xe4u-depth) ||
     !gr_word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+1u)),0x48acu))
   return false;
  switch(off) {
  case 0: if(!gr_push(b,&c,(uint8_t)(c.p|0x10u))) return false;
   ++c.pc; n=3; break;
  case 1: if(!gr_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: if(!lus_r(b,0x2000u,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!gr_pop(b,&c,&c.a)) return false; gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!gr_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u;
   ++c.pc; n=4; break;
  case 9: if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
    (lo|((unsigned)hi<<8))!=0x48acu) return false;
   c.pc=0x48adu; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

/* The bitmap dispatcher restores the original X before entering the
 * generated low-JP draw stub. Keep the saved X and far frame distinct. */
static inline bool gr_low_jp_4904_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xfa,0xda,0x30,0x09,0x20,0xdf,0xc1};
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_jp_48_bitmap_frame(b) ||
    !gr_word(b,0x21ea,0x4621) ||
    !(gr_word(b,0x2003,0x4904) ||
      ((cpu->pc==0x4911u || cpu->pc==0x4912u) && gr_word(b,0x2003,0x4911))) ||
    !gr_code(b,0x4904,code,sizeof code) ||
    !gr_code(b,0x4911,(const uint8_t[]){0xfa,0x60},2) ||
    !gr_code(b,0xc1df,(const uint8_t[]){0x20,0x81,0x59,0x20,0x9e,0xc3},6))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if(c.sp!=((c.pc==0x4905u || c.pc==0x4912u)?0xe9u:0xe8u)) return false;
 switch(c.pc) {
 case 0x4904: case 0x4911:
  if(!gr_pop(b,&c,&c.x)) return false;
  gr_nz(&c,c.x); ++c.pc; n=4; break;
 case 0x4905:
  if(!gr_push(b,&c,c.x)) return false;
  ++c.pc; n=3; break;
 case 0x4906:
  if(c.p&0x80u) { c.pc=0x4911; n=4; }
  else { c.pc=0x4908; n=2; } break;
 case 0x4908:
  if(!gr_jsr(b,&c,0xc1df)) return false;
  n=7; break;
 case 0x4912:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0x4621u) return false;
  c.pc=0x4622; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* $DBAA calls the bank-$6A object path directly. The two
 * branches end at distinct source-owned call boundaries. */
static inline bool gr_low_jp_c64e_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0xad,0xf9,0x2d,0xf0,0x14,0xa9,0x05,0x8d,0x09,0x2e,
  0x20,0xdd,0x45,0xac,0x0a,0x20,0xac,0xca,0x62,0x20,
  0xdd,0x45,0x50,0x72,0x60,0xa6,0xdb,0xca,0x20,0x60,0x5b};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xecu ||
    !gr_low_jp_return_outer(b) || b->mpr[5]!=0x70u ||
    !gr_word(b,0x21edu,0xdbacu) ||
    !gr_code(b,0xdbaau,(const uint8_t[]){0x20,0x4e,0xc6},3) ||
    !gr_code(b,0xc64eu,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xc64e:
  if(!lus_r(b,0x2df9u,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xc651:
  c.pc=(c.p&2u)?0xc667u:0xc653u; n=(c.p&2u)?4:2; break;
 case 0xc653: c.a=5; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xc655:
  if(!lus_w(b,0x2e09u,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0xc667:
  if(!lus_r(b,0x20dbu,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xc669: --c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The low bitmap calls $5BE4 with its local $5B60 return above
 * the saved far frames. The first lookup can call decode or project. */
static inline bool gr_low_jp_5be4_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t wrap[]={0x20,0xc6,0x5b,0xc9,0xff,0xd0,0x01,0x60,
  0x85,0x8a,0xa5,0x8a,0xc9,0x00,0xd0,0x08,0x18,0x65,0x3f,0x85,0x8a,
  0x4c,0x70,0x5c,0xc9,0x04,0xd0,0x1f,0x20,0xbb,0x52};
 static const uint8_t sub[]={0xa5,0x36,0xc9,0xff,0xd0,0x04,0xa5,0x37,
  0xc9,0xff,0xf0,0x0f,0x20,0xef,0x53,0xc9,0xff,0xf0,0x08,
  0x20,0x34,0x54,0xa0,0x00,0xb1,0x14,0x60,0xa9,0xff,0x60};
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
  b->mpr[5]!=0x70u || !gr_low_jp_return_outer(b) ||
  !gr_word(b,0x21ebu,0xc66cu) || !gr_word(b,0x21edu,0xdbacu) ||
  !gr_code(b,0x5be4,wrap,sizeof wrap) || !gr_code(b,0x5bc6,sub,sizeof sub) ||
  !gr_code(b,0x5b7c,(const uint8_t[]){0x20,0xe4,0x5b},3) ||
  !gr_code(b,0xc66a,(const uint8_t[]){0x20,0x60,0x5b},3)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0;
 bool wrapper=(c.pc>=0x5be4u && c.pc<=0x5c00u) ||
  c.pc==0x5c70u || c.pc==0x5c72u;
 if(wrapper) {
  if(c.sp!=0xe7u || !gr_word(b,0x21e8u,0x5b7eu)) return false;
  switch(c.pc) {
  case 0x5be4: if(!gr_jsr(b,&c,0x5bc6u)) return false; n=7; break;
  case 0x5be7: case 0x5bf0: case 0x5bfc: {
   uint8_t v=c.pc==0x5be7u?0xffu:c.pc==0x5bf0u?0u:4u;
   c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); gr_nz(&c,(uint8_t)(c.a-v));
   c.pc+=2; n=2; break;
  }
  case 0x5be9: case 0x5bf2: case 0x5bfe:
   if(!(c.p&2u)) { c.pc=c.pc==0x5be9u?0x5becu:c.pc==0x5bf2u?0x5bfcu:0x5c1fu; n=4; }
   else { c.pc+=2; n=2; } break;
  case 0x5beb: case 0x5c72: {
   uint8_t lo,hi;
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=0x5b7eu)
    return false;
   c.pc=0x5b7fu; n=7; break;
  }
  case 0x5bec: case 0x5bf7:
   if(!lus_w(b,0x208au,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0x5bee: case 0x5c70:
   if(!lus_r(b,0x208au,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0x5bf4: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x5bf5: {
   uint8_t v; if(!lus_r(b,0x203fu,&v)) return false;
   unsigned sum=c.a+v+(c.p&1u); uint8_t old=c.a; c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 0x5bf9: c.pc=0x5c70u; n=4; break;
  case 0x5c00: if(!gr_jsr(b,&c,0x52bbu)) return false; n=7; break;
  default: return false;
  }
  if((c.pc==0x5c70u || c.pc==0x5c72u) &&
     !gr_code(b,0x5c70u,(const uint8_t[]){0xa5,0x8a,0x60},3)) return false;
 } else {
  if(c.sp!=0xe5u || !gr_word(b,0x21e6u,0x5be6u) ||
   !gr_word(b,0x21e8u,0x5b7eu)) return false;
  switch(c.pc) {
  case 0x5bc6: case 0x5bcc:
   if(!lus_r(b,c.pc==0x5bc6u?0x2036u:0x2037u,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0x5bc8: case 0x5bce:
   c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu)); gr_nz(&c,(uint8_t)(c.a-0xffu));
   c.pc+=2; n=2; break;
  case 0x5bca:
   if(!(c.p&2u)) { c.pc=0x5bd0u; n=4; }
   else { c.pc+=2; n=2; } break;
  case 0x5bd0:
   if(c.p&2u) { c.pc=0x5be1u; n=4; }
   else { c.pc+=2; n=2; } break;
  case 0x5bd2: if(!gr_jsr(b,&c,0x53efu)) return false; n=7; break;
  case 0x5bd5:
   c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu)); gr_nz(&c,(uint8_t)(c.a-0xffu));
   c.pc+=2; n=2; break;
  case 0x5bd7:
   if(c.p&2u) { c.pc=0x5be1u; n=4; }
   else { c.pc+=2; n=2; } break;
  case 0x5bd9: if(!gr_jsr(b,&c,0x5434u)) return false; n=7; break;
  case 0x5bdc: c.y=0; gr_nz(&c,c.y); c.pc+=2; n=2; break;
  case 0x5bde: {
   uint8_t lo,hi;
   if(!lus_r(b,0x2014u,&lo) || !lus_r(b,0x2015u,&hi) ||
      !lus_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=7; break;
  }
  case 0x5be0: case 0x5be3: {
   uint8_t lo,hi;
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=0x5be6u)
    return false;
   c.pc=0x5be7u; n=7; break;
  }
  case 0x5be1: c.a=0xff; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
/* The low bitmap's type/project calls retain the saved X and the
 * $5B60 caller below the wrapper return. */
static inline bool gr_low_jp_5bd2_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 bool decode=c && c->pc==0x53efu, project=c && c->pc==0x5434u;
 return (decode || project) && c->sp==0xe3u && b && b->mpr[5]==0x70u &&
  gr_low_jp_return_outer(b) && gr_word(b,0x21e4u,decode?0x5bd4u:0x5bdbu) &&
  gr_word(b,0x21e6u,0x5be6u) && gr_word(b,0x21e8u,0x5b7eu) &&
  gr_word(b,0x21ebu,0xc66cu) && gr_word(b,0x21edu,0xdbacu) &&
  gr_code(b,0x5bd2u,(const uint8_t[]){0x20,0xef,0x53,0xc9,0xff,0xf0,0x08,0x20,0x34,0x54},10) &&
  gr_code(b,0x5be4u,(const uint8_t[]){0x20,0xc6,0x5b},3) &&
  gr_code(b,0x5b7cu,(const uint8_t[]){0x20,0xe4,0x5b},3);
}
/* The second decode/project calls follow the $5BE4 return with
 * both the bitmap result and the caller's X saved on the stack. */
static inline bool gr_low_jp_5b80_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 bool decode=c && c->pc==0x53efu, project=c && c->pc==0x5434u;
 return (decode || project) && c->sp==0xe6u && b && b->mpr[5]==0x70u &&
  gr_low_jp_return_outer(b) && gr_word(b,0x21e7u,decode?0x5b82u:0x5b85u) &&
  gr_word(b,0x21ebu,0xc66cu) && gr_word(b,0x21edu,0xdbacu) &&
  gr_code(b,0x5b7cu,(const uint8_t[]){0x20,0xe4,0x5b,0x48,0x20,0xef,0x53,
   0x20,0x34,0x54,0x68,0x80,0x02,0xa9,0xff,0xfa,0x60},17) &&
  gr_code(b,0xc66au,(const uint8_t[]){0x20,0x60,0x5b},3);
}
/* $C66D resumes after the low bitmap's $5B60 return. */
static inline bool gr_low_jp_c66d_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa9,0x00,0x8d,0x09,0x2e,0x20,0x0c,0x51,
  0x85,0x8a,0xa5,0x8a,0xc9,0x09,0xd0,0x08,0xa9,0x04,0x8d,0x09,0x2e,
  0x4c,0x99,0xc6,0xc9,0x07,0xd0,0x08,0xa9,0x02,0x8d,0x09,0x2e,
  0x4c,0x99,0xc6,0xa9,0xff,0x85,0x36,0xa9,0xff,0x85,0x37};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xecu ||
    !gr_low_jp_return_outer(b) || b->mpr[5]!=0x70u ||
    !gr_word(b,0x21edu,0xdbacu) ||
    !gr_code(b,0xc66a,(const uint8_t[]){0x20,0x60,0x5b},3) ||
    !gr_code(b,0xc66d,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xc66d: c.a=0; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xc66f: case 0xc67f: case 0xc68b:
  if(!lus_w(b,0x2e09u,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0xc672: if(!gr_jsr(b,&c,0x510cu)) return false; n=7; break;
 case 0xc675: case 0xc693: case 0xc697:
  if(!lus_w(b,c.pc==0xc675u?0x208au:c.pc==0xc693u?0x2036u:0x2037u,c.a))
   return false;
  c.pc+=2; n=4; break;
 case 0xc677: if(!lus_r(b,0x208au,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xc679: case 0xc685: {
  uint8_t v=c.pc==0xc679u?9u:7u;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); gr_nz(&c,(uint8_t)(c.a-v));
  c.pc+=2; n=2; break;
 }
 case 0xc67b: case 0xc687:
  if(!(c.p&2u)) { c.pc=c.pc==0xc67bu?0xc685u:0xc691u; n=4; }
  else { c.pc+=2; n=2; } break;
 case 0xc67d: case 0xc689: case 0xc691: case 0xc695:
  c.a=c.pc==0xc67du?4u:c.pc==0xc689u?2u:0xffu;
  gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xc682: case 0xc68e: c.pc=0xc699u; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The bitmap result selects either the normal transfer or the empty tile.
 * The following JSR is handed to its own owner after the real frame is pushed. */
static inline bool gr_low_jp_c699_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t test[]={0xa5,0x36,0xc9,0xff,0xd0,0x11,
  0xa5,0x37,0xc9,0xff,0xd0,0x0b,0x20,0xac,0xca};
 static const uint8_t empty[]={0xa9,0x00,0x20,0x7e,0xc3,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xecu ||
    !gr_low_jp_return_outer(b) || b->mpr[5]!=0x70u ||
    !gr_word(b,0x21edu,0xdbacu) ||
    !gr_code(b,0xc699u,test,sizeof test) ||
    !gr_code(b,0xc6b0u,empty,sizeof empty)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xc699: case 0xc69f:
  if(!lus_r(b,c.pc==0xc699u?0x2036u:0x2037u,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xc69b: case 0xc6a1:
  c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu)); gr_nz(&c,(uint8_t)(c.a-0xffu));
  c.pc+=2; n=2; break;
 case 0xc69d: case 0xc6a3:
  if(!(c.p&2u)) { c.pc=0xc6b0u; n=4; } else { c.pc+=2; n=2; } break;
 case 0xc6b0: c.a=0; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xc6a5: case 0xc6b2:
  if(!gr_jsr(b,&c,c.pc==0xc6a5u?0xcaacu:0xc37eu)) return false;
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* Bank $6D's $D765 entry clears the matching display records. The
 * enclosing far call retains the adjusted $CAB0 and $C6A7 returns. */
static inline bool gr_low_jp_d765_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t frame[]={0x21,0x46,0x6a,0xb0,0xca,0xa7,0xc6,0xac,0xdb,
  0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 static const uint8_t code[]={0x85,0x8a,0xa2,0x3f,0xbd,0xba,0x2e,0x29,0xfe,
  0xc5,0x8a,0xd0,0x0b,0xa9,0xff,0x9e,0xba,0x2e,0x9d,0x3a,0x2e,
  0x9d,0x7a,0x2e,0xca,0x10,0xe9,0x60,0xa9,0x18,0x80,0xe0};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xe5u ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x6d || b->mpr[7]!=0 ||
    !gr_code(b,0x21e6u,frame,sizeof frame) ||
    !gr_code(b,0xd749u,code,sizeof code))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xd765: c.a=0x18; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd767: c.pc=0xd749; n=4; break;
 case 0xd749: if(!lus_w(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
 case 0xd74b: c.x=0x3f; gr_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xd74d:
  if(!lus_r(b,(uint16_t)(0x2ebau+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xd750: c.a&=0xfe; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd752:
  if(!lus_r(b,0x208a,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); gr_nz(&c,(uint8_t)(c.a-v));
  c.pc+=2; n=4; break;
 case 0xd754: if(!(c.p&2u)) { c.pc=0xd761; n=4; } else { c.pc+=2; n=2; } break;
 case 0xd756: c.a=0xff; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd758: case 0xd75b: case 0xd75e: {
  uint16_t a=(uint16_t)((c.pc==0xd758u?0x2ebau:c.pc==0xd75bu?0x2e3au:0x2e7au)+c.x);
  if(!lus_w(b,a,c.pc==0xd758u?0:c.a)) return false;
  c.pc+=3; n=5; break;
 }
 case 0xd761: --c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xd762:
  if(!(c.p&0x80u)) { c.pc=0xd74d; n=4; } else { c.pc+=2; n=2; } break;
 case 0xd764: {
  uint8_t lo,hi;
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=0x4621u)
   return false;
  c.pc=0x4622; n=7; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_low_us_d765_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t frame[]={0x27,0x46,0x6a,0xc3,0xca,0xba,0xc6,0xbf,0xdb,
  0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t code[]={0x85,0x8a,0xa2,0x3f,0xbd,0xbb,0x2e,0x29,0xfe,
  0xc5,0x8a,0xd0,0x0b,0xa9,0xff,0x9e,0xbb,0x2e,0x9d,0x3b,0x2e,
  0x9d,0x7b,0x2e,0xca,0x10,0xe9,0x60,0xa9,0x18,0x80,0xe0};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xe5u ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x6d || b->mpr[7]!=0 ||
    !gr_code(b,0x21e6u,frame,sizeof frame) ||
    !gr_code(b,0xd749u,code,sizeof code))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xd765: c.a=0x18; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd767: c.pc=0xd749; n=4; break;
 case 0xd749: if(!lus_w(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
 case 0xd74b: c.x=0x3f; gr_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xd74d:
  if(!lus_r(b,(uint16_t)(0x2ebbu+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xd750: c.a&=0xfe; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd752:
  if(!lus_r(b,0x208a,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); gr_nz(&c,(uint8_t)(c.a-v));
  c.pc+=2; n=4; break;
 case 0xd754: if(!(c.p&2u)) { c.pc=0xd761; n=4; } else { c.pc+=2; n=2; } break;
 case 0xd756: c.a=0xff; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd758: case 0xd75b: case 0xd75e: {
  uint16_t a=(uint16_t)((c.pc==0xd758u?0x2ebbu:c.pc==0xd75bu?0x2e3bu:0x2e7bu)+c.x);
  if(!lus_w(b,a,c.pc==0xd758u?0:c.a)) return false;
  c.pc+=3; n=5; break;
 }
 case 0xd761: --c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xd762:
  if(!(c.p&0x80u)) { c.pc=0xd74d; n=4; } else { c.pc+=2; n=2; } break;
 case 0xd764: {
  uint8_t lo,hi;
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=0x4627u)
   return false;
  c.pc=0x4628; n=7; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The second selected tile far call enters $D221. Its nested $46F9
 * scan retains the original mapper and return frames. */
static inline bool gr_low_jp_d221_outer(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t frame[]={0x21,0x46,0x6a,0xb5,0xca,0xa7,0xc6,0xac,0xdb,
  0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,
  0x04,0x42,0x3f,0x40};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[5]==0x70 && b->mpr[6]==0x6b && b->mpr[7]==0 &&
  gr_code(b,0x21e6,frame,sizeof frame);
}
static inline bool gr_low_jp_d221_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t head[]={0xa9,0x80,0x44,0x2b};
 static const uint8_t tail[]={0x82,0x4c,0xf9,0x46,0x48,0xa9,0x92,0x85,
  0x8a,0xa9,0x79,0x85,0x8b,0x68,0x48,0x44,0xef,0xa9,0x53,0x85,
  0x8a,0xa9,0x79,0x85,0x8b,0xa2,0x02,0x68,0x4c,0xd2,0x46};
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_low_jp_d221_outer(b) ||
    !gr_code(b,0xd221,head,sizeof head) || !gr_code(b,0xd24c,tail,sizeof tail))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 if(c.pc==0x46d2u) {
  static const uint8_t stz[]={0x64,0x8d};
  bool first=c.sp==0xe3u && gr_word(b,0x21e4u,0xd224u);
  bool second=c.sp==0xe2u && gr_word(b,0x21e3u,0xd236u) &&
      lus_r(b,0x21e5u,&v) && v==0x80;
  if((!first && !second) ||
     !gr_code(b,0x46d2u,stz,sizeof stz) || !lus_w(b,0x208du,0)) return false;
  c.pc=0x46d4u; *cpu=c; *cycles=4; return true;
 }
 /* The first direct scan returns here with the saved $80 still to push.
  * The next JSR enters the same scan with a different return frame. */
 static const uint8_t next[]={0xa9,0x80,0x48,0xa9,0x7d,0x85,0x8a,
  0xa9,0x79,0x85,0x8b,0xa2,0x06,0x68,0x48,0x20,0xd2,0x46};
 if(c.pc>=0xd225u && c.pc<=0xd234u) {
  if(!gr_code(b,0xd225u,next,sizeof next)) return false;
  bool before=c.pc==0xd225u || c.pc==0xd227u || c.pc==0xd233u;
  if(c.sp!=(before?0xe5u:0xe4u) ||
     (!before && (!lus_r(b,0x21e5u,&v) || v!=0x80u))) return false;
  switch(c.pc) {
  case 0xd225: case 0xd228: case 0xd22c:
   c.a=c.pc==0xd225u?0x80u:c.pc==0xd228u?0x7du:0x79u;
   gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xd22a: case 0xd22e:
   if(!lus_w(b,c.pc==0xd22au?0x208au:0x208bu,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xd227: case 0xd233:
   if(!gr_push(b,&c,c.a)) return false;
   ++c.pc; n=3; break;
  case 0xd230: c.x=6; gr_nz(&c,c.x); c.pc+=2; n=2; break;
  case 0xd232:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 0xd234:
   if(!gr_jsr(b,&c,0x46d2u)) return false;
   n=7; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* The second scan returns to $D237. The following BSR wraps the
  * $46F9 scan, then the final JMP enters it with the outer far return. */
 static const uint8_t tail2[]={0xa9,0x4d,0x85,0x8a,0xa9,0x79,0x85,0x8b,
  0x68,0x48,0x44,0x09,0xa9,0x68,0x85,0x8a,0xa9,0x79,0x85,0x8b,0x68};
 if(c.pc>=0xd237u && c.pc<=0xd24bu) {
  if(!gr_code(b,0xd237u,tail2,sizeof tail2)) return false;
  bool saved=c.pc!=0xd23fu && c.pc!=0xd240u;
  bool returned=c.pc>=0xd243u;
  uint8_t expected=c.pc==0xd240u?0xe5u:0xe4u;
  if(c.sp!=expected || (saved && (!lus_r(b,0x21e5u,&v) || v!=0x80u)) ||
      !gr_word(b,0x21e3u,returned?0xd242u:0xd236u)) return false;
  switch(c.pc) {
  case 0xd237: case 0xd23b: case 0xd243: case 0xd247:
   c.a=c.pc==0xd237u?0x4du:c.pc==0xd243u?0x68u:0x79u;
   gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xd239: case 0xd23d: case 0xd245: case 0xd249:
   if(!lus_w(b,(c.pc==0xd239u || c.pc==0xd245u)?0x208au:0x208bu,c.a))
    return false;
   c.pc+=2; n=4; break;
  case 0xd23f: case 0xd24b:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 0xd240:
   if(!gr_push(b,&c,c.a)) return false;
   ++c.pc; n=3; break;
  case 0xd241:
   if(!gr_push(b,&c,0xd2u) || !gr_push(b,&c,0x42u)) return false;
   c.pc=0xd24cu; n=8; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 if((c.pc==0xd24cu || c.pc==0xd24du) && (c.sp==0xe2u || c.sp==0xe5u)) {
  bool inner=c.sp==0xe2u;
  if((inner && (!gr_word(b,0x21e3u,0xd242u) || !lus_r(b,0x21e5u,&v) || v!=0x80u)) ||
     (!inner && !gr_word(b,0x21e6u,0x4621u))) return false;
  if(c.pc==0xd24cu) { c.x=0; ++c.pc; n=2; }
  else { c.pc=0x46f9u; n=4; }
  *cpu=c; *cycles=n; return true;
 }
 unsigned depth;
 switch(c.pc) {
 case 0xd221: case 0xd223: depth=0; break;
 case 0xd250: depth=2; break;
 case 0xd251: case 0xd253: case 0xd255: case 0xd257: case 0xd259: depth=3; break;
 case 0xd25a: depth=2; break;
 case 0xd25b: depth=3; break;
 case 0xd24c: case 0xd24d: depth=5; break;
 case 0xd25d: case 0xd25f: case 0xd261: case 0xd263: case 0xd265: case 0xd267:
  depth=3; break;
 case 0xd268: depth=2; break;
 default: return false;
 }
 if(c.sp!=(uint8_t)(0xe5u-depth) ||
    (depth>=2u && !gr_word(b,0x21e4,0xd224u)) ||
    (depth>=3u && (!lus_r(b,0x21e3,&v) || v!=0x80)) ||
    (depth==5u && !gr_word(b,0x21e1,0xd25cu))) return false;
 switch(c.pc) {
 case 0xd221: c.a=0x80; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd223: case 0xd25b: {
  uint16_t raw=(uint16_t)(c.pc+1u);
  if(!gr_push(b,&c,(uint8_t)(raw>>8)) || !gr_push(b,&c,(uint8_t)raw)) return false;
  c.pc=c.pc==0xd223u?0xd250u:0xd24cu; n=8; break;
 }
 case 0xd24c: c.x=0; ++c.pc; n=2; break;
 case 0xd24d: c.pc=0x46f9; n=4; break;
 case 0xd250: case 0xd25a:
  if(!gr_push(b,&c,c.a)) return false;
  ++c.pc; n=3; break;
 case 0xd251: case 0xd255: case 0xd25d: case 0xd261:
  c.a=c.pc==0xd251u?0x92u:c.pc==0xd25du?0x53u:0x79u;
  gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd253: case 0xd257: case 0xd25f: case 0xd263:
  if(!lus_w(b,(c.pc==0xd253u || c.pc==0xd25fu)?0x208au:0x208bu,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xd259: case 0xd267:
  if(!gr_pop(b,&c,&c.a)) return false;
  gr_nz(&c,c.a); ++c.pc; n=4; break;
 case 0xd265: c.x=2; gr_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xd268: c.pc=0x46d2; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_low_us_d22f_outer(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t frame[]={0x27,0x46,0x6a,0xc8,0xca,0xba,0xc6,0xbf,0xdb,
  0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[5]==0x70 && b->mpr[6]==0x6b && b->mpr[7]==0 &&
  gr_code(b,0x21e6,frame,sizeof frame);
}
static inline bool gr_low_us_d22f_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t head[]={0xa9,0x80,0x44,0x2b};
 static const uint8_t tail[]={0x82,0x4c,0xff,0x46,0x48,0xa9,0xa0,0x85,
  0x8a,0xa9,0x79,0x85,0x8b,0x68,0x48,0x44,0xef,0xa9,0x61,0x85,
  0x8a,0xa9,0x79,0x85,0x8b,0xa2,0x02,0x68,0x4c,0xd8,0x46};
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_low_us_d22f_outer(b) ||
    !gr_code(b,0xd22f,head,sizeof head) || !gr_code(b,0xd25a,tail,sizeof tail))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 if(c.pc==0x46d8u) {
  static const uint8_t stz[]={0x64,0x8d};
  bool first=c.sp==0xe3u && gr_word(b,0x21e4u,0xd232u);
  bool second=c.sp==0xe2u && gr_word(b,0x21e3u,0xd244u) &&
      lus_r(b,0x21e5u,&v) && v==0x80;
  if((!first && !second) ||
     !gr_code(b,0x46d8u,stz,sizeof stz) || !lus_w(b,0x208du,0)) return false;
  c.pc=0x46dau; *cpu=c; *cycles=4; return true;
 }
 /* The first direct scan returns here with the saved $80 still to push.
  * The next JSR enters the same scan with a different return frame. */
 static const uint8_t next[]={0xa9,0x80,0x48,0xa9,0x8b,0x85,0x8a,
  0xa9,0x79,0x85,0x8b,0xa2,0x06,0x68,0x48,0x20,0xd8,0x46};
 if(c.pc>=0xd233u && c.pc<=0xd242u) {
  if(!gr_code(b,0xd233u,next,sizeof next)) return false;
  bool before=c.pc==0xd233u || c.pc==0xd235u || c.pc==0xd241u;
  if(c.sp!=(before?0xe5u:0xe4u) ||
     (!before && (!lus_r(b,0x21e5u,&v) || v!=0x80u))) return false;
  switch(c.pc) {
  case 0xd233: case 0xd236: case 0xd23a:
   c.a=c.pc==0xd233u?0x80u:c.pc==0xd236u?0x8bu:0x79u;
   gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xd238: case 0xd23c:
   if(!lus_w(b,c.pc==0xd238u?0x208au:0x208bu,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xd235: case 0xd241:
   if(!gr_push(b,&c,c.a)) return false;
   ++c.pc; n=3; break;
  case 0xd23e: c.x=6; gr_nz(&c,c.x); c.pc+=2; n=2; break;
  case 0xd240:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 0xd242:
   if(!gr_jsr(b,&c,0x46d8u)) return false;
   n=7; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* The second scan returns to $D237. The following BSR wraps the
  * $46F9 scan, then the final JMP enters it with the outer far return. */
 static const uint8_t tail2[]={0xa9,0x5b,0x85,0x8a,0xa9,0x79,0x85,0x8b,
  0x68,0x48,0x44,0x09,0xa9,0x76,0x85,0x8a,0xa9,0x79,0x85,0x8b,0x68};
 if(c.pc>=0xd245u && c.pc<=0xd259u) {
  if(!gr_code(b,0xd245u,tail2,sizeof tail2)) return false;
  bool saved=c.pc!=0xd24du && c.pc!=0xd24eu;
  bool returned=c.pc>=0xd251u;
  uint8_t expected=c.pc==0xd24eu?0xe5u:0xe4u;
  if(c.sp!=expected || (saved && (!lus_r(b,0x21e5u,&v) || v!=0x80u)) ||
      !gr_word(b,0x21e3u,returned?0xd250u:0xd244u)) return false;
  switch(c.pc) {
  case 0xd245: case 0xd249: case 0xd251: case 0xd255:
   c.a=c.pc==0xd245u?0x5bu:c.pc==0xd251u?0x76u:0x79u;
   gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xd247: case 0xd24b: case 0xd253: case 0xd257:
   if(!lus_w(b,(c.pc==0xd247u || c.pc==0xd253u)?0x208au:0x208bu,c.a))
    return false;
   c.pc+=2; n=4; break;
  case 0xd24d: case 0xd259:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 0xd24e:
   if(!gr_push(b,&c,c.a)) return false;
   ++c.pc; n=3; break;
  case 0xd24f:
   if(!gr_push(b,&c,0xd2u) || !gr_push(b,&c,0x50u)) return false;
   c.pc=0xd25au; n=8; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 if((c.pc==0xd25au || c.pc==0xd25bu) && (c.sp==0xe2u || c.sp==0xe5u)) {
  bool inner=c.sp==0xe2u;
  if((inner && (!gr_word(b,0x21e3u,0xd250u) || !lus_r(b,0x21e5u,&v) || v!=0x80u)) ||
     (!inner && !gr_word(b,0x21e6u,0x4627u))) return false;
  if(c.pc==0xd25au) { c.x=0; ++c.pc; n=2; }
  else { c.pc=0x46ffu; n=4; }
  *cpu=c; *cycles=n; return true;
 }
 unsigned depth;
 switch(c.pc) {
 case 0xd22f: case 0xd231: depth=0; break;
 case 0xd25e: depth=2; break;
 case 0xd25f: case 0xd261: case 0xd263: case 0xd265: case 0xd267: depth=3; break;
 case 0xd268: depth=2; break;
 case 0xd269: depth=3; break;
 case 0xd25a: case 0xd25b: depth=5; break;
 case 0xd26b: case 0xd26d: case 0xd26f: case 0xd271: case 0xd273: case 0xd275:
  depth=3; break;
 case 0xd276: depth=2; break;
 default: return false;
 }
 if(c.sp!=(uint8_t)(0xe5u-depth) ||
    (depth>=2u && !gr_word(b,0x21e4,0xd232u)) ||
    (depth>=3u && (!lus_r(b,0x21e3,&v) || v!=0x80)) ||
    (depth==5u && !gr_word(b,0x21e1,0xd26au))) return false;
 switch(c.pc) {
 case 0xd22f: c.a=0x80; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd231: case 0xd269: {
  uint16_t raw=(uint16_t)(c.pc+1u);
  if(!gr_push(b,&c,(uint8_t)(raw>>8)) || !gr_push(b,&c,(uint8_t)raw)) return false;
  c.pc=c.pc==0xd231u?0xd25eu:0xd25au; n=8; break;
 }
 case 0xd25a: c.x=0; ++c.pc; n=2; break;
 case 0xd25b: c.pc=0x46ff; n=4; break;
 case 0xd25e: case 0xd268:
  if(!gr_push(b,&c,c.a)) return false;
  ++c.pc; n=3; break;
 case 0xd25f: case 0xd263: case 0xd26b: case 0xd26f:
  c.a=c.pc==0xd25fu?0xa0u:c.pc==0xd26bu?0x61u:0x79u;
  gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd261: case 0xd265: case 0xd26d: case 0xd271:
  if(!lus_w(b,(c.pc==0xd261u || c.pc==0xd26du)?0x208au:0x208bu,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xd267: case 0xd275:
  if(!gr_pop(b,&c,&c.a)) return false;
  gr_nz(&c,c.a); ++c.pc; n=4; break;
 case 0xd273: c.x=2; gr_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xd276: c.pc=0x46d8; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The selected second tile returns to the counter and VBlank wait.
 * The outer far frame remains live after the mapper frame is consumed. */
/* The US nested far call resumes at $CAC9 with its $C6BA return
 * above the retained $DBBF caller frame. */
/* The second US counter retains the $DBBF caller after $CACF returns. */
static inline bool gr_low_us_c6bb_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t code[]={0xee,0x26,0x29,0x20,0x50,0xc6,0x80,0x05,
  0xa9,0x00,0x20,0x80,0xc3,0x60};
 static const uint8_t sub[]={0x20,0x2c,0xc1,0xa6,0xdb,0xca,0x20,0xe3,0x45};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[6]!=0x6au || b->mpr[5]!=0x70u ||
    !gr_code(b,0x21efu,outer,sizeof outer) || !gr_word(b,0x21edu,0xdbbfu) ||
    !gr_code(b,0xc6bbu,code,sizeof code) || !gr_code(b,0xc650u,sub,sizeof sub))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0xc6bb:
  if(c.sp!=0xecu || !lus_r(b,0x2926u,&v)) return false;
  ++v; if(!lus_w(b,0x2926u,v)) return false;
  gr_nz(&c,v); c.pc+=3; n=7; break;
 case 0xc6be:
  if(c.sp!=0xecu || !gr_jsr(b,&c,0xc650u)) return false;
  n=7; break;
 case 0xc650:
  if(c.sp!=0xeau || !gr_word(b,0x21ebu,0xc6c0u) ||
     !gr_jsr(b,&c,0xc12cu)) return false;
  n=7; break;
 case 0xc6c1:
  if(c.sp!=0xecu) return false;
  c.pc=0xc6c8u; n=4; break;
 case 0xc6c8:
  if(c.sp!=0xecu || !gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0xdbbfu) return false;
  c.pc=0xdbc0u; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_low_us_cac9_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t code[]={0xee,0x26,0x29,0x20,0x2c,0x45,0x60};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeau ||
    b->mpr[6]!=0x6au || b->mpr[5]!=0x70u ||
    !gr_code(b,0x21efu,outer,sizeof outer) ||
    !gr_word(b,0x21ebu,0xc6bau) || !gr_word(b,0x21edu,0xdbbfu) ||
    !gr_code(b,0xcac9u,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0xcac9:
  if(!lus_r(b,0x2926u,&v)) return false;
  ++v; if(!lus_w(b,0x2926u,v)) return false;
  gr_nz(&c,v); c.pc+=3; n=7; break;
 case 0xcacc:
  if(!gr_jsr(b,&c,0x452cu)) return false;
  n=7; break;
 case 0xcacf:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0xc6bau) return false;
  c.pc=0xc6bbu; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_low_jp_cab6_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xee,0x26,0x29,0x20,0x26,0x45,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeau ||
    !gr_low_jp_return_outer(b) || b->mpr[5]!=0x70u ||
    !gr_word(b,0x21ebu,0xc6a7u) || !gr_word(b,0x21edu,0xdbacu) ||
    !gr_code(b,0xcab6u,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; uint8_t v; unsigned n;
 switch(c.pc) {
 case 0xcab6:
  if(!lus_r(b,0x2926u,&v)) return false;
  ++v; if(!lus_w(b,0x2926u,v)) return false;
  gr_nz(&c,v); c.pc+=3; n=7; break;
 case 0xcab9:
  if(!gr_jsr(b,&c,0x4526u)) return false;
  n=7; break;
 case 0xcabc: {
  uint8_t lo,hi;
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=0xc6a7u)
   return false;
  c.pc=0xc6a8u; n=7; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* After the display wait, the enclosing far call returns to this counter
 * and its local $C63D call. The callee has a distinct caller frame. */
static inline bool gr_low_jp_after_wait_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xee,0x26,0x29,0x20,0x3d,0xc6};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xecu ||
    !gr_low_jp_return_outer(b) || b->mpr[5]!=0x70u ||
    !gr_word(b,0x21edu,0xdbacu) ||
    !gr_code(b,0xc6a8u,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xc6a8u:
  if(!lus_r(b,0x2926u,&v)) return false;
  ++v; if(!lus_w(b,0x2926u,v)) return false;
  gr_nz(&c,v); c.pc+=3; n=7; break;
 case 0xc6abu:
  if(!gr_jsr(b,&c,0xc63du)) return false;
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The display-wait caller invokes $C63D directly. Its $C12C inline
 * gateway retains the $C6AD return above the enclosing far frame. */
static inline bool gr_low_jp_after_wait_call_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_low_jp_return_outer(b) ||
    b->mpr[5]!=0x70u || !gr_word(b,0x21edu,0xdbacu) ||
    !gr_word(b,0x21ebu,0xc6adu) ||
    !gr_code(b,0xc6abu,(const uint8_t[]){0x20,0x3d,0xc6},3) ||
    !gr_code(b,0xc63du,(const uint8_t[]){0x20,0x2c,0xc1},3) ||
    !gr_code(b,0xc12cu,(const uint8_t[]){0x20,0x3a,0x45,0x06},4)) return false;
 TheronV1ColdCpu c=*cpu;
 if(c.pc==0xc63du && c.sp==0xeau) {
  if(!gr_jsr(b,&c,0xc12cu)) return false;
 } else if(c.pc==0xc12cu && c.sp==0xe8u &&
           gr_word(b,0x21e9u,0xc63fu)) {
  if(!gr_jsr(b,&c,0x453au)) return false;
 } else return false;
 *cpu=c; *cycles=7; return true;
}

/* The second $C63D invocation resumes with its enclosing $C6AB and
 * $DBAA returns still on the stack. The far gateway follows $C642. */
static inline bool gr_low_jp_c640_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t code[]={0xa6,0xdb,0xca,0x20,0xdd,0x45,0x1d,0x0b,
  0xa9,0x01,0x8d,0xfa,0x2e,0x60};
 return gr_low_jp_return_outer(b) && b->mpr[5]==0x70u &&
  gr_word(b,0x21ebu,0xc6adu) && gr_word(b,0x21edu,0xdbacu) &&
  gr_code(b,0xc6abu,(const uint8_t[]){0x20,0x3d,0xc6},3) &&
  gr_code(b,0xc63du,(const uint8_t[]){0x20,0x2c,0xc1},3) &&
  gr_code(b,0xc12cu,(const uint8_t[]){0x20,0x3a,0x45,0x06},4) &&
  gr_code(b,0xc640u,code,sizeof code);
}
static inline bool gr_low_jp_c640_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeau ||
    !gr_low_jp_c640_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xc640: if(!lus_r(b,0x20dbu,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xc642: --c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The zero-increment $C643 gateway calls $4B1D in MPR2. Its
 * synthetic reverse return and the saved index remain live during VBlank. */
static inline bool gr_low_jp_4b1d_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t code[]={0xda,0x20,0x26,0x45,0x20,0xbf,0x43,
  0xad,0xfa,0x2e,0xd0,0x16};
 return gr_low_jp_return_outer(b) && b->mpr[5]==0x70u &&
  gr_word(b,0x21e6u,0x4621u) && lus_eq(b,0x21e8u,0x6au) &&
  gr_word(b,0x21e9u,0xc647u) && gr_word(b,0x21ebu,0xc6adu) &&
  gr_word(b,0x21edu,0xdbacu) &&
  gr_code(b,0x4b1du,code,sizeof code) &&
  gr_code(b,0x43bfu,(const uint8_t[]){0xad,0xa1,0x27,0x85,0x07,0x60},6) &&
  gr_code(b,0xc643u,(const uint8_t[]){0x20,0xdd,0x45,0x1d,0x0b},5);
}
static inline bool gr_low_jp_4b1d_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_low_jp_4b1d_frame(b))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 switch(c.pc) {
 case 0x4b1d: if(c.sp!=0xe5u || !gr_push(b,&c,c.x)) return false;
  ++c.pc; n=3; break;
 case 0x4b1e: if(c.sp!=0xe4u || !gr_jsr(b,&c,0x4526u)) return false;
  n=7; break;
 case 0x4b21: if(c.sp!=0xe4u || !gr_jsr(b,&c,0x43bfu)) return false;
  n=7; break;
 case 0x43bf: if(c.sp!=0xe2u || !gr_word(b,0x21e3u,0x4b23u) ||
  !lus_r(b,0x27a1u,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x43c2: if(c.sp!=0xe2u || !gr_word(b,0x21e3u,0x4b23u) ||
  !lus_w(b,0x2007u,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x43c4: if(c.sp!=0xe2u || !gr_word(b,0x21e3u,0x4b23u) ||
  !gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
  (lo|((unsigned)hi<<8))!=0x4b23u) return false;
  c.pc=0x4b24u; n=7; break;
 case 0x4b24: if(c.sp!=0xe4u || !lus_r(b,0x2efau,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4b27: if(c.sp!=0xe4u) return false;
  c.pc=(c.p&2u)?0x4b29u:0x4b3fu; n=(c.p&2u)?2u:4u; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* $4B2B's BSR enters a second bitmap setup with its own mapper frame. */
static inline bool gr_low_jp_4b8b_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t setup[]={0xa9,0x08,0x20,0xfb,0x44,0xa9,0x02,0x20,0x4a,0xba};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
 if(!b || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[5]<0x68u || b->mpr[5]>0x87u) return false;
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[5]=0x70u;
 if(b->mpr[6]==0x69u) anchor.mpr[6]=0x6au;
 if(!gr_low_jp_4b1d_frame(&anchor) || !gr_word(b,0x21e3u,0x4b2cu) ||
    !gr_code(b,0x4b8bu,setup,sizeof setup) ||
    !gr_code(b,0x44fbu,map,sizeof map)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 bool mapper=c.pc>=0x44fbu && c.pc<=0x4504u;
 if(mapper && !gr_word(b,0x21e1u,0x4b8fu)) return false;
 switch(c.pc) {
 case 0x4b8b: case 0x4b90:
  if(c.sp!=0xe2u) return false;
  c.a=c.pc==0x4b8bu?8:2; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4b8d: case 0x4b92:
  if(c.sp!=0xe2u || !gr_jsr(b,&c,c.pc==0x4b8du?0x44fbu:0xba4au)) return false;
  n=7; break;
 case 0x44fb: if(c.sp!=0xe0u || !gr_push(b,&c,(uint8_t)(c.p|0x10u))) return false;
  ++c.pc; n=3; break;
 case 0x44fc: if(c.sp!=0xdfu || !gr_push(b,&c,c.a)) return false;
  ++c.pc; n=3; break;
 case 0x44fd: if(c.sp!=0xdeu) return false; c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x44fe: if(c.sp!=0xdeu || !lus_r(b,0x2000u,&v)) return false;
  gr_adc(&c,v); c.pc+=2; n=4; break;
 case 0x4500: if(c.sp!=0xdeu || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a))
  return false;
  c.pc+=2; n=5; break;
 case 0x4502: if(c.sp!=0xdeu || !gr_pop(b,&c,&c.a)) return false;
  gr_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x4503: if(c.sp!=0xdfu || !gr_pop(b,&c,&c.p)) return false;
  ++c.pc; n=4; break;
 case 0x4504: if(c.sp!=0xe0u || !gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
  (lo|((unsigned)hi<<8))!=0x4b8fu) return false;
  c.pc=0x4b90u; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The two paths following $4B27 retain the index saved at $4B1D.
 * The BSR has a different return address from a three-byte JSR. */
static inline bool gr_low_jp_4b29_frame(TheronV1SceneColdMappedBus *b)
{
 if(!b || !b->bound) return false;
 /* The bitmap helper restores MPR6 to $69. The enclosing $C643
  * gateway was entered with $6A; validate that source frame on an
  * anchor without changing the live mapper. */
 TheronV1SceneColdMappedBus anchor=*b;
 if(b->mpr[6]==0x69u) {
  if(b->mpr[5]!=0x70u || (!gr_word(b,0x21e3u,0x4b2au) &&
      !gr_word(b,0x21e3u,0x4b2cu))) return false;
  anchor.mpr[6]=0x6au;
 }
 return gr_low_jp_4b1d_frame(&anchor) &&
  gr_code(b,0x4b29u,(const uint8_t[]){0x44,0xe1},2) &&
  gr_code(b,0x4b0cu,(const uint8_t[]){0xa9,0x01,0x20,0x05,0x45},5) &&
  gr_code(b,0x4b3fu,(const uint8_t[]){0xfa,0xda,0xbd,0x63,0x29,0xf0,0x10,
      0xa9,0x01,0x20,0x05,0x45},12) &&
  gr_code(b,0x4b56u,(const uint8_t[]){0x20,0xa8,0x48},3);
}
static inline bool gr_low_jp_4b29_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_low_jp_4b29_frame(b))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0x4b1c: {
  uint8_t lo,hi;
  if(c.sp!=0xe2u || !gr_code(b,0x4b1cu,(const uint8_t[]){0x60},1) ||
     !gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0x4b2au) return false;
  c.pc=0x4b2bu; n=7; break;
 }
 case 0x4b2b:
  if(c.sp!=0xe4u || !gr_code(b,0x4b2bu,(const uint8_t[]){0x44,0x5e},2) ||
     !gr_push(b,&c,0x4bu) || !gr_push(b,&c,0x2cu)) return false;
  c.pc=0x4b8bu; n=8; break;
 case 0x4b29:
  if(c.sp!=0xe4u || !gr_push(b,&c,0x4bu) || !gr_push(b,&c,0x2au))
   return false;
  c.pc=0x4b0cu; n=8; break;
 case 0x4b0c:
  if(c.sp!=0xe2u || !gr_word(b,0x21e3u,0x4b2au)) return false;
  c.a=1; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4b0e:
  if(c.sp!=0xe2u || !gr_word(b,0x21e3u,0x4b2au) ||
     !gr_jsr(b,&c,0x4505u)) return false;
  n=7; break;
 case 0x4b3f:
  if(c.sp!=0xe4u || !gr_pop(b,&c,&c.x)) return false;
  gr_nz(&c,c.x); ++c.pc; n=4; break;
 case 0x4b40:
  if(c.sp!=0xe5u || !gr_push(b,&c,c.x)) return false;
  ++c.pc; n=3; break;
 case 0x4b41:
  if(c.sp!=0xe4u || !lus_r(b,(uint16_t)(0x2963u+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4b44:
  if(c.sp!=0xe4u) return false;
  c.pc=(c.p&2u)?0x4b56u:0x4b46u; n=(c.p&2u)?4:2; break;
 case 0x4b46:
  if(c.sp!=0xe4u) return false;
  c.a=1; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4b48: case 0x4b56:
  if(c.sp!=0xe4u || !gr_jsr(b,&c,c.pc==0x4b48u?0x4505u:0x48a8u))
   return false;
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The low draw branches enter the mapper with either a nested BSR
 * return or a direct JSR return. The saved X remains below both. */
/* A direct bitmap JSR may come from the second scene setup. */
static inline bool gr_low_jp_draw_direct_word(TheronV1SceneColdMappedBus *b,uint16_t addr)
{
 return gr_word(b,addr,0x4b58u) ||
  (gr_word(b,addr,0x4b84u) &&
   gr_code(b,0x4b7du,(const uint8_t[]){0x44,0x22,0x20,0xbf,0x43,0x20,0xa8,0x48},8));
}
static inline unsigned gr_low_jp_draw_direct_shift(TheronV1SceneColdMappedBus *b)
{
 return gr_word(b,0x2001u,0x4b84u) &&
  gr_low_jp_draw_direct_word(b,0x2001u) ? 1u:0u;
}
static inline bool gr_low_jp_draw_mapper_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 return b && b->bound && b->mpr[0]==0xffu && b->mpr[1]==0xf8u &&
  b->mpr[2]==0x68u && b->mpr[3]>=0x68u && b->mpr[3]<=0x87u &&
  b->mpr[7]==0 && gr_code(b,0x21efu,outer,sizeof outer) &&
  gr_word(b,0x21e6u,0x4621u) && lus_eq(b,0x21e8u,0x6au) &&
  gr_word(b,0x21e9u,0xc647u) && gr_word(b,0x21ebu,0xc6adu) &&
  gr_word(b,0x21edu,0xdbacu) &&
  gr_code(b,0x4b0eu,(const uint8_t[]){0x20,0x05,0x45},3) &&
  gr_code(b,0x4b48u,(const uint8_t[]){0x20,0x05,0x45},3) &&
  gr_code(b,0x4b56u,(const uint8_t[]){0x20,0xa8,0x48},3);
}
static inline bool gr_low_jp_draw_mapper_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x40,0x68,0x28,0x60};
 static const uint8_t setup[]={0xa9,8,0x20,0xfb,0x44,0x4c,0x20,0xb9};
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_low_jp_draw_mapper_frame(b))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=0x48a8u && c.pc<=0x48adu) {
  bool nested=c.sp==0xe0u && gr_word(b,0x21e1u,0x4b16u) &&
   gr_word(b,0x21e3u,0x4b2au);
  bool direct=c.sp==0xe2u && gr_low_jp_draw_direct_word(b,0x21e3u);
  if((!nested && !direct) ||
     !gr_code(b,0x48a8u,setup,sizeof setup) ||
     !gr_code(b,0x44fbu,(const uint8_t[]){0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60},10))
   return false;
  switch(c.pc) {
  case 0x48a8: c.a=8; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x48aa: if(!gr_jsr(b,&c,0x44fbu)) return false; n=7; break;
  case 0x48ad: c.pc=0xb920u; n=4; break;
  default: return false;
  }
 } else {
  bool bitmap=c.pc>=0x44fbu && c.pc<=0x4504u;
  uint16_t base=bitmap?0x44fbu:0x4505u;
  unsigned off=(uint16_t)(c.pc-base);
  unsigned depth=off==0u || off==9u?0u:off==1u || off==8u?1u:2u;
  uint8_t root=0;
  if(bitmap) {
   if(gr_word(b,0x21dfu,0x48acu) && gr_word(b,0x21e1u,0x4b16u) &&
      gr_word(b,0x21e3u,0x4b2au)) root=0xdeu;
   else if(gr_word(b,0x21e1u,0x48acu) && gr_low_jp_draw_direct_word(b,0x21e3u))
    root=0xe0u;
   else return false;
  } else {
   if(!gr_code(b,0x4505u,map,sizeof map)) return false;
   if(gr_word(b,0x21e1u,0x4b10u) && gr_word(b,0x21e3u,0x4b2au))
    root=0xe0u;
   else if(gr_word(b,0x21e3u,0x4b4au)) root=0xe2u;
   else return false;
  }
  if((!bitmap && !gr_code(b,base,map,sizeof map)) ||
     c.sp!=(uint8_t)(root-depth)) return false;
  switch(off) {
  case 0: if(!gr_push(b,&c,(uint8_t)(c.p|0x10u))) return false;
   ++c.pc; n=3; break;
  case 1: if(!gr_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: if(!lus_r(b,0x2000u,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,bitmap?5u:6u,c.a))
    return false;
   c.pc+=2; n=5; break;
  case 7: if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!gr_pop(b,&c,&c.p)) return false;
   ++c.pc; n=4; break;
  case 9:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
      (lo|((unsigned)hi<<8))!=(bitmap?0x48acu:root==0xe0u?0x4b10u:0x4b4au))
    return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
/* Resume the low draw after the mapper. The $43BF helper reads the
 * current pointer byte; its return is nested under the $4B0C BSR. */
static inline bool gr_low_jp_draw_continue_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_low_jp_draw_mapper_frame(b) ||
    !gr_code(b,0x4b11u,(const uint8_t[]){0x20,0xbf,0x43,0x20,0xa8,0x48},6) ||
    !gr_code(b,0x43bfu,(const uint8_t[]){0xad,0xa1,0x27,0x85,0x07,0x60},6) ||
    !gr_code(b,0x4b4bu,(const uint8_t[]){0x20,0xdf,0xc1},3))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if(c.pc==0x4b4bu) {
  if(c.sp!=0xe4u || !gr_jsr(b,&c,0xc1dfu)) return false;
  n=7;
 } else {
  if(!gr_word(b,0x21e3u,0x4b2au)) return false;
  switch(c.pc) {
  case 0x4b11:
   if(c.sp!=0xe2u || !gr_jsr(b,&c,0x43bfu)) return false;
   n=7; break;
  case 0x43bf:
   if(c.sp!=0xe0u || !gr_word(b,0x21e1u,0x4b13u) ||
      !lus_r(b,0x27a1u,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0x43c2:
   if(c.sp!=0xe0u || !gr_word(b,0x21e1u,0x4b13u) ||
      !lus_w(b,0x2007u,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0x43c4:
   if(c.sp!=0xe0u || !gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
      (lo|((unsigned)hi<<8))!=0x4b13u) return false;
   c.pc=0x4b14u; n=7; break;
  case 0x4b14:
   if(c.sp!=0xe2u || !gr_jsr(b,&c,0x48a8u)) return false;
   n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
/* The low draw reaches $B920 either directly or under the $4B0C
 * BSR. The bitmap's inline descriptor is still in the caller's stack. */
static inline bool gr_low_jp_draw_bitmap_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0x73,0xa7,0x20,0x2c,0x2f,0x15,0x00,0x20,0x81,0x59};
 if(!c || (c->p&0x28u) || !gr_low_jp_draw_mapper_frame(b) ||
    b->mpr[5]!=0x70u || !gr_code(b,0xb920u,code,sizeof code) ||
    !gr_word(b,0x21e6u,0x4621u)) return false;
 return (c->pc==0xb920u || c->pc==0xb927u) &&
  ((c->sp==0xe0u && gr_word(b,0x21e1u,0x4b16u) &&
    gr_word(b,0x21e3u,0x4b2au)) ||
   ((c->sp==0xe2u && gr_word(b,0x21e3u,0x4b58u)) ||
    (c->sp==0xe3u && gr_word(b,0x21e4u,0x4b84u) &&
     gr_low_jp_draw_direct_word(b,0x21e4u))));
}
static inline bool gr_low_jp_draw_bitmap_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3u && ratio!=12u) ||
    !gr_low_jp_draw_bitmap_frame(b,c) || c->pc!=0xb920u) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20a7,.dst=0x2f2c,.mode=3,
  .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool gr_low_jp_draw_bitmap_call(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_draw_bitmap_frame(b,c) || c->pc!=0xb927u ||
    !gr_jsr(b,c,0x5981u)) return false;
 *cycles=7; return true;
}
/* $5981 consumes both the bitmap JSR and its enclosing return.
 * The $4B0C BSR introduces one extra word on one path. */
static inline bool gr_low_jp_draw_inline_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 if(!c || (c->p&0x28u) || !gr_low_jp_draw_mapper_frame(b) ||
    b->mpr[5]!=0x70u || c->pc<0x5981u || c->pc>0x59a0u ||
    !gr_code(b,0x5981u,code,sizeof code) ||
    !gr_code(b,0xb927u,(const uint8_t[]){0x20,0x81,0x59},3)) return false;
 unsigned off=c->pc-0x5981u;
 int delta=off==0?-2:off==1?-1:off<=14u?0:
    off<=17u?1:off<=20u?2:off==21u?1:0;
 bool nested=c->sp==(uint8_t)(0xe0 + delta);
 bool second=(c->sp==(uint8_t)(0xe3 + delta)) &&
  ((off<18u && gr_word(b,0x21e4u,0x4b84u)) ||
   (off>=18u && lus_eq(b,0x2001u,0x84u)));
 bool direct=c->sp==(uint8_t)(0xe2 + delta) || second;
 if(nested) {
  if(!gr_word(b,0x21e3u,0x4b2au)) return false;
 } else if(!direct) return false;
 uint16_t root=nested?0x4b16u:second?0x4b84u:0x4b58u;
 uint16_t slot=nested?0x21e1u:second?0x21e4u:0x21e3u;
 if(off==0u && !gr_word(b,(uint16_t)(slot-2u),0xb929u)) return false;
 if(off==1u && !lus_eq(b,(uint16_t)(slot-1u),0xb9u)) return false;
 if(off<=14u && !gr_word(b,slot,root)) return false;
 if(off>=15u && off<=17u && !lus_eq(b,slot+1u,(uint8_t)(root>>8)))
  return false;
 if(off>=18u && !lus_eq(b,0x2001u,(uint8_t)root)) return false;
 if(off>=20u && (!gr_word(b,0x2001u,root) || !gr_word(b,0x2003u,0xb92au)))
  return false;
 return true;
}
static inline bool gr_low_jp_draw_inline_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_draw_inline_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 switch(c.pc-0x5981u) {
 case 0: if(!gr_pop(b,&c,&c.x)) return false; gr_nz(&c,c.x);
  ++c.pc; n=4; break;
 case 1: if(!gr_pop(b,&c,&c.y)) return false; gr_nz(&c,c.y);
  ++c.pc; n=4; break;
 case 2: ++c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2:4; break;
 case 5: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 6: case 8:
  if(!lus_w(b,c.pc==0x5987u?0x2003u:0x2004u,c.pc==0x5987u?c.x:c.y))
   return false;
  c.pc+=2; n=4; break;
 case 10: case 12:
  if(!lus_r(b,c.pc==0x598bu?0x2001u:0x2002u,c.pc==0x598bu?&c.x:&c.y))
   return false;
  gr_nz(&c,c.pc==0x598bu?c.x:c.y); c.pc+=2; n=4; break;
 case 14: case 17:
  if(!gr_pop(b,&c,&c.a)) return false;
  gr_nz(&c,c.a); ++c.pc; n=4; break;
 case 15: case 18:
  if(!lus_w(b,c.pc==0x5990u?0x2001u:0x2002u,c.a)) return false;
  c.pc+=2; n=4; break;
 case 20: case 21:
  if(!gr_push(b,&c,c.pc==0x5995u?c.y:c.x)) return false;
  ++c.pc; n=3; break;
 case 22: c.y=1; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 24: case 28:
  if(!lus_r(b,0x2001u,&lo) || !lus_r(b,0x2002u,&hi) ||
     !lus_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=7; break;
 case 26: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 27: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 30: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 31: if(!lus_r(b,0x2003u,&lo) || !lus_r(b,0x2004u,&hi) ||
   (lo|((unsigned)hi<<8))!=0xb92au) return false;
  c.pc=0xb92au; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The inline helper leaves the caller's descriptor in $01/$02.
 * The bitmap prefix reads its three dimensions before the row call. */
static inline bool gr_low_jp_draw_b92a_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0x86,0xb7,0x84,0xbb,0xa0,3,0xb1,1,0x85,0xba,
  0xc8,0xb1,1,0xf0,0x4c,0x85,0xb9,0xc8,0xb1,1,0xf0,0x45,0x85,0xb8,
  0xc8,0x20,0xc3,0xb8};
 if(!c || (c->p&0x28u) || !gr_low_jp_draw_mapper_frame(b) ||
    b->mpr[5]!=0x70u || c->pc<0xb92au || c->pc>0xb943u ||
    !gr_code(b,0xb92au,code,sizeof code) || !gr_word(b,0x2003u,0xb92au))
  return false;
 return (c->sp==0xe0u && gr_word(b,0x2001u,0x4b16u) &&
         gr_word(b,0x21e3u,0x4b2au)) ||
        (c->sp==0xe2u+gr_low_jp_draw_direct_shift(b) && gr_low_jp_draw_direct_word(b,0x2001u));
}
static inline bool gr_low_jp_draw_b92a_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_draw_b92a_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 switch(c.pc-0xb92au) {
 case 0: case 2:
  if(!lus_w(b,c.pc==0xb92au?0x20b7u:0x20bbu,c.pc==0xb92au?c.x:c.y))
   return false;
  c.pc+=2; n=4; break;
 case 4: c.y=3; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 6: case 11: case 18:
  if(!lus_r(b,0x2001u,&lo) || !lus_r(b,0x2002u,&hi) ||
     !lus_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=7; break;
 case 8: case 15: case 22:
  if(!lus_w(b,c.pc==0xb932u?0x20bau:c.pc==0xb939u?0x20b9u:0x20b8u,c.a))
   return false;
  c.pc+=2; n=4; break;
 case 10: case 17: case 24: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 13: case 20:
  if(c.p&2u) { c.pc=0xb985u; n=4; }
  else { c.pc+=2; n=2; } break;
 case 25: if(!gr_jsr(b,&c,0xb8c3u)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The rectangle helper returns to the bitmap's row setup. The empty
 * descriptor path uses a timed copy before the inline restore. */
static inline bool gr_low_jp_draw_rect_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 if(!c || (c->p&0x28u) || !gr_low_jp_draw_mapper_frame(b) ||
    b->mpr[5]!=0x70u || !gr_word(b,0x2003u,0xb92au)) return false;
 bool nested=gr_word(b,0x2001u,0x4b16u) && gr_word(b,0x21e3u,0x4b2au);
 bool direct=gr_low_jp_draw_direct_word(b,0x2001u);
 if(!nested && !direct) return false;
 if(c->pc>=0xb8c3u && c->pc<=0xb8deu)
  return c->sp==(nested?0xdeu:0xe0u+gr_low_jp_draw_direct_shift(b)) &&
   gr_word(b,nested?0x21dfu:0x21e1u+gr_low_jp_draw_direct_shift(b),0xb945u);
 return (c->pc==0xb985u || c->pc==0xb98cu || c->pc==0xb98eu) &&
  c->sp==(nested?0xe0u:0xe2u+gr_low_jp_draw_direct_shift(b));
}
static inline bool gr_low_jp_draw_rect_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t rect[]={0xa5,7,0x0a,0x0a,0x0a,0x85,0xb6,0xaa,0xbd,
  0x42,0x48,0x64,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,
  0x0a,0x26,0xb3,0x85,0xb2,0x60};
 static const uint8_t empty[]={0x73,0x2c,0x2f,0xa7,0x20,0x15,0,0xa9,6,0x4c,0xa3,0x59};
 if(!cycles || !gr_low_jp_draw_rect_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=0xb985u) {
  if(!gr_code(b,0xb985u,empty,sizeof empty)) return false;
  if(c.pc==0xb98cu) { c.a=6; gr_nz(&c,c.a); c.pc+=2; n=2; }
  else if(c.pc==0xb98eu) { c.pc=0x59a3u; n=4; }
  else return false;
 } else {
  if(!gr_code(b,0xb8c3u,rect,sizeof rect)) return false;
  switch(c.pc-0xb8c3u) {
  case 0: if(!lus_r(b,0x2007u,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: case 3: case 4: case 13: case 16: case 19: case 22:
   c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
   gr_nz(&c,c.a); ++c.pc; n=2; break;
  case 5: if(!lus_w(b,0x20b6u,c.a)) return false; c.pc+=2; n=4; break;
  case 7: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 8: if(!lus_r(b,(uint16_t)(0x4842u+c.x),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=3; n=5; break;
  case 11: if(!lus_w(b,0x20b3u,0)) return false; c.pc+=2; n=4; break;
  case 14: case 17: case 20: case 23:
   if(!lus_r(b,0x20b3u,&v)) return false;
   { uint8_t result=(uint8_t)((v<<1)|(c.p&1u));
     c.p=(uint8_t)((c.p&~1u)|(v>>7)); gr_nz(&c,result);
     if(!lus_w(b,0x20b3u,result)) return false; }
   c.pc+=2; n=6; break;
  case 25: if(!lus_w(b,0x20b2u,c.a)) return false; c.pc+=2; n=4; break;
  case 27:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
      (lo|((unsigned)hi<<8))!=0xb945u) return false;
   c.pc=0xb946u; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_low_jp_draw_empty_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3u && ratio!=12u) || !c || c->pc!=0xb985u ||
    !gr_low_jp_draw_rect_frame(b,c) ||
    !gr_code(b,0xb985u,(const uint8_t[]){0x73,0x2c,0x2f,0xa7,0x20,0x15,0,0xa9,6,0x4c,0xa3,0x59},12))
  return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f2c,.dst=0x20a7,.mode=3,
  .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
/* The bitmap starts its row with a BSR. The row can call the
 * horizontal increment helper or reach its first block transfer. */
static inline bool gr_low_jp_draw_row_prefix_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t call[]={0x44,0x97,0x64,0xa7};
 static const uint8_t row[]={0xa6,0xb6,0xbd,0x44,0x48,0x85,0xaa,0xbd,0x45,
  0x48,0x85,0xab,0xa5,0xba,0x4a,0x4a,0x4a,0xa8,0xf0,5,0x44,0xb4,0x88,
  0xd0,0xfb,0x73,0xaa,0x20,0xb4,0x20,2,0};
 if(!c || (c->p&0x28u) || !gr_low_jp_draw_mapper_frame(b) ||
    b->mpr[5]!=0x70u || !gr_word(b,0x2003u,0xb92au) ||
    !gr_code(b,0xb946u,call,sizeof call) ||
    !gr_code(b,0xb8dfu,row,sizeof row)) return false;
 bool nested=gr_word(b,0x2001u,0x4b16u) && gr_word(b,0x21e3u,0x4b2au);
 bool direct=gr_low_jp_draw_direct_word(b,0x2001u);
 if(!nested && !direct) return false;
 if(c->pc==0xb946u) return c->sp==(nested?0xe0u:0xe2u+gr_low_jp_draw_direct_shift(b));
 return c->pc>=0xb8dfu && c->pc<=0xb8f3u &&
  c->sp==(nested?0xdeu:0xe0u+gr_low_jp_draw_direct_shift(b)) &&
  gr_word(b,nested?0x21dfu:0x21e1u+gr_low_jp_draw_direct_shift(b),0xb947u);
}
static inline bool gr_low_jp_draw_row_prefix_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_draw_row_prefix_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint16_t raw;
 switch(c.pc) {
 case 0xb946: case 0xb8f3:
  raw=(uint16_t)(c.pc+1u);
  if(!gr_push(b,&c,(uint8_t)(raw>>8)) || !gr_push(b,&c,(uint8_t)raw))
   return false;
  c.pc=cpu->pc==0xb946u?0xb8dfu:0xb8a9u; n=8; break;
 case 0xb8df: if(!lus_r(b,0x20b6u,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xb8e1: case 0xb8e6:
  if(!lus_r(b,(uint16_t)((c.pc==0xb8e1u?0x4844u:0x4845u)+c.x),&c.a))
   return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xb8e4: case 0xb8e9:
  if(!lus_w(b,c.pc==0xb8e4u?0x20aau:0x20abu,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb8eb: if(!lus_r(b,0x20bau,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb8ed: case 0xb8ee: case 0xb8ef:
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
  gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xb8f0: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb8f1: c.pc=(c.p&2u)?0xb8f8u:0xb8f3u;
  n=(c.p&2u)?4:2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* Row increments have a second return word above the bitmap's BSR.
 * The first TII is timed independently of the arithmetic loop. */
static inline bool gr_low_jp_draw_row_loop_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 if(!c || (c->p&0x28u) || !gr_low_jp_draw_mapper_frame(b) ||
    b->mpr[5]!=0x70u || !gr_word(b,0x2003u,0xb92au)) return false;
 bool nested=gr_word(b,0x2001u,0x4b16u) && gr_word(b,0x21e3u,0x4b2au);
 bool direct=gr_low_jp_draw_direct_word(b,0x2001u);
 if(!nested && !direct) return false;
 uint8_t rowsp=nested?0xdeu:0xe0u+gr_low_jp_draw_direct_shift(b);
 uint16_t rowret=nested?0x21dfu:0x21e1u+gr_low_jp_draw_direct_shift(b);
 if(!gr_word(b,rowret,0xb947u)) return false;
 if(c->pc>=0xb8a9u && c->pc<=0xb8c2u)
  return c->sp==(uint8_t)(rowsp-2u) &&
   (gr_word(b,(uint16_t)(rowret-2u),0xb8f4u) ||
    gr_word(b,(uint16_t)(rowret-2u),0xb908u));
 return (c->pc==0xb8f5u || c->pc==0xb8f6u ||
  (c->pc>=0xb8f8u && c->pc<=0xb91fu)) && c->sp==rowsp;
}
static inline bool gr_low_jp_draw_row_loop_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t inc[]={0xa5,0xaa,0x18,0x65,0xb2,0x85,0xaa,0xa5,
  0xab,0x65,0xb3,0x85,0xab,0x60};
 static const uint8_t stride[]={0xa5,0xb4,0x18,0x69,0x10,0x85,0xb4,0x90,
  0x02,0xe6,0xb5,0x60};
 if(!cycles || !gr_low_jp_draw_row_loop_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=0xb8a9u && c.pc<=0xb8c2u &&
    (!gr_code(b,0xb8a9u,inc,sizeof inc) || !gr_code(b,0xb8b7u,stride,sizeof stride)))
  return false;
 static const uint8_t tail[]={0xa5,0xbb,0x4a,0x4a,0x4a,0xa8,0xf0,0x0c,
  0x44,0xae,0x88,0xd0,0xfb,0x73,0xb4,0x20,0xaa,0x20,2,0,
  0xa5,0xba,0x29,7,0x85,0xba,0xa5,0xbb,0x29,7,0x85,0xbb,0x60};
 if(c.pc>=0xb8ffu && !gr_code(b,0xb8ffu,tail,sizeof tail)) return false;
 switch(c.pc) {
 case 0xb8a9: case 0xb8b0: case 0xb8b7:
  if(!lus_r(b,c.pc==0xb8a9u?0x20aau:c.pc==0xb8b0u?0x20abu:0x20b4u,&c.a))
   return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb8ab: case 0xb8b9: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xb8ac: case 0xb8b2:
  if(!lus_r(b,c.pc==0xb8acu?0x20b2u:0x20b3u,&v)) return false;
  gr_adc(&c,v); c.pc+=2; n=4; break;
 case 0xb8ae: case 0xb8b4: case 0xb8bc:
  if(!lus_w(b,c.pc==0xb8aeu?0x20aau:c.pc==0xb8b4u?0x20abu:0x20b4u,c.a))
   return false;
  c.pc+=2; n=4; break;
 case 0xb8ba: gr_adc(&c,0x10u); c.pc+=2; n=2; break;
 case 0xb8be: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2:4; break;
 case 0xb8c0:
  if(!lus_r(b,0x20b5u,&v)) return false;
  ++v; if(!lus_w(b,0x20b5u,v)) return false;
  gr_nz(&c,v); c.pc+=2; n=6; break;
 case 0xb8b6: case 0xb8c2:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=(c.pc==0xb8b6u?0xb8f4u:0xb908u)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 case 0xb8f5: --c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb8f6: c.pc=(c.p&2u)?0xb8f8u:0xb8f3u; n=(c.p&2u)?2:4; break;
 case 0xb8ff: case 0xb913: case 0xb919:
  if(!lus_r(b,c.pc==0xb8ffu?0x20bbu:c.pc==0xb913u?0x20bau:0x20bbu,&c.a))
   return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb901: case 0xb902: case 0xb903:
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; gr_nz(&c,c.a);
  ++c.pc; n=2; break;
 case 0xb904: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb905: c.pc=(c.p&2u)?0xb913u:0xb907u; n=(c.p&2u)?4:2; break;
 case 0xb907:
  if(!gr_push(b,&c,0xb9u) || !gr_push(b,&c,0x08u)) return false;
  c.pc=0xb8b7u; n=8; break;
 case 0xb909: --c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb90a: c.pc=(c.p&2u)?0xb90cu:0xb907u; n=(c.p&2u)?2:4; break;
 case 0xb915: case 0xb91b: c.a&=7u; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xb917: case 0xb91d:
  if(!lus_w(b,c.pc==0xb917u?0x20bau:0x20bbu,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb91f: {
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0xb947u) return false;
  c.pc=0xb948u; n=7; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_low_jp_draw_row_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3u && ratio!=12u) || !c ||
    (c->pc!=0xb8f8u && c->pc!=0xb90cu) ||
    !gr_low_jp_draw_row_loop_frame(b,c)) return false;
 bool reverse=c->pc==0xb90cu;
 if(!gr_code(b,c->pc,reverse?(const uint8_t[]){0x73,0xb4,0x20,0xaa,0x20,2,0}:
    (const uint8_t[]){0x73,0xaa,0x20,0xb4,0x20,2,0},7)) return false;
 *t=(TheronV1NativeLoadedTia){.src=reverse?0x20b4:0x20aa,
  .dst=reverse?0x20aa:0x20b4,.mode=3,
  .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
/* After the row returns, copy its address pair and call the pixel writer. */
static inline bool gr_low_jp_draw_row_return_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0x64,0xa7,0xa5,0xbb,0x85,0xb1,0xa5,0xb9,
  0x85,0xad,0x73,0xaa,0x20,0xb4,0x20,2,0,0x44,0x46};
 if(!c || (c->p&0x28u) || !gr_low_jp_draw_mapper_frame(b) ||
    b->mpr[5]!=0x70u || !gr_word(b,0x2003u,0xb92au) ||
    !gr_code(b,0xb948u,code,sizeof code)) return false;
 return c->pc>=0xb948u && c->pc<=0xb959u &&
  ((c->sp==0xe0u && gr_word(b,0x2001u,0x4b16u) &&
     gr_word(b,0x21e3u,0x4b2au)) ||
   (c->sp==0xe2u+gr_low_jp_draw_direct_shift(b) && gr_low_jp_draw_direct_word(b,0x2001u)));
}
static inline bool gr_low_jp_draw_row_return_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_draw_row_return_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xb948: if(!lus_w(b,0x20a7u,0)) return false; c.pc+=2; n=4; break;
 case 0xb94a: case 0xb94e:
  if(!lus_r(b,c.pc==0xb94au?0x20bbu:0x20b9u,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb94c: case 0xb950:
  if(!lus_w(b,c.pc==0xb94cu?0x20b1u:0x20adu,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb959:
  if(!gr_push(b,&c,0xb9u) || !gr_push(b,&c,0x5au)) return false;
  c.pc=0xb9a1u; n=8; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_low_jp_draw_row_return_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3u && ratio!=12u) || !c || c->pc!=0xb952u ||
    !gr_low_jp_draw_row_return_frame(b,c)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20aa,.dst=0x20b4,.mode=3,
  .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
/* The selected record calls the same builder with one additional saved X
 * between its return and the fixed inline trampoline. */
static inline bool gr_low_jp_c14d_frame(TheronV1SceneColdMappedBus *b);
static inline bool gr_low_jp_c189_builder_frame(TheronV1SceneColdMappedBus *b)
{
 return gr_low_jp_c14d_frame(b) && gr_word(b,0x21e4u,0xc18bu) &&
  gr_code(b,0xc189u,(const uint8_t[]){0x20,0x42,0x51},3) &&
  gr_code(b,0x5142u,(const uint8_t[]){0x20,0x0c,0x51,0xaa,0xa9,0x0c,0x20,0xe7,0x44},9) &&
  gr_code(b,0x510cu,(const uint8_t[]){0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60},7);
}
/* The display-wait path reaches $5142 with the $C14C return above
 * the inline trampoline and the two enclosing local returns. */
static inline bool gr_low_jp_wait_builder_frame(TheronV1SceneColdMappedBus *b)
{
 return gr_low_jp_return_outer(b) && b->mpr[5]==0x70u &&
  gr_word(b,0x21e5u,0xc14cu) && gr_word(b,0x21e7u,0x4577u) &&
  gr_word(b,0x21e9u,0xc63fu) && gr_word(b,0x21ebu,0xc6adu) &&
  gr_word(b,0x21edu,0xdbacu) &&
  gr_code(b,0xc14au,(const uint8_t[]){0x20,0x42,0x51},3) &&
  gr_code(b,0xc6abu,(const uint8_t[]){0x20,0x3d,0xc6},3) &&
  gr_code(b,0x5142u,(const uint8_t[]){0x20,0x0c,0x51,0xaa,0xa9,0x0c,0x20,0xe7,0x44},9) &&
  gr_code(b,0x510cu,(const uint8_t[]){0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60},7);
}
static inline bool gr_low_jp_wait_builder_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u)) return false;
 bool selected=gr_low_jp_c189_builder_frame(b);
 if(!selected && !gr_low_jp_wait_builder_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 bool leaf=c.pc>=0x510cu && c.pc<=0x5112u;
 if(c.sp!=(uint8_t)((leaf?0xe2u:0xe4u)-(selected?1u:0u)) ||
    (leaf && !gr_word(b,selected?0x21e2u:0x21e3u,0x5144u))) return false;
 switch(c.pc) {
 case 0x5142u: if(!gr_jsr(b,&c,0x510cu)) return false; n=7; break;
 case 0x510cu: if(!lus_r(b,0x2037u,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0x510eu: c.a&=0x3cu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x5110u: case 0x5111u:
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; gr_nz(&c,c.a);
  ++c.pc; n=2; break;
 case 0x5112u:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0x5144u) return false;
  c.pc=0x5145u; n=7; break;
 case 0x5145u: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0x5146u: c.a=0x0cu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x5148u: if(!gr_jsr(b,&c,0x44e7u)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* $44E7 saves P and A while selecting MPR3. The $5142 caller retains
 * its enclosing frame until the following product JSR. */
static inline bool gr_low_jp_wait_mapper_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
 static const uint8_t builder[]={0x20,0x0c,0x51,0xaa,0xa9,0x0c,0x20,0xe7,0x44,
  0xda,0xbd,0xe3,0x69,0x85,0x16,0x64,0x17,0xa5,0x36,0x85,0x14,0xa5,0x37,
  0x29,0x03,0x85,0x15,0x20,0xb9,0x59};
 if(!cpu || !cycles || (cpu->p&0x28u)) return false;
 bool selected=gr_low_jp_c189_builder_frame(b);
 if((!selected && !gr_low_jp_wait_builder_frame(b)) ||
    !gr_code(b,0x44e7u,mapper,sizeof mapper) ||
    !gr_code(b,0x5142u,builder,sizeof builder)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=0x44e7u && c.pc<=0x44f0u) {
  unsigned d=c.pc-0x44e7u;
  uint8_t sp=d==0?0xe2u:d==1?0xe1u:d<=7?0xe0u:d==8?0xe1u:0xe2u;
  if(c.sp!=(uint8_t)(sp-(selected?1u:0u)) ||
     !gr_word(b,selected?0x21e2u:0x21e3u,0x514au)) return false;
  switch(d) {
  case 0: if(!gr_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!gr_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: if(!lus_r(b,0x2000u,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!gr_pop(b,&c,&c.p)) return false;
   c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9: /* $44F0 is the RTS. */
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
      (lo|((unsigned)hi<<8))!=0x514au) return false;
   c.pc=0x514bu; n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=(uint8_t)((c.pc==0x514bu?0xe4u:0xe3u)-(selected?1u:0u))) return false;
  switch(c.pc) {
  case 0x514bu: if(!gr_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
  case 0x514cu: {
   uint16_t a=(uint16_t)(0x69e3u+c.x);
   if(!lus_r(b,a,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=3; n=5u+((a&0xff00u)!=0x6900u); break;
  }
  case 0x514fu: case 0x5151u: case 0x5155u: case 0x515bu:
   if(!lus_w(b,c.pc==0x514fu?0x2016u:c.pc==0x5151u?0x2017u:
                c.pc==0x5155u?0x2014u:0x2015u,c.pc==0x5151u?0u:c.a))
    return false;
   c.pc+=2; n=4; break;
  case 0x5153u: case 0x5157u:
   if(!lus_r(b,c.pc==0x5153u?0x2036u:0x2037u,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0x5159u: c.a&=3u; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x515du: if(!gr_jsr(b,&c,0x59b9u)) return false; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

/* The display builder returns to $C14D with the enclosing $C6AB and
 * $C63D frames live. The later PHX saves the selected index. */
static inline bool gr_low_jp_c14d_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 static const uint8_t code[]={
  0x85,0xba,0x73,0x3a,0x20,0xb6,0x20,0x02,0x00,0xa9,0xff,
  0x8d,0x1a,0x2e,0xa9,0xff,0x8d,0x1b,0x2e,0xa0,0x02,0xa9,0xfe,
  0x91,0xb6,0xa9,0xff,0xc8,0x91,0xb6,0x82,0xbd,0x0a,0x2e,0x85,
  0x36,0xbd,0x0b,0x2e,0x85,0x37,0xa5,0x36,0xc9,0xff,0xd0,0x06,
  0xa5,0x37,0xc9,0xff,0xf0,0x41,0xda,0xa5,0xbb,0xf0,0x25,0x64,
  0xbb,0x20,0x42,0x51};
 return b && b->bound && b->mpr[0]==0xffu && b->mpr[1]==0xf8u &&
  b->mpr[2]==0x68u && b->mpr[5]==0x70u && b->mpr[6]==0x6au && b->mpr[7]==0 &&
  gr_word(b,0x21e7u,0x4577u) && gr_word(b,0x21e9u,0xc63fu) &&
  gr_word(b,0x21ebu,0xc6adu) && gr_word(b,0x21edu,0xdbacu) &&
  gr_code(b,0x21efu,outer,sizeof outer) &&
  gr_code(b,0xc14au,(const uint8_t[]){0x20,0x42,0x51},3) &&
  gr_code(b,0xc14du,code,sizeof code);
}
static inline bool gr_low_jp_c14d_store(TheronV1SceneColdMappedBus *b,
 uint8_t zp,uint8_t y,uint8_t v)
{
 uint8_t lo,hi;
 return lus_r(b,(uint16_t)(0x2000u|zp),&lo) &&
  lus_r(b,(uint16_t)(0x2000u|(uint8_t)(zp+1u)),&hi) &&
  lus_w(b,(uint16_t)((lo|((uint16_t)hi<<8))+y),v);
}
static inline bool gr_low_jp_c14d_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_low_jp_c14d_frame(b) ||
    cpu->sp!=(cpu->pc<=0xc182u?0xe6u:0xe5u)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xc14d: if(!lus_w(b,0x20ba,c.a)) return false; c.pc+=2; n=4; break;
 case 0xc156: case 0xc15b: case 0xc162: case 0xc166:
  c.a=c.pc==0xc162?0xfeu:0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xc158: case 0xc15d:
  if(!lus_w(b,c.pc==0xc158?0x2e1au:0x2e1bu,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0xc160: c.y=2; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xc164: case 0xc169:
  if(!gr_low_jp_c14d_store(b,0xb6,c.y,c.a)) return false;
  c.pc+=2; n=7; break;
 case 0xc168: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xc16b: c.x=0; ++c.pc; n=2; break;
 case 0xc16c: case 0xc171:
  if(!lus_r(b,(uint16_t)((c.pc==0xc16c?0x2e0au:0x2e0bu)+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xc16f: case 0xc174:
  if(!lus_w(b,c.pc==0xc16f?0x2036u:0x2037u,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xc176: case 0xc17c: case 0xc183:
  if(!lus_r(b,c.pc==0xc176?0x2036u:c.pc==0xc17c?0x2037u:0x20bbu,&c.a))
   return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xc178: case 0xc17e:
  v=(uint8_t)(c.a-0xffu); c.p=(uint8_t)((c.p&~1u)|(c.a==0xffu));
  gr_nz(&c,v); c.pc+=2; n=2; break;
 case 0xc17a: case 0xc180: case 0xc185: {
  bool take=c.pc==0xc17a?!(c.p&2u):!!(c.p&2u);
  uint8_t disp=c.pc==0xc17a?6u:c.pc==0xc180?0x41u:0x25u;
  c.pc=(uint16_t)(c.pc+2u+(take?disp:0u)); n=take?4:2; break;
 }
 case 0xc182: if(!gr_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
 case 0xc187: if(!lus_w(b,0x20bb,0)) return false; c.pc+=2; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_low_jp_c14f_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || c->pc!=0xc14fu || c->sp!=0xe6u ||
    (c->p&0x28u) || (ratio!=3u && ratio!=12u) || !gr_low_jp_c14d_frame(b))
  return false;
 *t=(TheronV1NativeLoadedTia){.src=0x203a,.dst=0x20b6,.mode=3,
  .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}

/* The selected record retains the saved X until $C1C2. The empty
 * record branch reaches $C1C3 without the PHX. */
static inline bool gr_low_jp_c189_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={
  0x20,0x42,0x51,0xc2,0xa9,0xfe,0x91,0x3a,0xc8,0xa9,0xff,0x91,0x3a,
  0xa0,0x02,0xa5,0xba,0x20,0xe7,0x44,0xa5,0x36,0x85,0xb8,0x91,0xb6,
  0xa5,0x37,0x85,0xb9,0xc8,0x91,0xb6,0x80,0x16,
  0x73,0xb8,0x20,0x38,0x20,0x02,0x00,0xa2,0xff,0xc2,0x20,0xdd,0x45,
  0xf0,0xc8,0x73,0x36,0x20,0xb8,0x20,0x02,0x00,0xfa,
  0xe8,0xe8,0xe0,0x10,0xb0,0x03,0x4c,0x6c,0xc1,0x60};
 uint8_t x;
 if(!c || (c->p&0x28u) || !gr_low_jp_c14d_frame(b) ||
    !gr_code(b,0xc189u,code,sizeof code)) return false;
 if(c->pc>=0xc189u && c->pc<=0xc1c2u)
  return c->sp==0xe5u && lus_r(b,0x21e6u,&x) && x<=0x0eu && !(x&1u);
 return c->pc>=0xc1c3u && c->pc<=0xc1cbu && c->sp==0xe6u;
}
static inline bool gr_low_jp_c189_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_c189_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xc189: if(!gr_jsr(b,&c,0x5142)) return false; n=7; break;
 case 0xc18c: c.y=0; ++c.pc; n=2; break; /* CLY preserves P */
 case 0xc18d: case 0xc192:
  c.a=c.pc==0xc18d?0xfeu:0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xc18f: case 0xc194:
  if(!gr_low_jp_c14d_store(b,0x3a,c.y,c.a)) return false;
  c.pc+=2; n=7; break;
 case 0xc191: case 0xc1a7:
  ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xc196: c.y=2; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xc198: case 0xc19d: case 0xc1a3:
  if(!lus_r(b,c.pc==0xc198?0x20bau:c.pc==0xc19d?0x2036u:0x2037u,&c.a))
   return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xc19a: if(!gr_jsr(b,&c,0x44e7)) return false; n=7; break;
 case 0xc19f: case 0xc1a5:
  if(!lus_w(b,c.pc==0xc19f?0x20b8u:0x20b9u,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xc1a1: case 0xc1a8:
  if(!gr_low_jp_c14d_store(b,0xb6,c.y,c.a)) return false;
  c.pc+=2; n=7; break;
 case 0xc1aa: c.pc=0xc1c2; n=4; break;
 case 0xc1b3: c.x=0xff; gr_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xc1b5: c.y=0; ++c.pc; n=2; break;
 case 0xc1c2:
  if(!gr_pop(b,&c,&c.x)) return false;
  gr_nz(&c,c.x); ++c.pc; n=4; break;
 case 0xc1c3: case 0xc1c4:
  ++c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xc1c5:
  v=(uint8_t)(c.x-0x10u); c.p=(uint8_t)((c.p&~1u)|(c.x>=0x10u));
  gr_nz(&c,v); c.pc+=2; n=2; break;
 case 0xc1c7: c.pc=(c.p&1u)?0xc1ccu:0xc1c9u; n=(c.p&1u)?4:2; break;
 case 0xc1c9: c.pc=0xc16c; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_low_jp_c189_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || (c->pc!=0xc1acu && c->pc!=0xc1bbu) ||
    (ratio!=3u && ratio!=12u) || !gr_low_jp_c189_frame(b,c)) return false;
 bool back=c->pc==0xc1bbu;
 *t=(TheronV1NativeLoadedTia){.src=back?0x2036:0x20b8,
  .dst=back?0x20b8:0x2038,.mode=3,.len=2,.ratio=ratio,.left=17u*ratio,
  .cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}

#endif
