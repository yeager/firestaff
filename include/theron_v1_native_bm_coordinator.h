#ifndef THERON_V1_NATIVE_BM_COORDINATOR_H
#define THERON_V1_NATIVE_BM_COORDINATOR_H

#include "theron_v1_cold_stage2_timed.h"
#include "theron_v1_native_reset_irq.h"
#include "theron_v1_syscard_bm_empty_body.h"
#include "theron_v1_syscard_bm_write_body.h"

/* Exclusive owner of the source BM prefix and any IRQ it accepts. Keep the
 * timed stage, its bus and clock at stable addresses until the service
 * reaches WAIT. Do not step the stage or its other services concurrently. */
typedef struct {
    TheronV1ColdStage2Timed *stage;
    TheronV1BmPrefix prefix;
    TheronV1BmEmptyBody body;
    TheronV1NativeResetIrqEntry irq;
    TheronV1ColdCpu interrupted;
    uint8_t mpr[8];
    bool active,irq_active,external,faulted,write_body,read_body;
} TheronV1NativeBmCoordinator;

typedef enum {
    THERON_NATIVE_BM_ERROR=-1,
    THERON_NATIVE_BM_STEP,
    THERON_NATIVE_BM_FRAME,
    THERON_NATIVE_BM_IRQ_EXTERNAL,
    THERON_NATIVE_BM_WAIT
} TheronV1NativeBmResult;

/* Begin at the pending $E04E/$E054 stage-two service. */
bool theron_v1_native_bm_begin(TheronV1NativeBmCoordinator *,
    TheronV1ColdStage2Timed *,bool deleting,TheronV1CpuClockSpeed);
/* Begin the loaded directory screen's source-qualified BM_FREE call. */
bool theron_v1_native_loaded_bm_free_begin(TheronV1NativeBmCoordinator *,
    TheronV1ColdStage2Timed *,TheronV1CpuClockSpeed);
/* Begin the startup $E057/$E04B prefix. At WAIT, startup_wait_step owns
 * the masked wait and return. The caller retains delayed IRQ arbitration. */
bool theron_v1_native_startup_bm_begin(TheronV1NativeBmCoordinator *,
    TheronV1ColdStage2Timed *,TheronV1CpuClockSpeed);
/* Supply the live delayed CPU sample at every instruction boundary.
 * IRQ1 executes on the shared clock until RTI or an external service/game
 * boundary. FRAME requires the usual stage next_frame before stepping.
 * WAIT means the existing formatted-empty BM poll owner is ready. */
TheronV1NativeBmResult theron_v1_native_bm_step(TheronV1NativeBmCoordinator *,
    TheronV1CpuIrqSample,TheronColdServiceSpeed,void *,uint64_t budget);
/* After an external IRQ handler has actually returned, validate the restored
 * CPU and MPRs. The caller owns that handler, its timing and speed changes. */
bool theron_v1_native_bm_irq_resume(TheronV1NativeBmCoordinator *,
    TheronV1CpuClockSpeed);
#endif
