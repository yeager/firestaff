#ifndef THERON_V1_STARTUP_GROUND_SECOND_GLYPH_H
#define THERON_V1_STARTUP_GROUND_SECOND_GLYPH_H
#include "theron_v1_startup_ground_second_renderer.h"
/* The selected second renderer enters the same glyph code with two more
 * bytes of enclosing return state than the first renderer. */
static inline bool gr_second_glyph_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint16_t w=jp?0x5e3a:0x5e60, raw=jp?0xc893:0xc8a1;
 const uint8_t call[]={0x20,jp?0x7d:0x0a,jp?0xa4:0xa3};
 const uint8_t code[]={0x73,0x8e,0x20,jp?0x2c:0x09,0x2f,0x18,0x00,
                       0x86,0x9d,0x84,0x9e,0xa5,0x07,0x80,jp?0x95:0x8b};
 return gr_second_renderer_outer(b,jp) && b->mpr[5]==0x71u &&
  gr_word(b,0x21e0,(uint16_t)(w+23u)) && gr_eq(b,0x21e5,0x70u) &&
  gr_word(b,0x2001,raw) && gr_word(b,0x2003,(uint16_t)(w+3u)) &&
  gr_code(b,(uint16_t)(w+21u),call,sizeof call) &&
  gr_code(b,jp?0xa47d:0xa30a,code,sizeof code);
}
static inline bool theron_v1_startup_ground_second_glyph_begin(
 TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,bool jp,unsigned ratio)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->sp!=0xdfu ||
    c->pc!=(jp?0xa47du:0xa30au) || (ratio!=3u && ratio!=12u) ||
    !gr_second_glyph_frame(b,jp)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x208e,.dst=jp?0x2f2c:0x2f09,.mode=3,
     .len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool theron_v1_startup_ground_second_glyph_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xdfu ||
    !gr_second_glyph_frame(b,jp)) return false;
 uint16_t base=jp?0xa47d:0xa30a;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(c.pc==base+7u || c.pc==base+9u) {
  if(!theron_v1_scene_cold_bus_write(b,c.pc==base+7u?0x209d:0x209e,
       c.pc==base+7u?c.x:c.y)) return false;
  c.pc+=2u; n=4;
 } else if(c.pc==base+11u) {
  if(!theron_v1_scene_cold_bus_read(b,0x2007,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2u; n=4;
 } else if(c.pc==base+13u) {
  c.pc=jp?0xa421u:0xa2a4u; n=4;
 } else return false;
 *cpu=c; *cycles=n; return true;
}
static inline bool theron_v1_startup_ground_second_glyph_loop_begin(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp)
{
 return c && !(c->p&0x28u) && c->sp==0xdfu &&
  c->pc==(jp?0xa421u:0xa2a4u) && gr_second_glyph_frame(b,jp) &&
  gr_glyph_hash(b,jp?0xa421:0xa2a4,jp?0x5c:0x5a,jp?0x2563eb52u:0xa7a8cffdu) &&
  gr_glyph_hash(b,jp?0xa407:0xa283,14,0x5adb6e1au);
}
/* One authentic instruction. The caller clocks cycles before interrupt
 * sampling. true includes the final RTS; stop at wrapper+24, SP=$E1. */
static inline bool theron_v1_startup_ground_second_glyph_loop_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_second_glyph_frame(b,jp)) return false;
 uint16_t base=jp?0xa421:0xa2a4, helper=jp?0xa407:0xa283;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 if(c.pc>=helper && c.pc<helper+14u) {
  unsigned d=c.pc-helper;
  if(c.sp!=0xddu || !gr_word(b,0x21de,(uint16_t)(base+0x43u))) return false;
  switch(d) {
  case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 1: case 7:
   if(!theron_v1_scene_cold_bus_read(b,d==1?0x2097:0x2098,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 3: case 9:
   if(!theron_v1_scene_cold_bus_read(b,d==3?0x2093:0x2094,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 5: case 11:
   if(!theron_v1_scene_cold_bus_write(b,d==5?0x2093:0x2094,c.a)) return false;
   c.pc+=2; n=4; break;
  case 13:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=0xdfu || c.pc<base || c.pc>base+(jp?0x5bu:0x59u)) return false;
  unsigned d=c.pc-base;
  switch(d) {
  case 0: case 1: case 2: gr_shift(&c,false); ++c.pc; n=2; break;
  case 3: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 4: case 9: case 0x26: {
   uint16_t addr=(uint16_t)((jp?0x4842u:0x4848u)+c.x+
                  (d==4?2u:d==9?3u:0u));
   if(!theron_v1_scene_cold_bus_read(b,addr,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=3; n=5; break;
  }
  case 7: case 12: case 0x1a: case 0x20: case 0x24: case 0x37:
  case 0x4b: case 0x51: case 0x55:
   v=d==7?0x93:d==12?0x94:d==0x1a?0x93:d==0x20?0x94:
     d==0x24?0x9f:d==0x37?0x97:d==0x4b?0x9d:d==0x51?0x9e:0xa0;
   if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|v),c.a)) return false;
   c.pc+=2; n=4; break;
  case 0x0e: case 0x1c: case 0x39: /* $9D, $97, $9E */
  case 0x47: case 0x4d: {
   v=d==0x0e||d==0x47?0x9d:d==0x1c?0x97:0x9e;
   if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|v),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 0x10: case 0x49: case 0x4f:
   if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+d+1u),&v)) return false;
   c.a&=v; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x12: case 0x29:
   if(!theron_v1_scene_cold_bus_write(b,d==0x12?0x2097:0x2098,0)) return false;
   c.pc+=2; n=4; break;
  case 0x14: gr_shift(&c,false); ++c.pc; n=2; break;
  case 0x2b: case 0x2e: case 0x31: case 0x34:
   gr_shift(&c,false); ++c.pc; n=2; break;
  case 0x15: case 0x2c: case 0x2f: case 0x32: case 0x35: {
   uint16_t a=d==0x15?0x2097:0x2098;
   if(!theron_v1_scene_cold_bus_read(b,a,&v)) return false;
   uint8_t r=(uint8_t)((v<<1)|(c.p&1u));
   if(!theron_v1_scene_cold_bus_write(b,a,r)) return false;
   c.p=(uint8_t)((c.p&~1u)|(v>>7)); gr_nz(&c,r); c.pc+=2; n=6; break;
  }
  case 0x17: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x18: case 0x1e:
   if(!theron_v1_scene_cold_bus_read(b,d==0x18?0x2093:0x2094,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 0x22: c.a=0x35; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x3b: case 0x3c: case 0x3d:
   gr_shift(&c,true); ++c.pc; n=2; break;
  case 0x3e: c.pc+=(c.p&2u)?9u:2u; n=(c.p&2u)?4u:2u; break;
  case 0x40: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 0x41: if(!gr_jsr(b,&c,helper)) return false; n=7; break;
  case 0x44: --c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 0x45: c.pc=(uint16_t)(c.pc+((c.p&2u)?2:-4)); n=(c.p&2u)?2u:4u; break;
  case 0x53: c.a=6; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x57: /* STZ $A3 */
   if(!theron_v1_scene_cold_bus_write(b,0x20a3,0)) return false;
   c.pc+=2; n=4; break;
  case 0x59:
   if(!jp) goto ret;
   c.y=3; gr_nz(&c,c.y); c.pc+=2; n=2; break;
  case 0x5b:
   if(!jp) return false;
   goto ret;
  default: return false;
  }
  goto done;
 ret:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
 }
 done: *cpu=c; *cycles=n; return true;
}

/* The glyph's RTS reaches the wrapper's nested address helper. Leave that
 * helper to its own owner after pushing the real JSR return. */
static inline bool gr_second_glyph_return_call(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 uint16_t w=jp?0x5e3a:0x5e60;
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->pc!=w+24u || cpu->sp!=0xe1u ||
    !gr_second_glyph_frame(b,jp) || !gr_return_code(b,jp) ||
    !gr_glyph_hash(b,jp?0x59a3:0x59a5,22,0xf736c13bu) ||
    !gr_glyph_hash(b,jp?0xc8b7:0xc8c5,40,jp?0x2726897au:0xbba3f191u))
  return false;
 if(!gr_jsr(b,cpu,jp?0xa48cu:0xa319u)) return false;
 *cycles=7u; return true;
}
#endif
