#ifndef THERON_V1_STARTUP_JP_TILE_VDC_H
#define THERON_V1_STARTUP_JP_TILE_VDC_H
#include "theron_v1_startup_jp_compact_tile_setup.h"

/* JP $71:A37B-A3FA. Block transfers are clocked separately, with the
 * interrupt mask set by the source. Resume only after the transfer owner
 * completes and restores registers. entry_sp is the enclosing glyph SP. */
static inline bool gr_jp_tile_vdc_frame(TheronV1SceneColdMappedBus *b,
                                       const TheronV1ColdCpu *c,uint8_t entry_sp)
{
 return c && !(c->p&0x28u) && c->sp==(uint8_t)(entry_sp-5u) &&
  gr_nested_glyph_frame(b,true,entry_sp) &&
  gr_word(b,(uint16_t)(0x2100u|(uint8_t)(entry_sp-4u)),0xa2fdu);
}
static inline bool gr_jp_tile_vdc_code(TheronV1SceneColdMappedBus *b)
{ return gr_glyph_hash(b,0xa37bu,0x80u,0xf3180b28u); }

static inline bool gr_jp_tile_vdc_transfer(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,uint8_t entry_sp,unsigned ratio)
{
 if(!t || t->active || (ratio!=3u && ratio!=12u) || !gr_jp_tile_vdc_frame(b,c,entry_sp) ||
    !gr_jp_tile_vdc_code(b) || !(c->p&4u)) return false;
 unsigned src,dst,mode,len;
 switch(c->pc) {
 case 0xa37d: case 0xa3e9: src=0x2093; dst=2; mode=2; len=2; break;
 case 0xa386: src=2; dst=0x2062; mode=1; len=32; break;
 case 0xa3f2: src=0x2062; dst=2; mode=0; len=32; break;
 default: return false;
 }
 *t=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=mode,.len=len,
  .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
}

/* Return false at a transfer; the caller must clock the complete instruction
 * with gr_jp_tile_vdc_transfer and the shared loaded-TIA owner. */
static inline bool gr_jp_tile_vdc_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp)
{
 if(!cycles || !gr_jp_tile_vdc_frame(b,cpu,entry_sp) || !gr_jp_tile_vdc_code(b))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,z;
#define GR_R(a,d) do { if(!theron_v1_scene_cold_bus_read(b,(a),&(d))) return false; } while(0)
#define GR_W(a,d) do { if(!theron_v1_scene_cold_bus_write(b,(a),(d))) return false; } while(0)
 switch(c.pc) {
 case 0xa37b: case 0xa384: case 0xa3e7: case 0xa3f0:
  if(!(c.p&4u)) return false;
  GR_W(0,c.pc==0xa37b?1u:c.pc==0xa3e7?0u:2u); c.pc+=2; n=4; break;
 case 0xa38d: case 0xa3f9:
  if(!(c.p&4u)) return false;
  c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
 case 0xa38e: GR_R((uint16_t)(0x2efcu+c.y),c.a); gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa391: GR_W(0x208e,c.a); c.pc+=2; n=4; break;
 case 0xa393: c.a^=0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa395: GR_W(0x208f,c.a); c.pc+=2; n=4; break;
 case 0xa3df: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xa3e0: case 0xa3e1: ++c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xa3e2:
  GR_R(0x2092,v); --v; GR_W(0x2092,v); gr_nz(&c,v); c.pc+=2; n=6; break;
 case 0xa3e4: c.pc=(c.p&2u)?0xa3e6:0xa38e; n=(c.p&2u)?2:4; break;
 case 0xa3e6: c.p|=4u; ++c.pc; n=2; break;
 case 0xa3fa:
  if(!gr_word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),0xa2fdu) ||
     !gr_pop(b,&c,&v) || !gr_pop(b,&c,&z)) return false;
  c.pc=(uint16_t)((v|((unsigned)z<<8))+1u); n=7; break;
 default: {
  unsigned off=(uint16_t)(c.pc-0xa397u), row=off/18u, d=off%18u;
  if(row>=4u) return false;
  uint8_t zp=(uint8_t)(0x62u+(row>>1)*16u+(row&1u));
  switch(d) {
  case 0: GR_R(0x2000u|(uint8_t)(zp+c.x),c.a); gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: GR_R(0x2090,v); c.a&=v; gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 4: case 11:
   GR_R(0x2009,v);
   if(!(v&(1u<<(row+(d==11?4u:0u))))) {c.pc+=5; n=8;}
   else {c.pc+=3; n=6;} break;
  case 7: case 14:
   GR_R(d==7?0x2091:0x208e,v); c.a|=v; gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 9: GR_R(0x208f,v); c.a&=v; gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 16: GR_W(0x2000u|(uint8_t)(zp+c.x),c.a); c.pc+=2; n=4; break;
  default: return false;
  }
 }
 }
#undef GR_R
#undef GR_W
 *cpu=c; *cycles=n; return true;
}
#endif
