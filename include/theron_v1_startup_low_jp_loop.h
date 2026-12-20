#ifndef THERON_V1_STARTUP_LOW_JP_LOOP_H
#define THERON_V1_STARTUP_LOW_JP_LOOP_H
#include "theron_v1_startup_low_jp_tile.h"
#include "theron_v1_startup_ground_glyph_loop.h"

/* The low-JP wrapper calls the same glyph code with a different stack.
 * The bridge retains this owner through the final RTS. */
static inline bool theron_v1_startup_low_jp_loop_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *cycles)
{
 if(!c || !theron_v1_startup_low_jp_tile_frame(b)) return false;
 if(c->pc==0xa421u &&
    (!gr_glyph_hash(b,0xa421,0x5c,0x2563eb52u) ||
     !gr_glyph_hash(b,0xa407,14,0x5adb6e1au))) return false;
 return gr_glyph_loop_execute(b,c,cycles,true,0xe6u);
}
#endif
