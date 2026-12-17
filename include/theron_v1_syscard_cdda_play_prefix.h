#ifndef THERON_V1_SYSCARD_CDDA_PLAY_PREFIX_H
#define THERON_V1_SYSCARD_CDDA_PLAY_PREFIX_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_CDDA_PLAY_PREFIX_INVALID=-1,
    THERON_CDDA_PLAY_PREFIX_STEP,
    THERON_CDDA_PLAY_PREFIX_HANDOFF
} TheronV1CddaPlayPrefixResult;
/* System Card 3 CD_PLAY track mode (BH=$80), from $E012 through
 * the first CD select handshake. HANDOFF leaves the CPU after the
 * $E918/$E944 write, with the $EE42 return frame intact.
 * The caller owns clocking, IRQ arbitration and the subsequent SCSI path.
 * No firmware image is used at runtime. */
TheronV1CddaPlayPrefixResult theron_v1_syscard_cdda_play_prefix_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
/* Validate the $EE42/$EEC0 return frame and original regional caller. */
bool theron_v1_syscard_cdda_play_caller(TheronV1SceneColdMappedBus *,uint8_t,unsigned);
bool theron_v1_syscard_cdda_play_context(TheronV1SceneColdMappedBus *,uint8_t,unsigned);
#endif
