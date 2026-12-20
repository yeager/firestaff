#ifndef THERON_V1_STARTUP_LOW_US_GLYPH_RETURN_H
#define THERON_V1_STARTUP_LOW_US_GLYPH_RETURN_H
#include "theron_v1_startup_low_us_glyph_loop.h"

/* The first glyph returns to the wrapper's second glyph call. The low-US
 * frame still contains the saved MPRs and inline descriptor. */
static inline bool theron_v1_startup_low_us_glyph_return_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->pc!=0x5e78u ||
    cpu->sp!=0xe8u || !lus_copy_frame(b) || !gr_return_code(b,false))
  return false;
 TheronV1ColdCpu c=*cpu;
 if(!lus_push(b,&c,0x5e) || !lus_push(b,&c,0x7a)) return false;
 c.pc=0xa319u; *cpu=c; *cycles=7; return true;
}
#endif
