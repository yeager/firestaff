#ifndef THERON_V1_STARTUP_LOW_JP_QUOTIENT_RETURN_H
#define THERON_V1_STARTUP_LOW_JP_QUOTIENT_RETURN_H
#include "theron_v1_startup_low_jp_product_return.h"

/* The quotient is capped at $19 before the coordinate setup resumes.
 * The BSR caller's return remains below the division frame. */
static inline bool gr_low_jp_quotient_return_owns(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t tail[]={0x8a,0xc9,0x1a,0x90,0x02,0xa9,0x19,0xa6,0xbb,0x60};
 static const uint8_t caller[]={0x8d,0xb4,0x28,0x9c,0xb5,0x28,0xa9,0x00,
  0xdd,0x87,0x29,0xa9,0x00,0xfd,0x8b,0x29,0xb0,0x07,0xa9,0x10,0x44,0x35};
 if(!c || (c->p&0x28u) || !gr_low_jp_return_outer(b) ||
    b->mpr[5]!=0x70u || !gr_code(b,0xd9f1,tail,sizeof tail) ||
    !gr_code(b,0xd979,caller,sizeof caller) ||
    !gr_word(b,0x21eb,0x4577u) || !gr_word(b,0x21ed,0xdae8u)) return false;
 if(c->pc>=0xd9f1u && c->pc<=0xd9fau)
  return c->sp==0xe8u && (gr_word(b,0x21e9,0xd978u) ||
   (gr_word(b,0x21e9,0xd98eu) && gr_code(b,0xd98d,(const uint8_t[]){0x44,0x35},2)) ||
   (gr_word(b,0x21e9,0xd9b6u) && gr_code(b,0xd9b5,(const uint8_t[]){0x44,0x0d},2)));
 if(c->pc>=0xd979u && c->pc<=0xd98bu) return c->sp==0xeau;
 if(c->pc==0xd9b7u)
  return c->sp==0xeau && gr_code(b,0xd9b5,(const uint8_t[]){0x44,0x0d,0x8d,0xb6,0x28},5);
 static const uint8_t third[]={0xbd,0x9f,0x29,0xdd,0x97,0x29,0xbd,0xa3,0x29,
   0xfd,0x9b,0x29,0xb0,0x04,0xa9,0x19,0x80,0x04,0xa9,0x20,0x44,0x0d,0x8d,0xb6,0x28};
 if(c->pc>=0xd9a1u && c->pc<=0xd9b3u)
  return c->sp==0xeau && gr_code(b,0xd9a1,third,sizeof third);
 if(c->pc>=0xd98fu && c->pc<=0xd99fu)
  return c->sp==0xeau && gr_code(b,0xd98d,(const uint8_t[]){0x44,0x35,0x8d,0xb5,0x28,
   0x9c,0xb6,0x28,0xa9,0x00,0xdd,0x97,0x29,0xa9,0x00,0xfd,0x9b,0x29,0xb0,0x19},20);
 return false;
}
static inline bool gr_low_jp_quotient_return_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_quotient_return_owns(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0xd9f1: c.a=c.x; gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xd9f2:
  c.p=(uint8_t)((c.p&~1u)|(c.a>=0x1au)); gr_nz(&c,(uint8_t)(c.a-0x1au));
  c.pc+=2; n=2; break;
 case 0xd9f4: c.pc=(c.p&1u)?0xd9f6:0xd9f8; n=(c.p&1u)?2:4; break;
 case 0xd9f6: c.a=0x19; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd9f8:
  if(!theron_v1_scene_cold_bus_read(b,0x20bb,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xd9fa:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 case 0xd979: case 0xd97c: case 0xd98f: case 0xd992:
  if(!theron_v1_scene_cold_bus_write(b,c.pc==0xd979?0x28b4:c.pc==0xd97c?0x28b5:
                                     c.pc==0xd98f?0x28b5:0x28b6,
                                     (c.pc==0xd979 || c.pc==0xd98f)?c.a:0)) return false;
  c.pc+=3; n=5; break;
 case 0xd97f: case 0xd984: case 0xd995: case 0xd99a: c.a=0; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd981:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2987u+c.x),&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); gr_nz(&c,(uint8_t)(c.a-v));
  c.pc+=3; n=5; break;
 case 0xd986:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x298bu+c.x),&v)) return false;
  gr_adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
 case 0xd9a1: case 0xd9a7:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)((c.pc==0xd9a1?0x299fu:0x29a3u)+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xd9a4: case 0xd9aa:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)((c.pc==0xd9a4?0x2997u:0x299bu)+c.x),&v)) return false;
  if(c.pc==0xd9a4) {
   c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); gr_nz(&c,(uint8_t)(c.a-v));
  } else gr_adc(&c,(uint8_t)~v);
  c.pc+=3; n=5; break;
 case 0xd9ad: c.pc=(c.p&1u)?0xd9b3:0xd9af; n=(c.p&1u)?4:2; break;
 case 0xd9af: c.a=0x19; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd9b1: c.pc=0xd9b7; n=4; break;
 case 0xd9b3: c.a=0x20; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd9b7:
  if(!theron_v1_scene_cold_bus_write(b,0x28b6,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0xd997:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2997u+c.x),&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); gr_nz(&c,(uint8_t)(c.a-v));
  c.pc+=3; n=5; break;
 case 0xd99c:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x299bu+c.x),&v)) return false;
  gr_adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
 case 0xd99f: c.pc=(c.p&1u)?0xd9ba:0xd9a1; n=(c.p&1u)?4:2; break;
 case 0xd989: c.pc=(c.p&1u)?0xd992:0xd98b; n=(c.p&1u)?4:2; break;
 case 0xd98b: c.a=0x10; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
