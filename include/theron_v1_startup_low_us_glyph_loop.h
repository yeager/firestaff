#ifndef THERON_V1_STARTUP_LOW_US_GLYPH_LOOP_H
#define THERON_V1_STARTUP_LOW_US_GLYPH_LOOP_H
#include "theron_v1_startup_low_us_glyph_copy.h"
#include "theron_v1_startup_ground_cont_renderer.h"

/* Same glyph instructions as the ground path, with the low-US caller's
 * saved registers and inline return frame. */
static inline bool theron_v1_startup_low_us_glyph_loop_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 return lus_copy_frame(b) &&
  gr_glyph_hash(b,0xa2a4,0x5a,0xa7a8cffdu) &&
  gr_glyph_hash(b,0xa283,14,0x5adb6e1au) &&
  gr_glyph_loop_execute(b,cpu,cycles,false,0xe6);
}
#endif
