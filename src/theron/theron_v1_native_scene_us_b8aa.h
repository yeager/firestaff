#ifndef THERON_V1_NATIVE_SCENE_US_B8AA_H
#define THERON_V1_NATIVE_SCENE_US_B8AA_H
#include "theron_v1_native_scene_us_b851.h"
/* The tenth inline descriptor has two consecutive clipping calls. */
static inline bool ub8aa_frame(TheronV1SceneColdMappedBus *b,bool called)
{
 static const uint8_t code[]={0x20,0x0b,0xb0,0xf0,0x0e,0x20,0xdf,0xc1,0x84,0x6b,0x0f,0x82,0x20,0xdf,0xc1,0x84,0x6b,0x0f,0x83,0x20,0xb0,0xb0,0xf0,0xe0,0xb8,0xf3,0xe8,0xb8,0x44,0x0c,0xb9,0x40,0x1d,0xb9,0xff,0x20,0x2b,0xa6,0x21,0x00,0x09,0x20,0xf8,0xb0,0xd0,0x07,0x20,0x88,0xc1,0xec,0x7f,0x02,0x82,0x60,0x20,0xdf,0xc1,0x85,0x69,0x10,0x82,0x60};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
  b->mpr[4]>=0x68 && b->mpr[4]<=0x87 && b->mpr[5]==0x70 &&
  b->mpr[6]==0x69 && b->mpr[7]==0 &&
  ub0_code(b,0xb0a8,(const uint8_t[]){0x20,0xaa,0xb8,0xa9,7,0x4c,0xa5,0x59},8) &&
  ub0_code(b,0xa262,(const uint8_t[]){0x20,0x6b,0xb0,0x94,0xa0,0,0,0xaa,0xb8},9) &&
  ub0_code(b,0xb8aa,code,sizeof code) &&
  (!called || ub0_code(b,0x21f8,(const uint8_t[]){0xaa,0xb0},2)) &&
  ub0_code(b,0x21fa,(const uint8_t[]){0,0,0x2c,0x42,0x76,0x40},6);
}
static inline bool ub8aa_owns(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && c->pc==0xb0a8 && c->sp==0xf9 && !(c->p&0x28u) && ub8aa_frame(b,false);
}
static inline TheronUsB0Result ub8aa_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !ub8aa_frame(b,cpu->pc!=0xb0a8))
  return UB0_INVALID;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi; TheronUsB0Result r=UB0_STEP;
 if(c.pc==0xb0a8 || c.pc==0xb0ab || c.pc==0xb0ad) {
  if(c.sp!=0xf9) return UB0_INVALID;
  if(c.pc==0xb0a8) {
   if(!ub0_push(b,&c,0xb0) || !ub0_push(b,&c,0xaa)) return UB0_INVALID;
   c.pc=0xb8aa; n=7;
  } else if(c.pc==0xb0ab) { c.a=7; ub0_nz(&c,c.a); c.pc+=2; n=2; }
  else { c.pc=0x59a5; n=4; }
 } else if((c.pc>=0xa62bu && c.pc<=0xa644u) ||
           c.pc==0xa6eau || c.pc==0xa6ecu ||
           (c.pc>=0x5983u && c.pc<=0x59a2u) ||
           (c.pc>=0x59a5u && c.pc<=0x59b8u) ||
           (c.pc>=0xb0f8u && c.pc<=0xb104u)) {
  UbPostResult q=ubpost_step(b,&c,&n);
  if(q==UBPOST_INVALID) return UB0_INVALID;
  if(q==UBPOST_CALL) r=UB0_CALL;
 } else {
  if(c.sp!=0xf7) return UB0_INVALID;
  switch(c.pc) {
  case 0xb8aa: case 0xb8af: case 0xb8b6: case 0xb8bd: case 0xb8cd: case 0xb8d8: {
   uint16_t at=c.pc, target=at==0xb8aa?0xb00b:at==0xb8bd?0xb0b0:
    at==0xb8cd?0xa62b:at==0xb8d8?0xc188:0xc1df, ret=(uint16_t)(at+2);
   if(!ub0_push(b,&c,ret>>8) || !ub0_push(b,&c,(uint8_t)ret)) return UB0_INVALID;
   c.pc=target; n=7;
   if(target==0xc1df) r=UB0_CLIP; else if(target!=0xa62b) r=UB0_CALL;
   break;
  }
  case 0xb8ad: c.pc=(c.p&2u)?0xb8bd:0xb8af; n=(c.p&2u)?4:2; break;
  case 0xb8c0: c.pc=(c.p&2u)?0xb8a2:0xb8c2; n=(c.p&2u)?4:2; break;
  case 0xb8a2:
   if(!ub0_push(b,&c,0xb8) || !ub0_push(b,&c,0xa4)) return UB0_INVALID;
   c.pc=0xc1df; n=7; r=UB0_CLIP; break;
  case 0xb8a9: case 0xb8df:
   if(!ub00_pop(b,&c,&lo) || !ub00_pop(b,&c,&hi) || lo!=0xaa || hi!=0xb0) return UB0_INVALID;
   c.pc=0xb0ab; n=7; break;
  case 0xb8d3:
   if(!ub0_push(b,&c,0xb8) || !ub0_push(b,&c,0xd5)) return UB0_INVALID;
   c.pc=0xb0f8; n=7; break;
  case 0xb8d6: c.pc=(c.p&2u)?0xb8d8:0xb8df; n=(c.p&2u)?2:4; break;
  default: return UB0_INVALID;
  }
 }
 *cpu=c; *cycles=n; return r;
}
static inline bool ub8aa_callback_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xf2 || !b || !b->bound ||
    !ub0_code(b,0xb0a9,(const uint8_t[]){0xaa,0xb8},2) ||
    !ub0_code(b,0xb8e0,(const uint8_t[]){0x20,0xdf,0xc1,0x85,0x69,0x10,0x82,0x60},8) ||
    !ub0_code(b,0x21f6,(const uint8_t[]){0xe0,0xb8,0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40},10)) return false;
 TheronV1ColdCpu c=*cpu;
 if(c.pc==0xb8e0) {
  if(!ub0_push(b,&c,0xb8) || !ub0_push(b,&c,0xe2)) return false;
  c.pc=0xc1df;
 } else if(c.pc==0xb8e7) {
  uint8_t lo,hi;
  if(!ub00_pop(b,&c,&lo) || !ub00_pop(b,&c,&hi) || lo!=0xef || hi!=0xb0) return false;
  c.pc=0xb0f0;
 } else return false;
 *cpu=c; *cycles=7; return true;
}
#endif
