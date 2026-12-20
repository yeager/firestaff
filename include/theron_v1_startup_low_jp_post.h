#ifndef THERON_V1_STARTUP_LOW_JP_POST_H
#define THERON_V1_STARTUP_LOW_JP_POST_H
#include "theron_v1_startup_low_jp_loop.h"
#include "theron_v1_startup_extra_glyph.h"
#include "theron_v1_startup_ground_return.h"

/* The low-JP wrapper calls the additional glyph with its own saved mapper
 * frame. Nested glyph calls are separate handoffs. */
static inline bool theron_v1_startup_low_jp_post_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_low_jp_frame(b,false) ||
    !gr_return_code(b,true)) return false;
 if(cpu->pc==0x5e52u) {
  if(cpu->sp!=0xe8u || !gr_glyph_hash(b,0xa48c,47,0x51c6d0c0u) ||
     !gr_glyph_hash(b,0xa496,0x45,0x16c2f20au) ||
     !gr_glyph_hash(b,0xa3fb,12,0x632dedfeu)) return false;
  if(!gr_jsr(b,cpu,0xa48cu)) return false;
  *cycles=7; return true;
 }
 return gr_extra_glyph_step(b,cpu,cycles,true,0xe6u);
}
#endif
