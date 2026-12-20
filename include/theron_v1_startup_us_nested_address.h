#ifndef THERON_V1_STARTUP_US_NESTED_ADDRESS_H
#define THERON_V1_STARTUP_US_NESTED_ADDRESS_H
#include "theron_v1_startup_nested_glyph.h"

/* US $A132 builds the glyph source address before JSR $44F7.
 * Each call executes one instruction. The JSR is executed here and
 * the caller owns the target with the hardware return already pushed. */
static inline bool gr_us_nested_glyph_address_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp)
{
 static const uint8_t code[]={
  0x0a,0x85,0x9b,0x64,0x9c,0x0a,0x26,0x9c,0x18,0x65,0x9b,
  0x85,0x9b,0x62,0x65,0x9c,0x85,0x9c,0xa5,0x9b,0x18,0x69,
  0x00,0x85,0x9b,0xa5,0x9c,0x69,0x80,0x85,0x9c,0xa9,0x0c,
  0x20,0xf7,0x44
 };
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    cpu->sp!=(uint8_t)(entry_sp-3u) || !gr_nested_glyph_frame(b,false,entry_sp) ||
    !gr_code(b,0xa132u,code,sizeof code)) return false;
 unsigned d=(uint16_t)(cpu->pc-0xa132u),n;
 TheronV1ColdCpu c=*cpu; uint8_t v;
 switch(d) {
 case 0: case 5: gr_shift(&c,false); ++c.pc; n=2; break;
 case 1: case 3: case 11: case 16: case 23: case 29:
  if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|((d==3 || d==16 || d==29)?0x9cu:0x9bu)),
      d==3?0:c.a)) return false;
  c.pc+=2; n=4; break;
 case 6: {
  if(!theron_v1_scene_cold_bus_read(b,0x209c,&v)) return false;
  uint8_t old=v; v=(uint8_t)((v<<1)|(c.p&1u));
  c.p=(c.p&~1u)|(old>>7); gr_nz(&c,v);
  if(!theron_v1_scene_cold_bus_write(b,0x209c,v)) return false;
  c.pc+=2; n=6; break;
 }
 case 8: case 20: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 9: case 14:
  if(!theron_v1_scene_cold_bus_read(b,d==9?0x209b:0x209c,&v)) return false;
  gr_adc(&c,v); c.pc+=2; n=4; break;
 case 13: c.a=0; ++c.pc; n=2; break; /* CLA leaves flags unchanged. */
 case 18: case 25:
  if(!theron_v1_scene_cold_bus_read(b,d==18?0x209b:0x209c,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 21: case 27: gr_adc(&c,d==21?0:0x80); c.pc+=2; n=2; break;
 case 31: c.a=0x0c; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 33: if(!gr_jsr(b,&c,0x44f7u)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
