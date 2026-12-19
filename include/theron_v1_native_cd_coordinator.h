#ifndef THERON_V1_NATIVE_CD_COORDINATOR_H
#define THERON_V1_NATIVE_CD_COORDINATOR_H
#include "theron_v1_cold_stage2_timed.h"
#include "theron_v1_native_reset_irq.h"

/* Exclusive owner of a pending source CD_READ prefix and any IRQ1 it
 * accepts. The caller supplies the live delayed interrupt sample at each
 * instruction boundary and owns other interrupt handlers. */
typedef struct {
    TheronV1ColdStage2Timed *stage;
    TheronV1NativeResetIrqEntry irq,outer_irq;
    TheronV1ColdCpu interrupted,nested_interrupted,outer_interrupted;
    uint8_t mpr[8],nested_mpr[8],outer_mpr[8],irq2_previous_p;
    bool active,irq_active,irq2_active,irq2_nested,external,nested_external,faulted;
} TheronV1NativeCdCoordinator;
typedef enum {
    THERON_NATIVE_CD_ERROR=-1,
    THERON_NATIVE_CD_UNSUPPORTED=-2,
    THERON_NATIVE_CD_STEP=0,
    THERON_NATIVE_CD_FRAME,
    THERON_NATIVE_CD_IRQ_EXTERNAL,
    THERON_NATIVE_CD_READY,
    THERON_NATIVE_CD_HANDOFF
} TheronV1NativeCdResult;
/* Begin at a pending $E009/$EC05/$F104 CD_READ or $E00F CD_EXEC.
 * CD_EXEC owns its nested read and returns HANDOFF at the loaded entry. */
bool theron_v1_native_cd_begin(TheronV1NativeCdCoordinator *,TheronV1ColdStage2Timed *);
TheronV1NativeCdResult theron_v1_native_cd_step(TheronV1NativeCdCoordinator *,
    TheronV1CpuClockSpeed,TheronV1CpuIrqSample,uint64_t budget,uint16_t *vector);
/* An external interrupt handler must restore the interrupted CPU and MPRs
 * on the same live clock before resumption. */
bool theron_v1_native_cd_irq_resume(TheronV1NativeCdCoordinator *);
#endif
