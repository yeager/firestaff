#ifndef THERON_V1_STARTUP_SELECTED_CALLER_H
#define THERON_V1_STARTUP_SELECTED_CALLER_H
#include "theron_v1_startup_draw_ce24.h"

static inline bool sc_word(TheronV1SceneColdMappedBus *b,unsigned off,uint16_t v)
{ return dc_word(b,(uint16_t)(0x2100u|(uint8_t)off),v); }
static inline bool sc_byte(TheronV1SceneColdMappedBus *b,unsigned off,uint8_t v)
{ uint8_t x; return dc_r(b,(uint16_t)(0x2100u|(uint8_t)off),&x) && x==v; }
static inline bool sc_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
  b->mpr[5]>=0x68 && b->mpr[5]<=0x87 && b->mpr[6]==0x6a && !b->mpr[7] &&
  sc_word(b,0xf3,jp?0x4577:0x457d) && sc_word(b,0xf5,jp?0xcca9:0xccbc) &&
  sc_word(b,0xf7,jp?0x4577:0x457d) && sc_word(b,0xf9,jp?0x4621:0x4627) &&
  sc_byte(b,0xfb,0x69) && sc_word(b,0xfc,jp?0x4204:0x4207) &&
  sc_byte(b,0xfe,0x3f) && sc_byte(b,0xff,0x40);
}
/* The region marker is a byte. */
static inline bool sc_region(TheronV1SceneColdMappedBus *b,bool jp)
{ uint8_t v; return dc_r(b,0x4036,&v) && v==(jp?0x4a:0x50); }
static inline bool sc_code(TheronV1SceneColdMappedBus *b,uint16_t pc,
 const uint8_t *code,unsigned n)
{
 uint8_t v;
 for(unsigned i=0;i<n;i++) if(!dc_r(b,(uint16_t)(pc+i),&v)||v!=code[i]) return false;
 return true;
}
static inline bool sc_jsr(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t pc)
{
 uint16_t ret=(uint16_t)(c->pc+2u);
 if(!dc_push(b,c,(uint8_t)(ret>>8)) || !dc_push(b,c,(uint8_t)ret)) return false;
 c->pc=pc; return true;
}
/* Source-qualified selected-slot caller, its two coordinate decoders,
 * mapper and $46D2/$46D8 tile transformer. Stop before the next far call
 * or on the empty-slot branch. Each invocation executes one instruction. */
