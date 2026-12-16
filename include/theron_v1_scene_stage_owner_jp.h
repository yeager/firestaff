#ifndef THERON_V1_SCENE_STAGE_OWNER_JP_H
#define THERON_V1_SCENE_STAGE_OWNER_JP_H
#include "theron_v1_scene_record_payload_jp.h"
#include "theron_v1_scene_stage_init.h"
#include "theron_v1_scene_stage_post.h"

typedef struct {
    uint8_t enabled, busy, active_count, direction; /* $2DF7/$2DF9/$DA/$3F */
    uint16_t random_seed; /* $28B9/$28BA */
    TheronV1SceneStageSlot slots[4];
    uint8_t bounds[48]; /* $2977..$29A6 */
    uint16_t words[4][2]; /* $29AF/$29B3 and $29B7/$29BB */
    TheronV1SceneStagePost post;
    uint32_t sum; /* $B6..$B9 after the last stage */
} TheronV1SceneStageOwnerJP;

/* Project the successful $6A:CB9A allocation through $CC00.
 * Caller supplies live source inputs and the seven bytes at $267C.
 * The current count selects the new stage. Only modeled arrays are reset.
 * Failure leaves state and receipt unchanged; the original can reset
 * scratch bytes before a failed lookup. This is not a drawing dispatch. */
bool theron_v1_scene_stage_prepare_jp(TheronV1SceneStageOwnerJP *state,
    const TheronV1SceneRecordPayloadJP *snapshot, const Theron_V1_World *world,
    int dungeon, int level, int x, int y, const uint8_t override_267c[7],
    bool decimal_mode, TheronV1SceneRecordPayload *receipt);

/* Bind $40/$41 to the current native party pose for the bounded JP path.
 * The caller still owns $3F and the other source inputs in state. The
 * world and snapshot must derive from the same authenticated media. */
bool theron_v1_scene_stage_prepare_party_jp(TheronV1SceneStageOwnerJP *state,
    const TheronV1SceneRecordPayloadJP *snapshot, const Theron_V1_World *world,
    const char *authenticated_md5, const uint8_t override_267c[7],
    bool decimal_mode, TheronV1SceneRecordPayload *receipt);
#endif
