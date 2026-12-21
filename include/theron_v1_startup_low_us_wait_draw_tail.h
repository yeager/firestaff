#ifndef THERON_V1_STARTUP_LOW_US_WAIT_DRAW_TAIL_H
#define THERON_V1_STARTUP_LOW_US_WAIT_DRAW_TAIL_H
#include "theron_v1_startup_low_us_wait_draw.h"

static inline bool lub_wait_draw_tail_owns(uint16_t pc)
{
 switch(pc) {
 case 0x48d8: case 0x48d9: case 0x48db: case 0x48dc: case 0x48df:
 case 0x48e2: case 0x48e5: case 0x48e8: case 0x48eb: case 0x48ee:
 case 0x48f0: case 0x48f3: case 0x48f6: case 0x48f9: case 0x48fc:
 case 0x48ff: case 0x4902: case 0x48ae: case 0x48b0: case 0x48b3:
 case 0x4501: case 0x4502: case 0x4503: case 0x4504: case 0x4506:
 case 0x4508: case 0x4509: case 0x450a: return true;
 default: return false;
 }
}
/* $48D8 patches the resident drawing arguments in $4905..$4916.
 * The $48AE wrapper maps MPR5 and jumps to $B9A3. The latter is a
 * separate bitmap owner. Keep its actual JSR frame on the stack. */
static inline bool lub_wait_draw_tail(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x98,0x10,0x01,0xc2,0xb9,0x19,0x49,
  0x8d,0x06,0x49,0x8d,0x15,0x49,0xb9,0x1d,0x49,0x8d,0x07,0x49,
  0x8d,0x16,0x49,0xa6,0x8a,0xbd,0x21,0x49,0x8d,0x11,0x49,
  0xbd,0x25,0x49,0x8d,0x12,0x49,0xbd,0x29,0x49,0x8d,0x13,0x49,
  0x20,0xae,0x48};
 static const uint8_t wrapper[]={0xa9,0x08,0x20,0x01,0x45,0x4c,0xa3,0xb9};
 static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
 static const uint8_t frame[]={0x27,0x46,0x6a,0x97,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 if(!b || !b->bound || !cpu || !cycles || !lub_wait_draw_tail_owns(cpu->pc) ||
    (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 || !lub_eq(b,0x4036,0x50)) return false;
 bool map=cpu->pc>=0x4501 && cpu->pc<=0x450a;
 bool wrap=cpu->pc==0x48ae || cpu->pc==0x48b0 || cpu->pc==0x48b3;
 unsigned off=map ? (unsigned)(cpu->pc-0x4501) : 0;
 uint8_t sp=map ? (off==0 ? 0xe4 : off==1 ? 0xe3 :
     off<=7 ? 0xe2 : off==8 ? 0xe3 : 0xe4) : wrap ? 0xe6 : 0xe8;
 if(cpu->sp!=sp || b->mpr[5]!=((cpu->pc==0x4509 || cpu->pc==0x450a ||
     cpu->pc==0x48b3) ? 0x70 : 0x70)) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!lub_eq(b,(uint16_t)(0x21ea+i),frame[i])) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0x48d8+i),code[i])) return false;
 for(unsigned i=0;i<sizeof wrapper;i++)
  if(!lub_eq(b,(uint16_t)(0x48ae + i),wrapper[i])) return false;
 for(unsigned i=0;i<sizeof mapper;i++)
  if(!lub_eq(b,(uint16_t)(0x4501+i),mapper[i])) return false;
 if((map || wrap) && !lub_word(b,0x21e7,0x4904)) return false;
 if(map && !lub_word(b,0x21e5,0x48b2)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0x48d8: c.a=c.y; lub_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x48d9: c.pc=(c.p&0x80u)?0x48db:0x48dc; n=(c.p&0x80u)?2:4; break;
 case 0x48db: c.y=0; ++c.pc; n=2; break;
 case 0x48dc: case 0x48e5: case 0x48f0: case 0x48f6: case 0x48fc: {
  uint16_t base=c.pc==0x48dc?0x4919:c.pc==0x48e5?0x491d:
    c.pc==0x48f0?0x4921:c.pc==0x48f6?0x4925:0x4929;
  if(!lub_r(b,(uint16_t)(base+(c.pc>=0x48f0?c.x:c.y)),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 0x48df: case 0x48e2: case 0x48e8: case 0x48eb:
 case 0x48f3: case 0x48f9: case 0x48ff: {
  uint16_t dst=c.pc==0x48df?0x4906:c.pc==0x48e2?0x4915:
    c.pc==0x48e8?0x4907:c.pc==0x48eb?0x4916:
    c.pc==0x48f3?0x4911:c.pc==0x48f9?0x4912:0x4913;
  if(!lub_w(b,dst,c.a)) return false; c.pc+=3; n=5; break;
 }
 case 0x48ee: if(!lub_r(b,0x208a,&c.x)) return false;
  lub_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0x4902: if(!lusdt_jsr(b,&c,0x48ae)) return false; n=7; break;
 case 0x48ae: c.a=8; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x48b0: if(!lusdt_jsr(b,&c,0x4501)) return false; n=7; break;
 case 0x4501: if(!lusdt_push(b,&c,(uint8_t)(c.p|0x10))) return false;
  ++c.pc; n=3; break;
 case 0x4502: if(!lusdt_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 0x4503: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x4504: {
  if(!lub_r(b,0x2000,&v) || v!=0x68) return false;
  uint8_t old=c.a; unsigned sum=(unsigned)old+v+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
   ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 0x4506: if(c.a!=0x70 || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a))
  return false; c.pc+=2; n=5; break;
 case 0x4508: if(!lusdt_pop(b,&c,&c.a)) return false;
  lub_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x4509: if(!lusdt_pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
 case 0x450a: if(!lusdt_pop(b,&c,&lo) || !lusdt_pop(b,&c,&hi) ||
   lo!=0xb2 || hi!=0x48) return false; c.pc=0x48b3; n=7; break;
 case 0x48b3: c.pc=0xb9a3; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
