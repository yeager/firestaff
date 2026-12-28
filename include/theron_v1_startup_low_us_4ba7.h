#ifndef THERON_V1_STARTUP_LOW_US_4BA7_H
#define THERON_V1_STARTUP_LOW_US_4BA7_H
#include "theron_v1_startup_low_us_4b45.h"

/* The sprite helper patches the inline bitmap descriptors in resident RAM.
 * Check the instruction window before those descriptors, which are mutable. */
static inline bool theron_v1_startup_low_us_4ba7_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t code[]={
  0xda,0x8d,0xfe,0x4b,0x8c,0x00,0x4c,0x8c,0x3d,0x4c,0x98,0x18,
  0x69,0x08,0x8d,0x08,0x4c,0xc8,0xc8,0x8c,0x21,0x4c,0x8c,0x35,
  0x4c,0xa5,0x8b,0x69,0x04,0xc9,0x0c,0x90,0x06,0xa9,0xff,0x85,
  0x8a,0xa9,0x0b,0x4a,0x66,0x8a,0x4a,0x66,0x8a,0x4a,0x66,0x8a,
  0x4a,0x66,0x8a,0x4a,0x66,0x8a,0xa5,0x8a,0xf0,0x5f,0x8d,0x01,
  0x4c,0x8d,0x09,0x4c,0xc9,0x10,0xb0,0x07,0xa9,0x0c,0x8d,0xfe,
  0x4b,0x80,0x09,0xc9,0x20,0xb0,0x05,0xa9,0x0e,0x8d,0xfe,0x4b,
  0x20,0xae,0x48,
 };
 return theron_v1_startup_low_us_4b45_bank_frame(b) &&
  (lub_word(b,0x21e4,0x4b74) || lub_word(b,0x21e4,0x4b84)) &&
  lus_c12c_bytes(b,0x4ba7,code,sizeof code) &&
  lus_c12c_bytes(b,0x4c40,(const uint8_t[]){0xfa,0x60},2);
}
static inline bool theron_v1_startup_low_us_4ba7_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_4ba7_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,r;
 bool entry=c.pc==0x4ba7 || c.pc==0x4c41;
 if(c.sp!=(entry?0xe3:0xe2)) return false;
 switch(c.pc) {
 case 0x4ba7: if(!lusdt_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
 case 0x4ba8: case 0x4bb5: case 0x4be1: case 0x4be4: case 0x4bed: case 0x4bf8: {
  uint16_t dst=c.pc==0x4ba8?0x4bfe:c.pc==0x4bb5?0x4c08:
   c.pc==0x4be1?0x4c01:c.pc==0x4be4?0x4c09:0x4bfe;
  if(!lub_w(b,dst,c.a)) return false;
  c.pc+=3; n=5; break;
 }
 case 0x4bab: case 0x4bae: case 0x4bba: case 0x4bbd: {
  uint16_t dst=c.pc==0x4bab?0x4c00:c.pc==0x4bae?0x4c3d:
   c.pc==0x4bba?0x4c21:0x4c35;
  if(!lub_w(b,dst,c.y)) return false;
  c.pc+=3; n=5; break;
 }
 case 0x4bb1: c.a=c.y; lub_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x4bb2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x4bb3: case 0x4bc2:
  lub_wait_scan_add(&c,c.pc==0x4bb3?8:4); c.pc+=2; n=2; break;
 case 0x4bb8: case 0x4bb9: ++c.y; lub_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x4bc0: case 0x4bdd:
  if(!lub_r(b,c.pc==0x4bc0?0x208b:0x208a,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0x4bc4: case 0x4be7: case 0x4bf2: {
  uint8_t k=c.pc==0x4bc4?12:c.pc==0x4be7?16:32;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=k)); lub_nz(&c,(uint8_t)(c.a-k));
  c.pc+=2; n=2; break;
 }
 case 0x4bc6: case 0x4be9: case 0x4bf4: {
  uint16_t target=c.pc==0x4bc6?0x4bce:0x4bfb;
  if(c.p&1u ? c.pc!=0x4bc6 : c.pc==0x4bc6) {
   c.pc=target; n=4;
  } else { c.pc+=2; n=2; }
  break;
 }
 case 0x4bc8: case 0x4bcc: case 0x4beb: case 0x4bf6:
  c.a=c.pc==0x4bc8?0xff:c.pc==0x4bcc?0x0b:c.pc==0x4beb?0x0c:0x0e;
  lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4bca: if(!lub_w(b,0x208a,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x4bce: case 0x4bd1: case 0x4bd4: case 0x4bd7: case 0x4bda:
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; lub_nz(&c,c.a);
  ++c.pc; n=2; break;
 case 0x4bcf: case 0x4bd2: case 0x4bd5: case 0x4bd8: case 0x4bdb:
  if(!lub_r(b,0x208a,&v)) return false;
  r=(uint8_t)((v>>1)|((c.p&1u)<<7));
  c.p=(uint8_t)((c.p&~1u)|(v&1u)); lub_nz(&c,r);
  if(!lub_w(b,0x208a,r)) return false;
  c.pc+=2; n=6; break;
 case 0x4bdf: c.pc=(c.p&2u)?0x4c40:0x4be1; n=(c.p&2u)?4:2; break;
 case 0x4bf0: c.pc=0x4bfb; n=4; break;
 case 0x4bfb: if(!lusdt_jsr(b,&c,0x48ae)) return false; n=7; break;
 case 0x4c40: if(!lusdt_pop(b,&c,&c.x)) return false;
  lub_nz(&c,c.x); ++c.pc; n=4; break;
 case 0x4c41: {
  uint8_t lo,hi;
  if(!lusdt_pop(b,&c,&lo) || !lusdt_pop(b,&c,&hi)) return false;
  uint16_t ret=(uint16_t)(lo|((unsigned)hi<<8));
  if(ret!=0x4b74 && ret!=0x4b84) return false;
  c.pc=ret+1u; n=7; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
