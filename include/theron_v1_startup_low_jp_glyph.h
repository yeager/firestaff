#ifndef THERON_V1_STARTUP_LOW_JP_GLYPH_H
#define THERON_V1_STARTUP_LOW_JP_GLYPH_H
#include "theron_v1_startup_low_us_glyph.h"

/* The JP inline glyph descriptor is consumed by the same helper as US,
 * with different caller and wrapper addresses. Stop at the wrapper body. */
static inline bool theron_v1_startup_low_jp_glyph_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 static const uint8_t call[]={0x20,0x3a,0x5e,0x03,0x04};
 static const uint8_t next_call[]={0x20,0x3a,0x5e};
 static const uint8_t wrapper[]={0x20,0x81,0x59};
 static const uint8_t helper[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !lus_eq(b,0x4036,0x4a)) return false;
 for(unsigned i=0;i<sizeof outer;i++) if(!lus_eq(b,(uint16_t)(0x21efu+i),outer[i])) return false;
 for(unsigned i=0;i<sizeof call;i++) if(!lus_eq(b,(uint16_t)(0xdaa0u+i),call[i])) return false;
 for(unsigned i=0;i<sizeof wrapper;i++) if(!lus_eq(b,(uint16_t)(0x5e3au+i),wrapper[i])) return false;
 for(unsigned i=0;i<sizeof helper;i++) if(!lus_eq(b,(uint16_t)(0x5981u+i),helper[i])) return false;
 uint16_t pc=cpu->pc, u=(uint16_t)(pc+2u);
 bool helper_pc=pc>=0x5981u && pc<=0x59a0u;
 uint8_t sp=(pc==0xdaa0 || pc==0xdaa7)?0xee:pc==0x5e3a?0xec:
  pc==0x5981?0xea:pc==0x5982?0xeb:
  u<=0x5991?0xec:u<=0x5994?0xed:u<=0x5997?0xee:
  u==0x5998?0xed:0xec;
 if((pc!=0xdaa0 && pc!=0xdaa7 && pc!=0x5e3a && !helper_pc) || cpu->sp!=sp) return false;
 bool next_raw=lus_eq(b,0x21ed,0xa9) && lus_eq(b,0x21ee,0xda);
 bool first_raw=lus_eq(b,0x21ed,0xa2) && lus_eq(b,0x21ee,0xda);
 if(pc==0xdaa7) {
  if(!lus_eq(b,0x2003,0xa7) || !lus_eq(b,0x2004,0xda) || b->mpr[5]!=0x70u)
   return false;
  for(unsigned i=0;i<sizeof next_call;i++)
   if(!lus_eq(b,(uint16_t)(0xdaa7u+i),next_call[i])) return false;
 }
 if(pc==0x5e3a && !(first_raw || next_raw)) return false;
 if(pc==0x5981 && (!lus_eq(b,0x21eb,0x3c) || !lus_eq(b,0x21ec,0x5e) ||
                    !(first_raw || next_raw))) return false;
 if(helper_pc && u>=0x598d && (!lus_eq(b,0x2003,0x3d) || !lus_eq(b,0x2004,0x5e)))
  return false;
 if(helper_pc && u>=0x5997 &&
    ((!lus_eq(b,0x2001,0xa2) && !lus_eq(b,0x2001,0xa9)) || !lus_eq(b,0x2002,0xda)))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if(pc==0xdaa0 || pc==0xdaa7) {
  if(!lus_push(b,&c,0xda) || !lus_push(b,&c,pc==0xdaa0?0xa2:0xa9)) return false;
  c.pc=0x5e3a; n=7;
 } else if(pc==0x5e3a) {
  if(!lus_push(b,&c,0x5e) || !lus_push(b,&c,0x3c)) return false;
  c.pc=0x5981; n=7;
 } else switch(u) {
 case 0x5983: case 0x5984:
  if(!lus_pop(b,&c,u==0x5983?&c.x:&c.y)) return false;
  lus_nz(&c,u==0x5983?c.x:c.y); ++c.pc; n=4; break;
 case 0x5985: ++c.x; lus_nz(&c,c.x); ++c.pc; n=2; break;
 case 0x5986: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
 case 0x5988: ++c.y; lus_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x5989: case 0x598b:
  if(!lus_w(b,u==0x5989?0x2003:0x2004,u==0x5989?c.x:c.y)) return false;
  c.pc+=2; n=4; break;
 case 0x598d: case 0x598f:
  if(!lus_r(b,u==0x598d?0x2001:0x2002,u==0x598d?&c.x:&c.y)) return false;
  lus_nz(&c,u==0x598d?c.x:c.y); c.pc+=2; n=4; break;
 case 0x5991: case 0x5994:
  if(!lus_pop(b,&c,&c.a)) return false;
  lus_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x5992: case 0x5995:
  if(!lus_w(b,u==0x5992?0x2001:0x2002,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x5997: case 0x5998:
  if(!lus_push(b,&c,u==0x5997?c.y:c.x)) return false;
  ++c.pc; n=3; break;
 case 0x5999: c.y=1; lus_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0x599b: case 0x599f:
  if(!lus_r(b,0x2001,&lo) || !lus_r(b,0x2002,&hi) ||
     !lus_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  lus_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0x599d: c.x=c.a; lus_nz(&c,c.x); ++c.pc; n=2; break;
 case 0x599e: ++c.y; lus_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x59a1: c.y=c.a; lus_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x59a2:
  if(!lus_r(b,0x2003,&lo) || !lus_r(b,0x2004,&hi) ||
     (lo|((unsigned)hi<<8))!=0x5e3du) return false;
  c.pc=0x5e3d; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
