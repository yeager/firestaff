#ifndef THERON_V1_STARTUP_LOW_US_WAIT_DRAW_H
#define THERON_V1_STARTUP_LOW_US_WAIT_DRAW_H
#include "theron_v1_startup_low_us_draw.h"

/* Resident $48B6 returns from the IRQ wait at $48BB. The mapper at
 * $450B saves A/P and maps MPR6; the caller then patches its RAM code. */
static inline bool lub_wait_draw_owns(uint16_t pc)
{
 switch(pc) {
 case 0x48bb: case 0x48bd: case 0x48bf: case 0x48c1: case 0x48c3:
 case 0x48c5: case 0x48c6: case 0x48c8:
 case 0x450b: case 0x450c: case 0x450d: case 0x450e: case 0x4510:
 case 0x4512: case 0x4513: case 0x4514:
 case 0x48cb: case 0x48cc: case 0x48ce: case 0x48d0: case 0x48d2:
 case 0x48d5: return true;
 default: return false;
 }
}
static inline bool lub_wait_draw_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t head[]={0xa9,0x07,0xc0,0x80,0x90,0x02,0xa9,0x01,
  0x85,0x07,0xda,0xa9,0x01,0x20,0x0b,0x45,0x8a,0x10,0x04,0xa9,
  0x00,0x80,0x03,0xbd,0x41,0x4f,0x8d,0x05,0x49};
 static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x40,0x68,0x28,0x60};
 static const uint8_t frame[]={0x27,0x46,0x6a,0x97,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 if(!b || !b->bound || !cpu || !cycles || !lub_wait_draw_owns(cpu->pc) ||
    (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[5]!=0x70 || b->mpr[7]!=0 || !lub_eq(b,0x4036,0x50)) return false;
 bool map=cpu->pc>=0x450b && cpu->pc<=0x4514;
 unsigned off=map ? (unsigned)(cpu->pc-0x450b) : 0;
 uint8_t sp=map ? (off==0 ? 0xe6 : off==1 ? 0xe5 : off<=7 ? 0xe4 :
                         off==8 ? 0xe5 : 0xe6) :
    cpu->pc<=0x48c5 ? 0xe9 : 0xe8;
 if(cpu->sp!=sp || b->mpr[6]!=(map && off>=7 ? 0x69 : 0x6a) &&
    !( !map && cpu->pc>=0x48cb && b->mpr[6]==0x69)) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!lub_eq(b,(uint16_t)(0x21ea+i),frame[i])) return false;
 for(unsigned i=0;i<sizeof head;i++)
  if(!lub_eq(b,(uint16_t)(0x48bb+i),head[i])) return false;
 for(unsigned i=0;i<sizeof mapper;i++)
  if(!lub_eq(b,(uint16_t)(0x450b+i),mapper[i])) return false;
 if(map && !lub_word(b,0x21e7,0x48ca)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0x48bb: c.a=7; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x48bd: c.p=(uint8_t)((c.p&~1u)|(c.y>=0x80)); lub_nz(&c,(uint8_t)(c.y-0x80)); c.pc+=2; n=2; break;
 case 0x48bf: c.pc=(c.p&1u)?0x48c1:0x48c3; n=(c.p&1u)?2:4; break;
 case 0x48c1: c.a=1; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x48c3: if(!lub_w(b,0x2007,c.a)) return false; c.pc+=2; n=4; break;
 case 0x48c5: if(!lusdt_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
 case 0x48c6: c.a=1; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x48c8: if(!lusdt_jsr(b,&c,0x450b)) return false; n=7; break;
 case 0x450b: if(!lusdt_push(b,&c,(uint8_t)(c.p|0x10))) return false; ++c.pc; n=3; break;
 case 0x450c: if(!lusdt_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 0x450d: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x450e: {
  if(!lub_r(b,0x2000,&v) || v!=0x68) return false;
  uint8_t old=c.a; unsigned sum=(unsigned)old+v+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
   ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 0x4510: if(c.a!=0x69 || !theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0x4512: if(!lusdt_pop(b,&c,&c.a)) return false; lub_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x4513: if(!lusdt_pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
 case 0x4514: if(!lusdt_pop(b,&c,&lo) || !lusdt_pop(b,&c,&hi) || lo!=0xca || hi!=0x48)
  return false; c.pc=0x48cb; n=7; break;
 case 0x48cb: c.a=c.x; lub_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x48cc: c.pc=(c.p&0x80u)?0x48ce:0x48d2; n=(c.p&0x80u)?2:4; break;
 case 0x48ce: c.a=0; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x48d0: c.pc=0x48d5; n=4; break;
 case 0x48d2: if(!lub_r(b,(uint16_t)(0x4f41u+c.x),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x48d5: if(!lub_w(b,0x4905,c.a)) return false; c.pc+=3; n=5; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