static inline bool theron_v1_startup_selected_caller_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !sc_frame(b,jp) || !sc_region(b,jp))
  return false;
 uint16_t base=jp?0xce19u:0xce2cu, helper=jp?0xce6cu:0xce7fu;
 uint16_t map=jp?0x44e7u:0x44edu, body=jp?0x46d2u:0x46d8u;
 const uint8_t caller[]={0xa5,0xba,0x0a,0x0a,0xa2,1,0x44,0x4b,0x1a,0x1a,
  0xa2,3,0x44,0x45,0xa6,0xba,0xad,jp?0xfb:0xfc,0x2e,0xd0,0x27};
 const uint8_t hcode[]={0x48,0xa8,0xa9,3,0x20,(uint8_t)map,0x44,0xb9,
  jp?0x96:0xa4,0x79,0x85,0x8a,0xb9,jp?0x97:0xa5,0x79,0x85,0x8b,
  0x62,0x20,(uint8_t)body,0x46,0x68,0x60};
 const uint8_t mcode[]={8,0x48,0x18,0x65,0,0x53,8,0x68,0x28,0x60};
 const uint8_t bcode[]={0x64,0x8d,0x85,0x8c,0xa9,3,0x20,(uint8_t)map,0x44,
  0xc2,0xb1,0x8a,0xf0,0x18,0xc8,0xc8,0xc9,0xff,0xf0,0x0f,0xc6,0x8d,0x10,
  0x08,0xb1,0x8a,0x29,0x7f,0x05,0x8c,0x91,0x8a,0xca,0xf0,3,0xc8,0x80,0xe4,0x60};
 if(!sc_code(b,base,caller,sizeof caller) || !sc_code(b,helper,hcode,sizeof hcode) ||
    !sc_code(b,map,mcode,sizeof mcode) || !sc_code(b,body,bcode,sizeof bcode))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 bool first=sc_word(b,0xf1,(uint16_t)(base+7u));
 bool second=sc_word(b,0xf1,(uint16_t)(base+13u));
 if(c.pc>=base && c.pc<=base+19u) {
  if(c.sp!=0xf2u) return false;
  switch(c.pc-base) {
  case 0: if(!dc_r(b,0x20ba,&c.a)) return false; dc_nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: case 3: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
   dc_nz(&c,c.a); ++c.pc; n=2; break;
  case 4: case 10: c.x=c.pc==base+4u?1:3; dc_nz(&c,c.x); c.pc+=2; n=2; break;
  case 6: case 12:
   if(!dc_push(b,&c,(uint8_t)((c.pc+1u)>>8)) ||
      !dc_push(b,&c,(uint8_t)(c.pc+1u))) return false;
   c.pc=helper; n=8; break;
  case 8: case 9: ++c.a; dc_nz(&c,c.a); ++c.pc; n=2; break;
  case 14: if(!dc_r(b,0x20ba,&c.x)) return false; dc_nz(&c,c.x); c.pc+=2; n=4; break;
  case 16: if(!dc_r(b,jp?0x2efb:0x2efc,&c.a)) return false;
   dc_nz(&c,c.a); c.pc+=3; n=5; break;
  case 19: { bool take=!(c.p&2u); c.pc=(uint16_t)(c.pc+2u+(take?0x27u:0u));
   n=take?4:2; break; }
  default: return false;
  }
 } else if(c.pc>=helper && c.pc<helper+sizeof hcode) {
  unsigned d=c.pc-helper;
  if((!first && !second) || c.sp!=(d==0 || d==22?0xf0u:0xefu)) return false;
  switch(d) {
  case 0: if(!dc_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 1: c.y=c.a; dc_nz(&c,c.y); ++c.pc; n=2; break;
  case 2: c.a=3; dc_nz(&c,c.a); c.pc+=2; n=2; break;
  case 4: if(!sc_jsr(b,&c,map)) return false; n=7; break;
  case 7: case 12:
   if(b->mpr[3]!=0x6b || !dc_r(b,(uint16_t)((jp?0x7996u:0x79a4u)+
      (d==12?1u:0u)+c.y),&c.a)) return false;
   dc_nz(&c,c.a); c.pc+=3; n=5; break;
  case 10: case 15: if(!dc_w(b,d==10?0x208a:0x208b,c.a)) return false;
   c.pc+=2; n=4; break;
  case 17: c.a=0; ++c.pc; n=2; break;
  case 18: if(b->mpr[3]!=0x6b || !sc_jsr(b,&c,body)) return false; n=7; break;
  case 21: if(!dc_pop(b,&c,&c.a)) return false; dc_nz(&c,c.a); ++c.pc; n=4; break;
  case 22:
   if(!dc_pop(b,&c,&lo)||!dc_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else if(c.pc>=map && c.pc<map+10u) {
  unsigned d=c.pc-map, extra=d==0||d==9?0u:d==1||d==8?1u:2u;
  bool hmap=c.sp==(uint8_t)(0xedu-extra) &&
      sc_word(b,0xee,(uint16_t)(helper+6u));
  bool bmap=c.sp==(uint8_t)(0xebu-extra) && sc_word(b,0xec,(uint16_t)(body+8u)) &&
      sc_word(b,0xee,(uint16_t)(helper+20u));
  if((!first && !second) || (!hmap && !bmap)) return false;
  switch(d) {
  case 0: if(!dc_push(b,&c,c.p|0x10u)) return false; ++c.pc; n=3; break;
  case 1: if(!dc_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!dc_r(b,0x2000,&v)) return false;
   unsigned sum=c.a+v+(c.p&1u); uint8_t r=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(c.a^v)&(c.a^r)&0x80u)?0x40u:0u));
   c.a=r; dc_nz(&c,r); c.pc+=2; n=4; break;
  }
  case 5: if(c.a!=0x6b || !theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!dc_pop(b,&c,&c.a)) return false; dc_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!dc_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9: if(!dc_pop(b,&c,&lo)||!dc_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else if(c.pc>=body && c.pc<body+sizeof bcode) {
  unsigned d=c.pc-body;
  if((!first && !second) || c.sp!=0xedu ||
     !sc_word(b,0xee,(uint16_t)(helper+20u))) return false;
  switch(d) {
  case 0: if(!dc_w(b,0x208d,0)) return false; c.pc+=2; n=4; break;
  case 2: if(!dc_w(b,0x208c,c.a)) return false; c.pc+=2; n=4; break;
  case 4: c.a=3; dc_nz(&c,c.a); c.pc+=2; n=2; break;
  case 6: if(!sc_jsr(b,&c,map)) return false; n=7; break;
  case 9: c.y=0; ++c.pc; n=2; break;
  case 10: case 24:
   if(!dc_r(b,(uint16_t)(0x208au),&lo)||!dc_r(b,0x208b,&hi)||
      !dc_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   dc_nz(&c,c.a); c.pc+=2; n=7; break;
  case 12: case 18: case 33: {
   bool take=!!(c.p&2u); unsigned dest=d==12||d==33?38u:35u;
   c.pc=take?(uint16_t)(body+dest):(uint16_t)(c.pc+2u); n=take?4:2; break;
  }
  case 14: case 15: case 35: ++c.y; dc_nz(&c,c.y); ++c.pc; n=2; break;
  case 16: c.p=(uint8_t)((c.p&~1u)|(c.a==0xff)); dc_nz(&c,(uint8_t)(c.a-0xff));
   c.pc+=2; n=2; break;
  case 20: if(!dc_r(b,0x208d,&v)) return false; --v;
   if(!dc_w(b,0x208d,v)) return false;
   dc_nz(&c,v); c.pc+=2; n=6; break;
  case 22: { bool take=!(c.p&0x80u); c.pc=take?(uint16_t)(body+32u):(uint16_t)(c.pc+2u);
   n=take?4:2; break; }
  case 26: c.a&=0x7f; dc_nz(&c,c.a); c.pc+=2; n=2; break;
  case 28: if(!dc_r(b,0x208c,&v)) return false; c.a|=v; dc_nz(&c,c.a); c.pc+=2; n=4; break;
  case 30: if(!dc_r(b,0x208a,&lo)||!dc_r(b,0x208b,&hi)||
    !dc_w(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),c.a)) return false;
   c.pc+=2; n=7; break;
  case 32: --c.x; dc_nz(&c,c.x); ++c.pc; n=2; break;
  case 36: c.pc=(uint16_t)(body+10u); n=4; break;
  case 38: if(!dc_pop(b,&c,&lo)||!dc_pop(b,&c,&hi)||
    (lo|((unsigned)hi<<8))!=(unsigned)(helper+20u)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else return false;
 *cpu=c; *cycles=n; return true;
}
#endif
