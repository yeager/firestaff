#ifndef THERON_V1_IRQ2_CLEAR_H
#define THERON_V1_IRQ2_CLEAR_H
#include "theron_v1_irq2_prefix.h"
#include <stdbool.h>

/* Continue the $E7B3 branch selected by irq2_prefix_cd_state. Each BBR
 * tests the same live $F2 byte until a path requiring hardware work is
 * reached. No writes occur along the skipped clear-bit branches.
 * The caller must ensure $F2 is stable across this uninterrupted fragment.
 * Stops at $E7B6/$E7C8/$E830/$E845 (work begins) or $E866. No hardware
 * access is performed. Invalid input leaves CPU unchanged. */
bool theron_v1_irq2_clear_continue(TheronV1Irq2Cpu *cpu,uint8_t f2);
#endif
