#ifndef THERON_V1_STARTUP_US_DISPLAY_SECOND_H
#define THERON_V1_STARTUP_US_DISPLAY_SECOND_H
#include "theron_v1_startup_us_display_glyph.h"
#include "theron_v1_startup_extra_glyph.h"

/* The display wrapper's second glyph has a deeper frame than the low-US
 * wrapper. The first glyph has already returned and restored its caller. */
static inline bool lus_display_second_frame(TheronV1SceneColdMappedBus *b)
{
 return lus_display_glyph_frame(b) && b->mpr[5]==0x71u &&
  lub_eq(b,0x21df,0x70u) &&
  gr_code(b,0x5e78,(const uint8_t[]){0x20,0x19,0xa3},3);
}
static inline bool lus_display_second_owns(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 if(!c || (c->p&0x28u) || !lus_display_second_frame(b)) return false;
 if(c->pc==0x5e78u) return c->sp==0xdbu;
 bool glyph=(c->pc>=0xa319u && c->pc<0xa332u) ||
            (c->pc>=0xa338u && c->pc<=0xa341u) ||
            (c->pc>=0xa2feu && c->pc<=0xa309u);
 return glyph && gr_word(b,0x21da,0x5e7au);
}
static inline bool lus_display_second_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles)
{
 if(!cycles || !lus_display_second_owns(b,c)) return false;
 if(c->pc==0x5e78u) {
  if(!lusdt_jsr(b,c,0xa319u)) return false;
  *cycles=7; return true;
 }
 return gr_extra_glyph_step(b,c,cycles,false,0xd9u);
}
#endif
