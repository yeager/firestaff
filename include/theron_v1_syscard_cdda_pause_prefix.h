#ifndef THERON_V1_SYSCARD_CDDA_PAUSE_PREFIX_H
#define THERON_V1_SYSCARD_CDDA_PAUSE_PREFIX_H
#include "theron_v1_scene_cold_host.h"
typedef enum {
    THERON_CDDA_PAUSE_PREFIX_INVALID=-1,
    THERON_CDDA_PAUSE_PREFIX_STEP,
    THERON_CDDA_PAUSE_PREFIX_SUBQ
} TheronV1CddaPausePrefixResult;
/* Execute System Card CD_PAUSE through its initial $DD sub-Q request.
 * SUBQ leaves $E900 unexecuted with the source return frame. The caller
 * owns timing and IRQs. Sub-Q data is not inferred by this prefix. */
TheronV1CddaPausePrefixResult theron_v1_syscard_cdda_pause_prefix_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
#endif
