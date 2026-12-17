#ifndef THERON_V1_SYSCARD_CDDA_PLAY_HANDSHAKE_H
#define THERON_V1_SYSCARD_CDDA_PLAY_HANDSHAKE_H
#include "theron_v1_scene_cold_host.h"
typedef enum {
    THERON_CDDA_PLAY_HANDSHAKE_INVALID=-1,
    THERON_CDDA_PLAY_HANDSHAKE_STEP,
    THERON_CDDA_PLAY_HANDSHAKE_RETURN
} TheronV1CddaPlayHandshakeResult;
/* From $E91B/$E947 through the first command and its status/message
 * handshake. RETURN leaves $EE43 unexecuted. Caller clocks each step. */
TheronV1CddaPlayHandshakeResult theron_v1_syscard_cdda_play_handshake_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
#endif
