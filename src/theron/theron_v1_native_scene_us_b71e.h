#ifndef THERON_V1_NATIVE_SCENE_US_B71E_H
#define THERON_V1_NATIVE_SCENE_US_B71E_H
#include "theron_v1_native_scene_us_b651.h"
/* The seventh scene descriptor selects $B71E. */
static inline bool ub71_frame(TheronV1SceneColdMappedBus *b,bool called)
{
 static const uint8_t code[]={
  0xa5,0x47,0x8d,0x3f,0x29,0xc9,0x00,0xd0,0x19,0x64,0x0a,0x20,
  0xdf,0xc1,0x0d,0x72,0x11,0x81,0xa5,0x4f,0xa2,0x0c,0x20,0xbf,
  0xad,0xf0,0x06,0x20,0x2b,0xa6,0x00,0x00,0x06,0x60,0xa2,0x07,
  0x20,0x32,0xac,0x20,0x0b,0xb0,0xf0,0x0e,0x20,0xdf,0xc1,0xc8,
  0x6a,0x0f,0x82,0x20,0xdf,0xc1,0xc8,0x6a,0x0f,0x83,0x20,0xb0,
  0xb0,0xf1,0x80,0xb7,0x44,0xd8,0xb7,0x40,0xe9,0xb7,0xf3,0xb4,
  0xb7,0xff,0xad,0x1c,0x27,0xd0,0x06,0x20,0x2b,0xa6,0x21,0x34,
  0x06,0x20,0xf8,0xb0,0xd0,0x07,0x20,0x88,0xc1,0x0d,0x72,0x11,
  0x82,0x60
 };
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
  b->mpr[4]>=0x68 && b->mpr[4]<=0x87 && b->mpr[5]==0x70 &&
  b->mpr[6]==0x69 && b->mpr[7]==0 &&
  ub0_code(b,0xb0a8,(const uint8_t[]){0x20,0x1e,0xb7,0xa9,7,0x4c,0xa5,0x59},8) &&
  ub0_code(b,0xa247,(const uint8_t[]){0x20,0x6b,0xb0,0x94,0xa0,1,0,0x1e,0xb7},9) &&
  ub0_code(b,0xb71e,code,sizeof code) &&
  (!called || ub0_code(b,0x21f8,(const uint8_t[]){0xaa,0xb0},2)) &&
  ub0_code(b,0x21fa,(const uint8_t[]){0,0,0x2c,0x42,0x76,0x40},6);
}
static inline bool ub71_owns(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && c->pc==0xb0a8 && c->sp==0xf9 && !(c->p&0x28u) && ub71_frame(b,false);
}
static inline TheronUsB0Result ub71_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !ub71_frame(b,cpu->pc!=0xb0a8u))
  return UB0_INVALID;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi; TheronUsB0Result r=UB0_STEP;
 if(c.pc==0xb0a8u || c.pc==0xb0abu || c.pc==0xb0adu) {
  if(c.sp!=0xf9u) return UB0_INVALID;
  if(c.pc==0xb0a8u) {
   if(!ub0_push(b,&c,0xb0) || !ub0_push(b,&c,0xaa)) return UB0_INVALID;
   c.pc=0xb71e; n=7;
  } else if(c.pc==0xb0abu) { c.a=7; ub0_nz(&c,c.a); c.pc+=2; n=2; }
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
  if(c.sp!=0xf7u) return UB0_INVALID;
  switch(c.pc) {
  case 0xb71e: case 0xb730:
   if(!theron_v1_scene_cold_bus_read(b,c.pc==0xb71eu?0x2047:0x204f,&c.a)) return UB0_INVALID;
   ub0_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xb720:
   if(!theron_v1_scene_cold_bus_write(b,0x293f,c.a)) return UB0_INVALID;
   c.pc+=3; n=5; break;
  case 0xb723:
   c.p|=1u; ub0_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xb725: c.pc=(c.p&2u)?0xb727u:0xb740u; n=(c.p&2u)?2:4; break;
  case 0xb727:
   if(!theron_v1_scene_cold_bus_write(b,0x200a,0)) return UB0_INVALID;
   c.pc+=2; n=4; break;
  case 0xb732: case 0xb740:
   c.x=c.pc==0xb732u?0x0c:7; ub0_nz(&c,c.x); c.pc+=2; n=2; break;
  case 0xb737: c.pc=(c.p&2u)?0xb73fu:0xb739u; n=(c.p&2u)?4:2; break;
  default: /* JSR sites below */
   switch(c.pc) {
   case 0xb729: case 0xb734: case 0xb739: case 0xb742: case 0xb745:
   case 0xb74a: case 0xb751: case 0xb758: case 0xb76d: case 0xb778: {
    uint16_t at=c.pc, target=at==0xb729u || at==0xb74au || at==0xb751u?0xc1dfu:
     at==0xb734u?0xadbfu:at==0xb739u || at==0xb76du?0xa62bu:
     at==0xb742u?0xac32u:at==0xb745u?0xb00bu:at==0xb758u?0xb0b0u:0xc188u;
    uint16_t ret=(uint16_t)(at+2u);
    if(!ub0_push(b,&c,(uint8_t)(ret>>8)) || !ub0_push(b,&c,(uint8_t)ret)) return UB0_INVALID;
    c.pc=target; n=7;
    if(target==0xc1dfu) r=UB0_CLIP;
    else if(target==0xadbfu) r=UB0_DRAW;
    else if(target!=0xa62bu) r=UB0_CALL;
    break;
   }
   default: return UB0_INVALID;
   }
   break;
  case 0xb73f: case 0xb77f:
   if(!ub00_pop(b,&c,&lo) || !ub00_pop(b,&c,&hi) || lo!=0xaa || hi!=0xb0) return UB0_INVALID;
   c.pc=0xb0ab; n=7; break;
  case 0xb748: c.pc=(c.p&2u)?0xb758u:0xb74au; n=(c.p&2u)?4:2; break;
  case 0xb768:
   if(!theron_v1_scene_cold_bus_read(b,0x271c,&c.a)) return UB0_INVALID;
   ub0_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0xb76b: c.pc=(c.p&2u)?0xb76du:0xb773u; n=(c.p&2u)?2:4; break;
  case 0xb773:
   if(!ub0_push(b,&c,0xb7) || !ub0_push(b,&c,0x75)) return UB0_INVALID;
   c.pc=0xb0f8; n=7; break;
  case 0xb776: c.pc=(c.p&2u)?0xb778u:0xb77fu; n=(c.p&2u)?2:4; break;
  }
 }
 *cpu=c; *cycles=n; return r;
}
#endif
