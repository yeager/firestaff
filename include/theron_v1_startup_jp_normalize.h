#ifndef THERON_V1_STARTUP_JP_NORMALIZE_H
#define THERON_V1_STARTUP_JP_NORMALIZE_H
#include "theron_v1_startup_nested_glyph.h"

/* Normalize the BIOS's 16 two-byte rows. Execute one source instruction
 * at a time; the next owner starts at $A209. */
static inline bool gr_jp_normalize_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-3u) ||
    !gr_nested_glyph_frame(b,true,entry_sp) || b->mpr[2]!=0x68 ||
    (b->mpr[6]!=0x6b && !((entry_sp==0xd9u || entry_sp==0xdbu) && b->mpr[6]==0x6c) &&
     !(entry_sp==0xe6u && gr_low_jp_frame(b,false))) ||
    !gr_glyph_hash(b,0xa19a,0x6f,0x4713b19eu)) return false;
 uint8_t bank;
 if(!(entry_sp==0xe6u && gr_low_jp_frame(b,false)) &&
    (!theron_v1_scene_cold_bus_read(b,0x2000,&bank) || b->mpr[4]!=(uint8_t)(bank+12u)))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,old; uint16_t addr;
 switch(c.pc) {
 case 0xa19a: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
 case 0xa19b:
  if(!theron_v1_scene_cold_bus_read(b,0x2008,&v)) return false;
  --v; if(!theron_v1_scene_cold_bus_write(b,0x2008,v)) return false;
  gr_nz(&c,v); c.pc+=2; n=6; break;
 case 0xa19d: case 0xa1a1:
  c.a=c.pc==0xa19d?0x54:0x2f; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa19f: case 0xa1a3: case 0xa207:
  if(!theron_v1_scene_cold_bus_write(b,c.pc==0xa19f?0x209b:
      c.pc==0xa1a3?0x209c:0x20a4,c.pc==0xa207?c.y:c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xa1a5:
  if(!theron_v1_scene_cold_bus_read(b,0x5e6f,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa1a8: c.pc=(c.p&2u)?0xa1ae:0xa1aa; n=(c.p&2u)?4:2; break;
 case 0xa1aa: c.y=16; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa1ac: case 0xa1ba: case 0xa1f8:
  c.pc=c.pc==0xa1ac?0xa1fa:c.pc==0xa1ba?0xa1fa:0xa1f2; n=4; break;
 case 0xa1ae: case 0xa1db: case 0xa1ea: c.a=0; ++c.pc; n=2; break;
 case 0xa1af: case 0xa1bc: case 0xa1c9: case 0xa1d9: case 0xa1e8:
  c.x=c.pc==0xa1af?31u:30u; gr_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xa1b1: case 0xa1dc: case 0xa1eb:
  addr=(uint16_t)((c.pc==0xa1dc?0x2f55u:0x2f54u)+c.x);
  if(!theron_v1_scene_cold_bus_read(b,addr,&v)) return false;
  c.a|=v; gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa1b4: c.pc=(c.p&2u)?0xa1b6:0xa1bc; n=(c.p&2u)?2:4; break;
 case 0xa1b6: case 0xa1c5: case 0xa1c6: case 0xa1d1: case 0xa1d2:
 case 0xa1df: case 0xa1e0: case 0xa1ee: case 0xa1ef:
  --c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xa1b7: case 0xa1c7: case 0xa1d3: case 0xa1e1: case 0xa1f0:
  if(c.p&0x80u) {++c.pc; ++c.pc; n=2;}
  else {
   c.pc=c.pc==0xa1b7?0xa1b1:c.pc==0xa1c7?0xa1be:
        c.pc==0xa1d3?0xa1cb:c.pc==0xa1e1?0xa1dc:0xa1eb;
   n=4;
  } break;
 case 0xa1b9: case 0xa1e7: c.y=0; ++c.pc; n=2; break;
 case 0xa1be:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2f54u+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa1c1: c.a&=0x80u; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa1c3: c.pc=(c.p&2u)?0xa1c5:0xa1d7; n=(c.p&2u)?2:4; break;
 case 0xa1cb: case 0xa1ce:
  addr=(uint16_t)((c.pc==0xa1cb?0x2f55u:0x2f54u)+c.x);
  if(!theron_v1_scene_cold_bus_read(b,addr,&old)) return false;
  if(c.pc==0xa1cb) {v=(uint8_t)(old<<1); c.p=(c.p&~1u)|(old>>7);}
  else {v=(uint8_t)((old>>1)|((c.p&1u)<<7)); c.p=(c.p&~1u)|(old&1u);}
  if(!theron_v1_scene_cold_bus_write(b,addr,v)) return false;
  gr_nz(&c,v); c.pc+=3; n=7; break;
 case 0xa1d5: c.pc=0xa1bc; n=4; break;
 case 0xa1d7: c.y=8; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa1e3: case 0xa1f2: c.a&=0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa1e5: c.pc=(c.p&2u)?0xa1e7:0xa1f2; n=(c.p&2u)?2:4; break;
 case 0xa1f4: c.pc=(c.p&2u)?0xa1fa:0xa1f6; n=(c.p&2u)?4:2; break;
 case 0xa1f6: case 0xa1fa: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xa1f7: gr_shift(&c,false); ++c.pc; n=2; break;
 case 0xa1fb: case 0xa201: {
  uint8_t q=c.pc==0xa1fb?16u:2u;
  c.p=(c.p&~1u)|(c.y>=q); gr_nz(&c,(uint8_t)(c.y-q)); c.pc+=2; n=2; break;
 }
 case 0xa1fd: c.pc=(c.p&1u)?0xa1ff:0xa201; n=(c.p&1u)?2:4; break;
 case 0xa1ff: case 0xa205:
  c.y=c.pc==0xa1ff?16u:4u; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa203: c.pc=(c.p&1u)?0xa207:0xa205; n=(c.p&1u)?4:2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
