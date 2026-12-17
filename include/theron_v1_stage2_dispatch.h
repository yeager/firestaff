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

typedef enum {
    THERON_STAGE2_HANDLER_INVALID=-1,
    THERON_STAGE2_HANDLER_OTHER,
    THERON_STAGE2_HANDLER_ID0B
} TheronV1Stage2HandlerRoute;
typedef struct {
    TheronV1Stage2Dispatch dispatch;
    TheronV1Stage2Id0BAdvance advance;
} TheronV1Stage2Handler;

/* Resolve the live dispatch and execute ID $0B only for its verified
 * $4259 target. Other entries are returned without modifying RAM.
 * ID $0B stops at $40CC. Decimal arithmetic is unsupported for its
 * cursor step. Failure leaves RAM and output unchanged. */
TheronV1Stage2HandlerRoute theron_v1_stage2_dispatch_id0b(
    const TheronV1Stage2PollGate *gate, const uint8_t mpr[8],
    uint8_t *work_ram, size_t size, bool decimal_mode,
    TheronV1Stage2BankRead read_bank, void *context, TheronV1Stage2Handler *out);

typedef enum {
    THERON_STAGE2_STEP_INVALID=-1,
    THERON_STAGE2_STEP_CALLBACK,
    THERON_STAGE2_STEP_DISPATCH_BLOCKED,
    THERON_STAGE2_STEP_OTHER,
    THERON_STAGE2_STEP_ID0B
} TheronV1Stage2StepRoute;
typedef struct {
    TheronV1Stage2PollGate gate;
    TheronV1Stage2Handler handler;
    uint16_t next_pc;
} TheronV1Stage2Step;

/* Execute one $40CC loop iteration using the caller's live pad reads.
 * A completed poll mutates RAM/MPR3 even if dispatch is subsequently
 * blocked. In that case resume at gate.next_pc without polling again.
 * CALLBACK stops before the external callback; OTHER stops before the
 * selected handler. ID0B returns to $40CC after the cursor update.
 * No IRQ timing or subsequent iteration is synthesized. */
TheronV1Stage2StepRoute theron_v1_stage2_loop_step(
    uint8_t mpr[8], uint8_t *work_ram, size_t size, bool decimal_mode,
    const TheronV1Stage2PadRead samples[5], TheronV1Stage2BankRead read_bank,
    void *context, TheronV1Stage2Step *out);
#endif
