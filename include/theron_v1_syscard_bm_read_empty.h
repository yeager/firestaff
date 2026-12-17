#ifndef THERON_V1_SYSCARD_BM_READ_EMPTY_H
#define THERON_V1_SYSCARD_BM_READ_EMPTY_H
#include "theron_v1_scene_cold_service.h"

typedef struct {
    TheronV1SceneColdMappedBus *bus;
    uint8_t sp, phase;
    uint16_t return_address;
} TheronV1BmReadEmpty;

typedef enum {
    THERON_BM_READ_ERROR=-1,
    THERON_BM_READ_UNSUPPORTED,
    THERON_BM_READ_HIGH,
    THERON_BM_READ_LOW,
    THERON_BM_READ_RETURNED
} TheronV1BmReadResult;

/* Only the stage-two $E04E call with a formatted empty directory is
 * admitted. The caller owns speed, elapsed time, IRQ arbitration and
 * the bus. Initialize state to zero. Unsupported preflight has no effects.
 * An I/O error after preflight can leave partial effects. */
TheronV1BmReadResult theron_v1_syscard_bm_read_empty_begin(
    TheronV1BmReadEmpty *,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,
    TheronColdServiceSpeed,void *);
/* The same empty-directory result for the stage-two $E054 call.
 * The state and poll interface are shared with BM_READ. */
TheronV1BmReadResult theron_v1_syscard_bm_delete_empty_begin(
    TheronV1BmReadEmpty *,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,
    TheronColdServiceSpeed,void *);
/* One VDC status read per poll. RETURNED has performed the BIOS RTS
 * to $4166; pass the resulting CPU to the stage-two entry continuation.
 * The caller advances time between polls. */
TheronV1BmReadResult theron_v1_syscard_bm_read_empty_poll(
    TheronV1BmReadEmpty *,TheronV1ColdCpu *);
#endif
