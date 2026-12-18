#ifndef THERON_V1_SYSCARD_CD_CONTEXT_H
#define THERON_V1_SYSCARD_CD_CONTEXT_H
#include "theron_v1_scene_cold_mapped_bus.h"

/* The $32FA caller can retain either the loaded scene bank or the
 * $6C..$6F idle bank. The caller must additionally validate all JSR frames. */
static inline bool theron_v1_syscard_cd_stage_bank(const TheronV1SceneColdMappedBus *b)
{
    return b && b->mpr[2]==0x80 && (b->mpr[3]==0x68 ||
        (b->mpr[3]==0x6c && b->mpr[4]==0x6d &&
         b->mpr[5]==0x6e && b->mpr[6]==0x6f));
}
#endif
