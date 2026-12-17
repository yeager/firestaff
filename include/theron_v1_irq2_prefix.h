#ifndef THERON_V1_IRQ2_PREFIX_H
#define THERON_V1_IRQ2_PREFIX_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint16_t pc;
    uint8_t a,x,y,sp,p;
} TheronV1Irq2Cpu;

typedef enum {
    THERON_IRQ2_PREFIX_INVALID=-1,
    THERON_IRQ2_PREFIX_INDIRECT,
    THERON_IRQ2_PREFIX_CD_STATE
} TheronV1Irq2PrefixRoute;

/* At the System Card 3.0 $E736 handler entry, project BBS0 $F5 and,
 * on the clear path, PHA/PHX/PHY/BSR $E742. stack_page is the mapped
 * 256-byte stack page. The caller supplies the live $F5 value and owns
 * execution at $E733 on the indirect path. Interrupts, timing and mapping
 * remain caller-owned. Invalid input leaves CPU and stack unchanged. */
TheronV1Irq2PrefixRoute theron_v1_irq2_prefix_enter(TheronV1Irq2Cpu *cpu,
    uint8_t f5,uint8_t *stack_page,size_t stack_size);

/* At $E742 supply the actual reads of $1802, $1803 and $F2 in source
 * order. Project LDA/AND/ORA/STA/BBR2 through $E74F or $E7B3.
 * The caller owns the next instruction and subsequent hardware work.
 * Invalid input leaves CPU and F2 unchanged. */
int theron_v1_irq2_prefix_cd_state(TheronV1Irq2Cpu *cpu,
    uint8_t status_1802,uint8_t status_1803,uint8_t *f2);
#endif
