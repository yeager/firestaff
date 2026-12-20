#ifndef THERON_V1_STARTUP_JP_BIOS_TAI_H
#define THERON_V1_STARTUP_JP_BIOS_TAI_H
#include "theron_v1_startup_nested_glyph.h"
#include "theron_v1_native_loaded_entry.h"

/* $A190 copies alternating bytes from mapped RAM into the glyph buffer.
 * Start the shared interrupt-atomic transfer, then execute the real JSR
 * only after it completes. entry_sp is the enclosing glyph entry SP. */
static inline bool gr_jp_bios_tai_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,uint8_t entry_sp)
{
 return c && !(c->p&0x28u) && c->sp==(uint8_t)(entry_sp-3u) &&
  gr_nested_glyph_frame(b,true,entry_sp) && b->mpr[2]==0x68u &&
  gr_code(b,0xa190,(const uint8_t[]){0xf3,0x1d,0x41,0x54,0x2f,0x20,0x00,
                                     0x20,0x60,0xe0},10);
}
static inline bool gr_jp_bios_tai_begin(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,uint8_t entry_sp,
 unsigned ratio)
{
 if(!t || t->active || !c || c->pc!=0xa190u ||
    (ratio!=3u && ratio!=12u) || !gr_jp_bios_tai_frame(b,c,entry_sp))
  return false;
 uint8_t v;
 if(!theron_v1_scene_cold_bus_read(b,0x411d,&v) ||
    !theron_v1_scene_cold_bus_read(b,0x411e,&v)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x411d,.dst=0x2f54,.mode=1,
   .len=32,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool gr_jp_bios_call_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp)
{
 if(!cpu || !cycles || cpu->pc!=0xa197u ||
    !gr_jp_bios_tai_frame(b,cpu,entry_sp)) return false;
 TheronV1ColdCpu c=*cpu;
 if(!gr_jsr(b,&c,0xe060u)) return false;
 *cpu=c; *cycles=7; return true;
}
#endif
