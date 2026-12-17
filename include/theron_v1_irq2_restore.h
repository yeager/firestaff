#ifndef THERON_V1_IRQ2_RESTORE_H
#define THERON_V1_IRQ2_RESTORE_H
#include "theron_v1_irq2_prefix.h"
#include <stdbool.h>

/* Project $E73E PLY / PLX / PLA / RTI from the caller's mapped stack.
 * The six bytes above SP must belong to this saved-register/IRQ frame:
 * Y, X, A, P, PC low, PC high. The caller owns frame provenance, live
 * mapping, interrupt timing and execution at the restored PC.
 * Invalid arguments leave CPU and stack unchanged. */
bool theron_v1_irq2_restore(TheronV1Irq2Cpu *cpu,const uint8_t *stack,
    size_t stack_size);
#endif
