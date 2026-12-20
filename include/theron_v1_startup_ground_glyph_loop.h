#ifndef THERON_V1_STARTUP_GROUND_GLYPH_LOOP_H
#define THERON_V1_STARTUP_GROUND_GLYPH_LOOP_H
#include "theron_v1_startup_ground_glyph.h"

/* Shared glyph address construction after the timed 24-byte transfer.
 * The selected bank is writable CD RAM. Check its source fingerprint at
 * admission; the bridge must retain ownership until the RTS. No instruction
 * here accesses VDC or performs a block transfer. */
static inline bool gr_glyph_hash(TheronV1SceneColdMappedBus *b,uint16_t a,
                                 unsigned n,uint32_t expected)
{
 uint32_t h=2166136261u; uint8_t v;
 for(unsigned i=0;i<n;i++) {
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(a+i),&v)) return false;
  h=(h^v)*16777619u;
 }
 return h==expected;
}
static inline bool theron_v1_startup_ground_glyph_loop_begin(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp)
{
 return c && !(c->p&0x28u) && c->sp==0xdfu &&
  c->pc==(jp?0xa421u:0xa2a4u) && gr_glyph_frame(b,jp) &&
  gr_glyph_hash(b,jp?0xa421:0xa2a4,jp?0x5c:0x5a,jp?0x2563eb52u:0xa7a8cffdu) &&
  gr_glyph_hash(b,jp?0xa407:0xa283,14,0x5adb6e1au);
}
static inline void gr_adc(TheronV1ColdCpu *c,uint8_t v)
{
 uint8_t old=c->a; unsigned s=old+v+(c->p&1u); c->a=(uint8_t)s;
 c->p=(uint8_t)((c->p&~0x41u)|(s>255u?1u:0u)|
   ((~(old^v)&(old^c->a)&0x80u)?0x40u:0u)); gr_nz(c,c->a);
}
static inline void gr_shift(TheronV1ColdCpu *c,bool right)
{
 uint8_t v=c->a,carry=right?(v&1u):(v>>7);
 c->a=right?(uint8_t)(v>>1):(uint8_t)(v<<1);
 c->p=(uint8_t)((c->p&~1u)|carry); gr_nz(c,c->a);
}
/* One authentic instruction. The caller clocks cycles before interrupt
 * sampling. true includes the final RTS; stop at wrapper+24, SP=$E1. */
static inline bool gr_glyph_loop_execute(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,uint8_t entry_sp)
{
 if(!cpu || !cycles || (cpu->p&0x28u)) return false;
 uint16_t base=jp?0xa421:0xa2a4, helper=jp?0xa407:0xa283;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 if(c.pc>=helper && c.pc<helper+14u) {
  unsigned d=c.pc-helper;
  if(c.sp!=(uint8_t)(entry_sp-2u) || !gr_word(b,(uint16_t)(0x2100u+entry_sp-1u),(uint16_t)(base+0x43u))) return false;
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
  if(c.sp!=entry_sp || c.pc<base || c.pc>base+(jp?0x5bu:0x59u)) return false;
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
/* The selected ground caller retains its own frame. */
static inline bool theron_v1_startup_ground_glyph_loop_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 return gr_glyph_frame(b,jp) && gr_glyph_loop_execute(b,cpu,cycles,jp,0xdfu);
}

#endif
