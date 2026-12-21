#ifndef THERON_V1_STARTUP_JP_GLYPH_COPY_H
#define THERON_V1_STARTUP_JP_GLYPH_COPY_H
#include "theron_v1_startup_jp_nested_dispatch.h"

/* Expand the normalized JP glyph into three planes. The final JSR
 * enters $A357 with the real return address on the enclosing stack. */
static inline bool gr_jp_glyph_copy_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-3u) ||
    !gr_nested_glyph_frame(b,true,entry_sp) || b->mpr[2]!=0x68 ||
    (b->mpr[6]!=0x6b && !((entry_sp==0xd9u || entry_sp==0xdbu) && b->mpr[6]==0x6c) &&
     !(entry_sp==0xe6u && gr_low_jp_frame(b,false))) ||
    !gr_glyph_hash(b,0xa209,0x30,0x9e6971e0u)) return false;
 uint8_t bank;
 if(!(entry_sp==0xe6u && gr_low_jp_frame(b,false)) &&
    (!theron_v1_scene_cold_bus_read(b,0x2000,&bank) || b->mpr[4]!=(uint8_t)(bank+12u)))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v,carry; uint16_t a;
 #define R(x,y) do {if(!theron_v1_scene_cold_bus_read(b,(x),&(y))) return false;}while(0)
 #define W(x,y) do {if(!theron_v1_scene_cold_bus_write(b,(x),(y))) return false;}while(0)
 switch(c.pc) {
 case 0xa209: c.y=0; ++c.pc; n=2; break;
 case 0xa20a: c.x=0; ++c.pc; n=2; break;
 case 0xa20b: case 0xa211:
  R(0x209b,lo); R(0x209c,hi);
  R((uint16_t)((lo|((unsigned)hi<<8))+c.y),c.a);
  gr_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0xa20d: case 0xa213: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xa20e: case 0xa214: case 0xa218:
  a=(uint16_t)((c.pc==0xa20e?0x2efcu:c.pc==0xa214?0x2f0cu:0x2f1cu)+c.x);
  W(a,c.a); c.pc+=3; n=5; break;
 case 0xa217: c.a=0; ++c.pc; n=2; break;
 case 0xa21b: R(0x209d,c.a); gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa21d: c.pc=(c.p&2u)?0xa22b:0xa21f; n=(c.p&2u)?4:2; break;
 case 0xa21f: case 0xa222: case 0xa225:
  a=(uint16_t)((c.pc==0xa21f?0x2efcu:c.pc==0xa222?0x2f0cu:0x2f1cu)+c.x);
  R(a,v); carry=v&1u;
  v=(uint8_t)((v>>1)|(c.pc==0xa21f?0u:(c.p&1u)<<7));
  c.p=(c.p&~1u)|carry; W(a,v); gr_nz(&c,v); c.pc+=3; n=7; break;
 case 0xa228: --c.a; gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xa229: c.pc=(c.p&2u)?0xa22b:0xa21f; n=(c.p&2u)?2:4; break;
 case 0xa22b: ++c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xa22c: gr_jp_cmp(&c,c.y,0x20); c.pc+=2; n=2; break;
 case 0xa22e: c.pc=(c.p&2u)?0xa230:0xa20b; n=(c.p&2u)?2:4; break;
 case 0xa230: R(0x209d,c.x); gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xa232:
  R((uint16_t)(0xa110u+c.x),c.a); gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa235: c.y=0; ++c.pc; n=2; break;
 case 0xa236: if(!gr_jsr(b,&c,0xa357)) return false; n=7; break;
 default: return false;
 }
 #undef R
 #undef W
 *cpu=c; *cycles=n; return true;
}
#endif
