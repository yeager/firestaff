#ifndef THERON_V1_STAGE3_BRK_H
#define THERON_V1_STAGE3_BRK_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Live CPU state at the stage-three entry, before fetching BRK. */
typedef struct {
    uint16_t pc;
    uint8_t sp, p;
} TheronV1Stage3Cpu;

/* Project the single BRK $ff at $3800. entry points at the live bytes at
 * $3800/$3801. stack_page is the CPU's mapped 256-byte stack page, and
 * irq2_vector contains the two live bytes read at $FFF6/$FFF7. The caller
 * owns memory mapping, vector reads and CPU cycle scheduling. A/X/Y are
 * unchanged. Failure leaves CPU and stack unchanged. These buffers must
 * be disjoint. Execution stops at the vector target before its first
 * instruction. No System Card ROM or inferred handler is required. */
bool theron_v1_stage3_brk_enter(TheronV1Stage3Cpu *cpu,
    const uint8_t *entry,size_t entry_size,uint8_t *stack_page,size_t stack_size,
    const uint8_t *irq2_vector,size_t vector_size);
#endif
