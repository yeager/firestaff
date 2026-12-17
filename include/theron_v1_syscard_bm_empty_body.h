#ifndef THERON_V1_SYSCARD_BM_EMPTY_BODY_H
#define THERON_V1_SYSCARD_BM_EMPTY_BODY_H
#include "theron_v1_syscard_bm_read_empty.h"

/* Exclusive source-owned, IRQ-masked $FC78..$FCB8 execution for the
 * formatted empty startup BM_FILES/BM_FREE paths. Initialize from a
 * completed startup prefix. The clock callback owns CSL/CSH. */
typedef struct {
    TheronV1SceneColdHost *host;
    uint64_t remaining;
    uint16_t pc;
    TheronV1CpuClockSpeed speed;
    bool bound,faulted,signature_unwind;
} TheronV1BmEmptyBody;
typedef enum {
    THERON_BM_BODY_ERROR=-1, THERON_BM_BODY_STEP,
    THERON_BM_BODY_FRAME, THERON_BM_BODY_READY, THERON_BM_BODY_WRITE, THERON_BM_BODY_READ
} TheronV1BmBodyResult;
bool theron_v1_syscard_bm_cold_body_begin(TheronV1BmEmptyBody *,
    const TheronV1BmPrefix *,TheronV1SceneColdHost *);
bool theron_v1_syscard_bm_empty_body_begin(TheronV1BmEmptyBody *,
    const TheronV1BmPrefix *,TheronV1SceneColdHost *);
TheronV1BmBodyResult theron_v1_syscard_bm_empty_body_step(TheronV1BmEmptyBody *,
    TheronV1HostAudioClockBridge *,TheronColdServiceSpeed,void *,uint64_t);
#endif
