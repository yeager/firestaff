#ifndef THERON_V1_IRQ2_RTS_H
#define THERON_V1_IRQ2_RTS_H
#include "theron_v1_irq2_prefix.h"
#include <stdbool.h>

/* Project $E866 RTS only for the $E73C BSR caller. The caller owns the
 * mapped stack page and subsequent $E73E register restores/RTI. */
bool theron_v1_irq2_clear_rts(TheronV1Irq2Cpu *cpu,const uint8_t *stack,
    size_t stack_size);
#endif
