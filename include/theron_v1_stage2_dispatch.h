#ifndef THERON_V1_STAGE2_DISPATCH_H
#define THERON_V1_STAGE2_DISPATCH_H
#include "theron_v1_stage2_indexed_store.h"
#include "theron_v1_stage2_poll.h"

typedef struct {
    uint16_t target;
    uint8_t opcode, a, x, y;
    bool carry, zero, negative;
} TheronV1Stage2Dispatch;

/* Project $40DC CLY / LDA ($1C) / ASL / TAX / JMP ($410D,X).
 * The gate must have reached $40DC. The caller owns live MPRs, the
 * $2000..$3FFF work window and stable bank views, including the actual
 * stage-two jump table. Only its 92 entries before $41C5 are admitted.
 * The result stops before the target handler. No cursor update, handler,
 * IRQ or external call is executed. Failure leaves output unchanged. */
bool theron_v1_stage2_dispatch(const TheronV1Stage2PollGate *gate,
    const uint8_t mpr[8], const uint8_t *work_ram, size_t size,
    TheronV1Stage2BankRead read_bank, void *context,
    TheronV1Stage2Dispatch *out);
#endif
