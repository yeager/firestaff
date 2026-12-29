#ifndef THERON_V1_NATIVE_SCENE_US_AC32_H
#define THERON_V1_NATIVE_SCENE_US_AC32_H
#include "theron_v1_native_scene_us_b584.h"
#include "theron_v1_native_scene_us_render.h"

/* $B5AA calls the US lookup at $AC32. Its inline clip descriptor at
 * $AC86 is written by the lookup itself. */
static inline bool ubac32_frame(TheronV1SceneColdMappedBus *b)
{
 return (ub584_frame(b,0xf7,true) ||
  ((ub0_code(b,0xb0a9,(const uint8_t[]){0x51,0xb6},2) ||
    ub0_code(b,0xb0a9,(const uint8_t[]){0x1e,0xb7},2)) &&
   ub0_code(b,0x21f8,(const uint8_t[]){0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40},8))) &&
  ((ub0_code(b,0x21f6,(const uint8_t[]){0xac,0xb5},2) &&
    ub0_code(b,0xb5aa,(const uint8_t[]){0x20,0x32,0xac},3)) ||
   (ub0_code(b,0x21f6,(const uint8_t[]){0x79,0xb6},2) &&
    ub0_code(b,0xb677,(const uint8_t[]){0x20,0x32,0xac},3) &&
    ub0_code(b,0xb0a9,(const uint8_t[]){0x51,0xb6},2)) ||
   (ub0_code(b,0x21f6,(const uint8_t[]){0x44,0xb7},2) &&
    ub0_code(b,0xb742,(const uint8_t[]){0x20,0x32,0xac},3) &&
    ub0_code(b,0xb0a9,(const uint8_t[]){0x1e,0xb7},2)));
}
static inline bool ubac32_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool *clip,bool *done)
{
 static const uint8_t code[]={
  0xa5,0x4d,0xf0,0x54,0xda,0xa8,0xa9,0x0c,0x20,0xed,0x44,
  0xa5,0x29,0x0a,0xaa,0xbd,0xff,0x69,0x85,0x14,0xbd,0x00,0x6a,
  0x85,0x15,0x88,0xb1,0x14,0x0a,0x85,0x14,0x0a,0x18,0x65,0x14,
  0x85,0x14,0xa9,0x0c,0x20,0xed,0x44,0xfa,0xda,0xbd,0x0d,0x70,
  0x18,0x65,0x14,0xaa,0xbd,0x16,0x70,0x8d,0x86,0xac,0xbd,0x1c,
  0x70,0x8d,0x87,0xac,0xbd,0x22,0x70,0x8d,0x88,0xac,0xfa,0xbd,
  0x28,0x70,0x8d,0x89,0xac,0xa9,1,0x20,0x0b,0x45,0x20,0xdf,0xc1};
 if(!cpu || !cycles || !clip || !done || (cpu->p&0x28u) ||
    !ubac32_frame(b) || !ub0_code(b,0xac32,code,sizeof code) ||
    !ub0_code(b,0xac8a,(const uint8_t[]){0x60},1)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 *clip=false; *done=false;
 bool saved=(c.pc>=0xac37u && c.pc<=0xac5cu) || (c.pc>=0xac5eu && c.pc<=0xac77u);
 if(c.sp!=(saved?0xf4u:0xf5u)) return false;
 switch(c.pc) {
 case 0xac32:
  if(!(ub0_code(b,0x21f6,(const uint8_t[]){0xac,0xb5},2) ||
       ub0_code(b,0x21f6,(const uint8_t[]){0x79,0xb6},2) ||
       ub0_code(b,0x21f6,(const uint8_t[]){0x44,0xb7},2)) ||
     !theron_v1_scene_cold_bus_read(b,0x204d,&c.a)) return false;
  ub0_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xac34: c.pc=(c.p&2u)?0xac8au:0xac36u; n=(c.p&2u)?4:2; break;
 case 0xac36: case 0xac5d:
  if(!ub0_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
 case 0xac37: c.y=c.a; ub0_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xac38: case 0xac57: c.a=0x0c; ub0_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xac3a: case 0xac59:
  if(!jb29_mapper(b,&c,0x44ed,3)) return false; n=39; break;
 case 0xac3d: if(!theron_v1_scene_cold_bus_read(b,0x2029,&c.a)) return false;
  ub0_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xac3f: case 0xac51:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; ub0_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xac40: case 0xac64: c.x=c.a; ub0_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xac41: case 0xac46: case 0xac5e: case 0xac65:
 case 0xac6b: case 0xac71: case 0xac78: {
  uint16_t base=c.pc==0xac41?0x69ff:c.pc==0xac46?0x6a00:
   c.pc==0xac5e?0x700d:c.pc==0xac65?0x7016:c.pc==0xac6b?0x701c:
   c.pc==0xac71?0x7022:0x7028;
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+c.x),&c.a)) return false;
  ub0_nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 0xac44: case 0xac49:
  if(!theron_v1_scene_cold_bus_write(b,c.pc==0xac44?0x2014:0x2015,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xac4b: --c.y; ub0_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xac4c:
  if(!theron_v1_scene_cold_bus_read(b,0x2014,&lo) ||
     !theron_v1_scene_cold_bus_read(b,0x2015,&hi) ||
     !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  ub0_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0xac4e: case 0xac50:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; ub0_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xac4f: case 0xac55:
  if(!theron_v1_scene_cold_bus_write(b,0x2014,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xac52: case 0xac61: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xac53: case 0xac62: {
  if(!theron_v1_scene_cold_bus_read(b,0x2014,&v)) return false;
  unsigned sum=c.a+v+(c.p&1u); uint8_t old=c.a; c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
  ub0_nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 0xac5c: case 0xac77:
  if(!jb29_pop(b,&c,&c.x)) return false; ub0_nz(&c,c.x); ++c.pc; n=4; break;
 case 0xac68: case 0xac6e: case 0xac74: case 0xac7b: {
  uint16_t addr=c.pc==0xac68?0xac86:c.pc==0xac6e?0xac87:c.pc==0xac74?0xac88:0xac89;
  if(!theron_v1_scene_cold_bus_write(b,addr,c.a)) return false;
  c.pc+=3; n=5; break;
 }
 case 0xac7e: c.a=1; ub0_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xac80: if(!jb29_mapper(b,&c,0x450b,6)) return false; n=39; break;
 case 0xac83:
  if(!ub0_push(b,&c,0xac) || !ub0_push(b,&c,0x85)) return false;
  c.pc=0xc1df; n=7; *clip=true; break;
 case 0xac8a:
  if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) ||
     !((lo==0xac && hi==0xb5)||(lo==0x79 && hi==0xb6)||(lo==0x44 && hi==0xb7))) return false;
  c.pc=lo==0xac?0xb5ad:lo==0x79?0xb67a:0xb745; n=7; *done=true; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
