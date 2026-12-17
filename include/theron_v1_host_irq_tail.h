#ifndef THERON_V1_HOST_IRQ_TAIL_H
#define THERON_V1_HOST_IRQ_TAIL_H
#include "theron_v1_system_irq1_dispatch.h"
typedef struct { bool ready,jp; } TheronV1HostIrqTailSource;
typedef enum { THERON_IRQ_TAIL_INVALID=-1, THERON_IRQ_TAIL_GATE_RETURN,
    THERON_IRQ_TAIL_JOYPAD_CONTINUE } TheronV1HostIrqTailRoute;
bool theron_v1_host_irq_tail_source_read(const uint8_t *,size_t,const char *,
    TheronV1HostIrqTailSource *);
/* After the physical pad RTS, execute INC $28B7 / JSR $4701 (regional
 * equivalents), then the first joypad gate. The live bus owns RAM and
 * stack. The clock and sprite fields are synchronized shadows and must
 * match RAM at entry. On CONTINUE the CPU is at the next LDA; on
 * GATE_RETURN it has returned to the IRQ's next instruction. The caller
 * owns all remaining IRQ work and restoration. Do not call the older
 * scene_live_irq_pad continuation after this operation. */
TheronV1HostIrqTailRoute theron_v1_host_irq_tail(
    const TheronV1HostIrqTailSource *,TheronV1SystemIrq1Cpu *,
    const TheronV1HostCpuIrqBus *,TheronV1SceneClock *,TheronV1SceneSpriteIrq *);
#endif
