#ifndef THERON_V1_STARTUP_LOW_US_BB4B_H
#define THERON_V1_STARTUP_LOW_US_BB4B_H
#include "theron_v1_startup_low_us_bacd.h"

/* $BB4B resumes the horizontal span with the $BB08/$BB16 return
 * beneath it. The drawing writer has its own $BB51 return. */
static inline bool theron_v1_startup_low_us_bb4b_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 if(!c || (c->p&0x28u) || !theron_v1_startup_low_us_bacd_frame(b) ||
    !lub_word(b,0x2001,0x4b9a) || !lub_word(b,0x2003,0xbad9) ||
    !(lub_word(b,0x21de,0xbb08) || lub_word(b,0x21de,0xbb16)))
  return false;
 if(c->pc>=0xbb4b && c->pc<=0xbb67) return c->sp==0xdd;
 if(c->pc>=0xbb68 && c->pc<0xbbe0)
  return c->sp==0xdb && lub_word(b,0x21dc,0xbb51);
 return false;
}
static inline bool theron_v1_startup_low_us_bb4b_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,0xba,0x0a,0x85,0xba,0x44,0x16,
  0xa5,0xb9,0x18,0x65,0xbb,0x38,0xe9,8,0x90,0x0b,0xf0,9,
  0x85,0xb9,0x64,0xbb,0x20,0x3a,0xb9,0x80,0xe9,0x60};
 if(!cycles || !theron_v1_startup_low_us_bb4b_frame(b,cpu) ||
    cpu->pc>0xbb67 || !lus_c12c_bytes(b,0xbb4b,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 switch(c.pc) {
 case 0xbb4b: case 0xbb52:
  if(!lub_r(b,c.pc==0xbb4b?0x20ba:0x20b9,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xbb4d: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  lub_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xbb4e: case 0xbb5e: case 0xbb60:
  if(!lub_w(b,c.pc==0xbb4e?0x20ba:c.pc==0xbb5e?0x20b9:0x20bb,
            c.pc==0xbb60?0:c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xbb50:
  if(!lusdt_push(b,&c,0xbb) || !lusdt_push(b,&c,0x51)) return false;
  c.pc=0xbb68; n=8; break;
 case 0xbb54: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xbb55: if(!lub_r(b,0x20bb,&v)) return false;
  lub_wait_scan_add(&c,v); c.pc+=2; n=4; break;
 case 0xbb57: c.p|=1u; ++c.pc; n=2; break;
 case 0xbb58: {
  uint8_t old=c.a; c.a=(uint8_t)(old-8u-((c.p&1u)?0u:1u));
  c.p=(uint8_t)((c.p&~0x41u)|(old>=8u?1u:0u)|
    (((old^8u)&(old^c.a)&0x80u)?0x40u:0u));
  lub_nz(&c,c.a); c.pc+=2; n=2; break;
 }
 case 0xbb5a: case 0xbb5c:
  if((c.pc==0xbb5a && !(c.p&1u)) || (c.pc==0xbb5c && (c.p&2u)))
   { c.pc=0xbb67; n=4; }
  else { c.pc+=2; n=2; } break;
 case 0xbb62: if(!lusdt_jsr(b,&c,0xb93a)) return false; n=7; break;
 case 0xbb65: c.pc=0xbb50; n=4; break;
 case 0xbb67:
  if(!lusdt_pop(b,&c,&lo) || !lusdt_pop(b,&c,&hi) ||
     ((lo|((unsigned)hi<<8))!=0xbb08u && (lo|((unsigned)hi<<8))!=0xbb16u))
   return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool theron_v1_startup_low_us_bb4b_horizontal_step(
 const TheronV1NativeSceneMainSource *source,TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles)
{
 return source && source->display_pc==0x4225 && c && c->pc>=0xbb68 &&
  c->pc<0xbbe0 && theron_v1_startup_low_us_bb4b_frame(b,c) &&
  theron_v1_native_scene_horizontal_step(source,b,c,cycles)==THERON_NATIVE_MAIN_STEP;
}
static inline bool theron_v1_startup_low_us_bb4b_horizontal_transfer(
 const TheronV1NativeSceneMainSource *source,TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 return source && source->display_pc==0x4225 && c && c->pc>=0xbb68 &&
  c->pc<0xbbe0 && theron_v1_startup_low_us_bb4b_frame(b,c) &&
  theron_v1_native_scene_horizontal_transfer_begin(source,t,b,c,ratio);
}
#endif
