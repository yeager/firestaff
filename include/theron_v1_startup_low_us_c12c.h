#ifndef THERON_V1_STARTUP_LOW_US_C12C_H
#define THERON_V1_STARTUP_LOW_US_C12C_H

#include "theron_v1_native_game_command.h"

/* The $C650 -> $C12C call retains both local returns and the
 * $DBBF caller. $4540 consumes the inline length byte at $C12F.
 * The shared helper handles the middle of the transfer. */
static inline bool lus_c12c_read(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static inline bool lus_c12c_write(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static inline bool lus_c12c_bytes(TheronV1SceneColdMappedBus *b,uint16_t a,
    const uint8_t *p,unsigned n)
{
 uint8_t v;
 for(unsigned i=0;i<n;i++)
  if(!lus_c12c_read(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
 return true;
}
static inline uint16_t lus_c12c_stack(uint8_t sp,unsigned off)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+off)); }
static inline bool lus_c12c_word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t w)
{
 uint8_t lo,hi;
 return lus_c12c_read(b,a,&lo) && lus_c12c_read(b,(uint16_t)(a+1),&hi) &&
     (lo|((unsigned)hi<<8))==w;
}
static inline bool lus_c12c_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t call[]={0x20,0x40,0x45,0x06,0xa9,0x01,0x85,0xbb,
  0xad,0x1b,0x2e,0xc9,0xff,0xd0,0x08,0xad,0x1c,0x2e,0xc9,0xff,0xd0,0x01,0x60};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[5]==0x70 && b->mpr[6]==0x6a && b->mpr[7]==0 &&
  lus_c12c_word(b,0x21eb,0xc6c0) &&
  lus_c12c_word(b,0x21ed,0xdbbf) &&
  lus_c12c_bytes(b,0x21ef,outer,sizeof outer) &&
  lus_c12c_bytes(b,0xc12c,call,sizeof call) &&
  lus_c12c_bytes(b,0xc650,(const uint8_t[]){0x20,0x2c,0xc1},3) &&
  lus_c12c_bytes(b,0xc6be,(const uint8_t[]){0x20,0x50,0xc6},3);
}
static inline void lus_c12c_nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }

/* Owns the initial call, the shared inline transfer, and the short
 * post-transfer test. Other $C143+ paths and $457E are explicit handoffs. */
static inline bool theron_v1_startup_low_us_c12c_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !lus_c12c_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc==0xc12c) {
  if(c.sp!=0xe8 || !lus_c12c_word(b,0x21e9,0xc652) ||
     !lus_c12c_write(b,lus_c12c_stack(c.sp,0),0xc1)) return false;
  --c.sp;
  if(!lus_c12c_write(b,lus_c12c_stack(c.sp,0),0x2e)) return false;
  --c.sp; c.pc=0x4540; n=7;
 } else if(c.pc==0x4540) {
  if(c.sp!=0xe6 || !lus_c12c_word(b,0x21e7,0xc12e) ||
     !lus_c12c_write(b,0x20d8,c.a)) return false;
  c.pc+=2; n=4;
 } else if(c.pc>=0x4542 && c.pc<0x457d) {
  if(!theron_v1_native_game_command_helper_step(b,&c,false,&n)) return false;
 } else if(c.pc==0x457d) {
  if(c.sp!=0xe4 || !lus_c12c_word(b,0x21e5,0xc12f) ||
     !lus_c12c_word(b,0x21e7,0x457d)) return false;
  c.sp+=2; c.pc=0xc130; n=7;
 } else {
  if(c.sp!=0xe6 || !lus_c12c_word(b,0x21e7,0x457d)) return false;
  switch(c.pc) {
  case 0xc130: c.a=1; lus_c12c_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xc132: if(!lus_c12c_write(b,0x20bb,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xc134: case 0xc13b:
   if(!lus_c12c_read(b,c.pc==0xc134?0x2e1b:0x2e1c,&c.a)) return false;
   lus_c12c_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0xc137: case 0xc13e:
   v=(uint8_t)(c.a-0xffu);
   c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu)); lus_c12c_nz(&c,v);
   c.pc+=2; n=2; break;
  case 0xc139: case 0xc140:
   if(!(c.p&2u)) { c.pc=0xc143; n=4; }
   else { c.pc+=2; n=2; } break;
  case 0xc142:
   if(!lus_c12c_read(b,lus_c12c_stack(c.sp,1),&lo) ||
      !lus_c12c_read(b,lus_c12c_stack(c.sp,2),&hi) ||
      (lo|((unsigned)hi<<8))!=0x457d) return false;
   c.sp+=2; c.pc=0x457e; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
