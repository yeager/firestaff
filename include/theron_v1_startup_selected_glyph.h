#ifndef THERON_V1_STARTUP_SELECTED_GLYPH_H
#define THERON_V1_STARTUP_SELECTED_GLYPH_H
#include "theron_v1_startup_selected_map.h"
#include "theron_v1_startup_low_us_glyph_copy.h"
#include "theron_v1_native_collision_glyph_address.h"

static inline bool sc_glyph_parent(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint8_t m4,m5;
 return sc_frame(b,jp) && sc_region(b,jp) && b->mpr[5]==0x71u &&
  dc_r(b,0x21ef,&m4) && m4==b->mpr[4] &&
  dc_r(b,0x21f0,&m5) && m5>=0x68u && m5<=0x87u;
}
/* The US list receives its own JSR frame. The two glyph calls retain
 * a saved Y above that frame. */
static inline bool sc_glyph_us_list_impl(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool low)
{
 const uint8_t code[]={0xc2,0xb1,0x99,0xf0,0x18,0xc9,0x0a,0xf0,0x18,
  0xc9,0x0d,0xd0,0x06,0x5a,0x20,0x91,0xa2,0x80,0x06,0x5a,0x20,0x10,
  0xa1,0x44,0x0e,0x7a,0xc8,0x80,0xe4,0x8c,0x74,0x28,0x60,0x5a,0x20,
  0x91,0xa2,0x80,0xf2};
 if(!cpu || !cycles || (cpu->p&0x28u) || !(low ? lus_copy_outer(b) : (sc_glyph_parent(b,false) &&
    sc_word(b,0xed,0x5e55u))) || !sc_code(b,0xa31b,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 uint8_t expected=(c.pc==0xa329u || c.pc==0xa32fu || c.pc==0xa33du ||
             c.pc==0xa32cu || c.pc==0xa334u || c.pc==0xa340u)?0xebu:0xecu;
 if(c.sp!=(uint8_t)(expected-(low?6u:0u)))
  return false;
 switch(c.pc) {
 case 0xa31b: c.y=0; ++c.pc; n=2; break;
 case 0xa31c:
  if(!dc_r(b,0x2099,&lo) || !dc_r(b,0x209a,&hi) ||
     !dc_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  dc_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0xa31e: case 0xa322: case 0xa326: {
  bool take=c.pc==0xa326u?!(c.p&2u):(c.p&2u)!=0;
  c.pc=c.pc==0xa31eu?(take?0xa338:0xa320):
       c.pc==0xa322u?(take?0xa33c:0xa324):(take?0xa32e:0xa328);
  n=take?4:2; break;
 }
 case 0xa320: case 0xa324: {
  uint8_t v=c.pc==0xa320u?10u:13u;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); dc_nz(&c,(uint8_t)(c.a-v));
  c.pc+=2; n=2; break;
 }
 case 0xa328: case 0xa32e: case 0xa33c:
  if(!dc_push(b,&c,c.y)) return false;
  ++c.pc; n=3; break;
 case 0xa329: case 0xa32f: case 0xa33d:
  if(!sc_jsr(b,&c,c.pc==0xa32fu?0xa110u:0xa291u)) return false;
  n=7; break;
 case 0xa32c: c.pc=0xa334; n=4; break;
 case 0xa334:
  if(!dc_pop(b,&c,&c.y)) return false;
  dc_nz(&c,c.y); ++c.pc; n=4; break;
 case 0xa335: ++c.y; dc_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xa336: c.pc=0xa31c; n=4; break;
 case 0xa338: if(!dc_w(b,0x2874,c.y)) return false; c.pc+=3; n=5; break;
 case 0xa33b:
  if(!dc_pop(b,&c,&lo) || !dc_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 case 0xa340: c.pc=0xa334; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool sc_glyph_us_list(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{ return sc_glyph_us_list_impl(b,cpu,cycles,false); }
static inline bool gr_low_us_list_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{ return sc_glyph_us_list_impl(b,cpu,cycles,true); }
/* The wrapper is called after PHY in the selected list. A nested
 * $A415/$A291 call remains a separate handoff. */
static inline bool sc_glyph_wrapper(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 uint16_t base=jp?0xa120u:0xa110u;
 const uint8_t jc[]={0xda,0x48,0xa5,0x07,0xc9,0x0b,0xd0,0x07,0xa5,0x9f,
  0xd0,0x03,0x20,0x15,0xa4,0x68,0xfa,0xa4,0xa0,0x84,0xa4,
  0x73,0x93,0x20,0x95,0x20,2,0};
 const uint8_t uc[]={0x48,0xa5,0x07,0xc9,0x0b,0xd0,0x07,0xa5,0x9f,
  0xd0,0x03,0x20,0x91,0xa2,0x68,0xa4,0xa0,0x84,0xa4,
  0x73,0x93,0x20,0x95,0x20,2,0};
 if(!cpu || !cycles || (cpu->p&0x28u) || !sc_glyph_parent(b,jp) ||
    !sc_word(b,0xeau,jp?0xa4aau:0xa331u) ||
    !sc_word(b,0xedu,jp?0x5e1bu:0x5e55u) ||
    !sc_code(b,base,jp?jc:uc,jp?sizeof jc:sizeof uc)) return false;
 TheronV1ColdCpu c=*cpu; unsigned d=(uint16_t)(c.pc-base),n; uint8_t v;
 uint16_t tail=jp?0xa13cu:0xa12au;
 if(c.pc>=tail && c.pc<=tail+6u) {
  const uint8_t op[]={0xa0,7,0x84,0xa1,0xa0,0xfe,0x84,0xa2};
  if(c.sp!=0xe9u || !sc_code(b,tail,op,sizeof op)) return false;
  switch(c.pc-tail) {
  case 0: case 4: c.y=c.pc==tail?7u:0xfeu; dc_nz(&c,c.y); c.pc+=2; n=2; break;
  case 2: case 6:
   if(!dc_w(b,c.pc==tail+2u?0x20a1:0x20a2,c.y)) return false;
   c.pc+=2; n=4; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 unsigned depth=jp?(d==0?0:d==1?1:d<=15?2:d==16?1:0):
                    (d==0?0:d<=14?1:0);
 if(c.sp!=(uint8_t)(0xe9u-depth)) return false;
 if(jp && d==0) { if(!dc_push(b,&c,c.x)) return false; ++c.pc; n=3; }
 else if(d==(jp?1u:0u)) {
  if(!dc_push(b,&c,c.a)) return false;
  ++c.pc; n=3;
 } else if(d==(jp?2u:1u) || d==(jp?8u:7u)) {
  if(!dc_r(b,d==(jp?2u:1u)?0x2007:0x209f,&c.a)) return false;
  dc_nz(&c,c.a); c.pc+=2; n=4;
 } else if(d==(jp?4u:3u)) {
  v=(uint8_t)(c.a-11u); c.p=(uint8_t)((c.p&~1u)|(c.a>=11u));
  dc_nz(&c,v); c.pc+=2; n=2;
 } else if(d==(jp?6u:5u) || d==(jp?10u:9u)) {
  bool take=!(c.p&2u); c.pc=(uint16_t)(base+(take?(jp?15u:14u):d+2u));
  n=take?4:2;
 } else if(d==(jp?12u:11u)) {
  if(!sc_jsr(b,&c,jp?0xa415:0xa291)) return false;
  n=7;
 } else if(d==(jp?15u:14u) || (jp && d==16u)) {
  if(!dc_pop(b,&c,jp&&d==16u?&c.x:&c.a)) return false;
  dc_nz(&c,jp&&d==16u?c.x:c.a); ++c.pc; n=4;
 } else if(d==(jp?17u:15u)) {
  if(!dc_r(b,0x20a0,&c.y)) return false;
  dc_nz(&c,c.y); c.pc+=2; n=4;
 } else if(d==(jp?19u:17u)) {
  if(!dc_w(b,0x20a4,c.y)) return false;
  c.pc+=2; n=4;
 } else return false;
 *cpu=c; *cycles=n; return true;
}
static inline bool sc_glyph_wrapper_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,unsigned ratio)
{
 const uint8_t code[]={0x73,0x93,0x20,0x95,0x20,2,0,0xa0,7,0x84,0xa1,0xa0,0xfe,0x84,0xa2};
 if(!t || t->active || !c || c->pc!=(jp?0xa135u:0xa123u) || c->sp!=0xe9u ||
    (c->p&0x28u) || (ratio!=3u && ratio!=12u) || !sc_glyph_parent(b,jp) ||
    !sc_word(b,0xea,jp?0xa4aau:0xa331u) || !sc_word(b,0xed,jp?0x5e1bu:0x5e55u) ||
    !sc_code(b,c->pc,code,sizeof code)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2093,.dst=0x2095,.mode=3,.len=2,
                              .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
/* Empty US list copies the character buffer before restoring MPR4/5. */
static inline bool sc_glyph_us_finish(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 const uint8_t code[]={0x73,0x09,0x2f,0x8e,0x20,0x18,0,0x68,0x53,0x10,
                       0x68,0x53,0x20,0x8a,0x4c,0xa5,0x59};
 if(!cpu || !cycles || (cpu->p&0x28u) || !sc_frame(b,false) ||
    !sc_region(b,false) ||
    (cpu->pc==0x5e8bu && !sc_glyph_parent(b,false)) ||
    (cpu->pc<=0x5e8fu && b->mpr[5]!=0x71u) ||
    (cpu->pc>=0x5e91u && (b->mpr[5]<0x68u || b->mpr[5]>0x87u)) ||
    !sc_code(b,0x5e84,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0x5e8b: case 0x5e8e:
  if(c.sp!=(c.pc==0x5e8bu?0xeeu:0xefu) || !dc_pop(b,&c,&c.a)) return false;
  dc_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x5e8c: case 0x5e8f:
  if(c.a<0x68u || c.a>0x87u ||
     !theron_v1_scene_cold_bus_set_mpr(b,c.pc==0x5e8cu?4:5,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0x5e91: c.a=c.x; dc_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x5e92: c.pc=0x59a5; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool sc_glyph_us_finish_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 const uint8_t op[]={0x73,0x09,0x2f,0x8e,0x20,0x18,0};
 if(!t || t->active || !c || c->pc!=0x5e84u || c->sp!=0xeeu ||
    (c->p&0x28u) || (ratio!=3u && ratio!=12u) || !sc_glyph_parent(b,false) ||
    !sc_code(b,c->pc,op,sizeof op)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f09,.dst=0x208e,.mode=3,.len=24,
                              .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
/* The newline glyph returns with its saved Y still on the stack. */
static inline bool sc_glyph_jp_list_resume(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 const uint8_t code[]={0x44,0x0e,0x7a,0xc8,0x80,0xe5};
 const uint8_t branch[]={0x80,0xf2};
 if(!cpu || !cycles || (cpu->p&0x28u) || !sc_glyph_parent(b,true) ||
    !sc_word(b,0xed,0x5e1bu) || !sc_code(b,0xa4ab,code,sizeof code) ||
    !sc_code(b,0xa4b9,branch,sizeof branch)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(c.sp!=((c.pc==0xa4b9u || c.pc==0xa4adu)?0xebu:0xecu)) return false;
 switch(c.pc) {
 case 0xa4b9: c.pc=0xa4ad; n=4; break;
 case 0xa4ad:
  if(!dc_pop(b,&c,&c.y)) return false;
  dc_nz(&c,c.y); ++c.pc; n=4; break;
 case 0xa4ae: ++c.y; dc_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xa4af: c.pc=0xa496; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
