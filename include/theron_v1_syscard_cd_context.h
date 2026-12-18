#ifndef THERON_V1_SYSCARD_CD_CONTEXT_H
#define THERON_V1_SYSCARD_CD_CONTEXT_H
#include "theron_v1_scene_cold_mapped_bus.h"

/* The stage selector can map a four-bank CD RAM window. The caller must
 * additionally validate the source instructions and all JSR frames. */
static inline bool theron_v1_syscard_cd_stage_bank(const TheronV1SceneColdMappedBus *b)
{
    if (!b || b->mpr[2]!=0x80) return false;
    if (b->mpr[3]==0x68) return true;
    unsigned first=b->mpr[3];
    return first>=0x6c && first<=0x84 && (first&3u)==0 &&
        b->mpr[4]==first+1u && b->mpr[5]==first+2u && b->mpr[6]==first+3u;
}
#endif
