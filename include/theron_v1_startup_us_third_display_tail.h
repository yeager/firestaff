#ifndef THERON_V1_STARTUP_US_THIRD_DISPLAY_TAIL_H
#define THERON_V1_STARTUP_US_THIRD_DISPLAY_TAIL_H
#include "theron_v1_startup_us_display_glyph.h"

/* The third selected display returns to one of two local BSR callers.
 * The BSR word may be overwritten by the next BSR, so qualify the
 * surviving far frame independently of that temporary stack word. */
static inline bool lus_third_display_tail_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x7d,0x45,0x27,0x46,0x6a,0x43,0xdb,
  0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,
  0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t code[]={0x44,0x1d,0xa6,0xbb,0xbd,0x98,0x29,0x85,0x8a,
  0xbd,0x9c,0x29,0x85,0x8b,0xbd,0xa0,0x29,0x85,0x8c,
  0xbd,0xa4,0x29,0x85,0x8d,0xa0,0x82,0x44,0x03,0xa6,0xbb,0x60,
  0xa2,0x37,0xa9,0x04,0x20,0x40,0x45};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x6c || b->mpr[7]!=0 ||
    !gr_eq(b,0x4036,0x50) || !gr_code(b,0x21e8,outer,sizeof outer) ||
    !gr_code(b,0xd183,code,sizeof code)) return false;
 return gr_code(b,0xd1e8,(const uint8_t[]){0x20,0x60,0x5e},3);
}
static inline bool lus_third_display_tail_owns(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 if(!c || !lus_third_display_tail_frame(b)) return false;
 if(c->pc==0xd1a2u || c->pc==0xd1a4u || c->pc==0xd1a6u)
  return c->sp==0xe5u && gr_word(b,0x21e6,0xd19eu);
 if(c->pc==0xd1a1u)
  return c->sp==0xe7u && gr_word(b,0x21e8,0x457du);
 if(c->pc==0xd185u || c->pc==0xd187u || c->pc==0xd18au ||
    c->pc==0xd18cu || c->pc==0xd18fu || c->pc==0xd191u ||
    c->pc==0xd194u || c->pc==0xd196u || c->pc==0xd199u ||
    c->pc==0xd19bu || c->pc==0xd19du || c->pc==0xd19fu)
  return c->sp==0xe7u &&
   (gr_word(b,0x21e6,0xd184u) || gr_word(b,0x21e6,0xd19eu));
 return false;
}
static inline bool lus_third_display_tail_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !lus_third_display_tail_owns(b,cpu)) return false;
 bool sub=cpu->pc==0xd1a2u || cpu->pc==0xd1a4u || cpu->pc==0xd1a6u;
 if(cpu->sp!=(sub?0xe5u:0xe7u) ||
    (sub && !gr_word(b,0x21e6,0xd19eu))) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xd185: case 0xd19f:
  if(!theron_v1_scene_cold_bus_read(b,0x20bb,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xd187: case 0xd18c: case 0xd191: case 0xd196: {
  static const uint16_t at[]={0x2998,0x299c,0x29a0,0x29a4};
  unsigned index=(c.pc-0xd187u)/5u;
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(at[index]+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 0xd18a: case 0xd18f: case 0xd194: case 0xd199:
  if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x208au+(c.pc-0xd18au)/5u),c.a))
   return false;
  c.pc+=2; n=4; break;
 case 0xd19b: c.y=0x82; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xd19d:
  if(!gr_push(b,&c,0xd1) || !gr_push(b,&c,0x9e)) return false;
  c.pc=0xd1a2; n=8; break;
 case 0xd1a2: c.x=0x37; gr_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xd1a4: c.a=4; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd1a6: if(!gr_jsr(b,&c,0x4540)) return false; n=7; break;
 case 0xd1a1: {
  uint8_t lo,hi;
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
