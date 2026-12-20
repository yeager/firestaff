#ifndef THERON_REAL_DRAW_H
#define THERON_REAL_DRAW_H
#include "theron_v1_startup_real_slot.h"
static inline bool gr_real_draw_frame(TheronV1SceneColdMappedBus *b,bool jp,uint8_t sp)
{
 uint16_t s=jp?0xc772u:0xc780u;
 if(!gr_outer(b,jp) || b->mpr[5]!=0x70u) return false;
 if(sp==0xe5u)
  return gr_word(b,0x21e6,s+12u) || gr_word(b,0x21e6,s+21u) ||
         gr_word(b,0x21e6,s+30u);
 if(sp==0xe3u)
  return (gr_word(b,0x21e4,s+59u) && gr_word(b,0x21e6,s+38u)) ||
         (gr_word(b,0x21e4,s+69u) && gr_word(b,0x21e6,s+46u)) ||
         (gr_word(b,0x21e4,s+78u) && gr_word(b,0x21e6,s+50u));
 return false;
}
/* Execute through the real mask JSR, then resume after its RTS.
 * Stop before the shared draw at +24. */
static inline bool gr_real_draw_prefix(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!cpu || !cycles || (cpu->p&0x28u)) return false;
 uint16_t s=jp?0x4958u:0x495eu;
 unsigned d=(uint16_t)(cpu->pc-s);
 uint8_t sp=cpu->sp;
 if(d>=6u && d<=23u) ++sp;
 if(!gr_real_draw_frame(b,jp,sp)) return false;
 const uint8_t code[]={0xaa,0xe0,5,0x90,0x13,0xda,0x38,0xe9,5,0xaa,
    0xa9,jp?0x57:0x65,0x85,0x8a,0xa9,0x78,0x85,0x8b,0xa9,0,
    0x20,jp?0xf9:0xff,0x46,0xfa};
 if(!gr_code(b,s,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(d) {
 case 0: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 1: c.p=(c.p&~1u)|(c.x>=5); gr_nz(&c,(uint8_t)(c.x-5)); c.pc+=2; n=2; break;
 case 3: c.pc+=(c.p&1u)?2u:21u; n=(c.p&1u)?2:4; break;
 case 5: if(!gr_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
 case 6: c.p|=1u; ++c.pc; n=2; break;
 case 7: { uint8_t old=c.a; unsigned z=old+0xfau+(c.p&1u);
  c.a=(uint8_t)z; c.p=(c.p&~0x41u)|(z>255?1u:0u)|
    (((old^5u)&(old^c.a)&0x80u)?0x40u:0u);
  gr_nz(&c,c.a); c.pc+=2; n=2; break; }
 case 9: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 10: case 14: case 18: c.a=d==10?(jp?0x57:0x65):d==14?0x78:0;
  gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 12: case 16: if(!theron_v1_scene_cold_bus_write(b,d==12?0x208a:0x208b,c.a)) return false;
  c.pc+=2; n=4; break;
 case 20: if(!gr_jsr(b,&c,jp?0x46f9:0x46ff)) return false; n=7; break;
 case 23: if(!gr_pop(b,&c,&v)) return false; c.x=v; gr_nz(&c,v); ++c.pc; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
bool theron_v1_startup_real_mask_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp);
#endif
