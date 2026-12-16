#ifndef THERON_V1_SCENE_STAGE_OWNER_US_H
#define THERON_V1_SCENE_STAGE_OWNER_US_H

#include "theron_v1_scene_record_payload_us.h"
#include "theron_v1_scene_stage_init.h"
#include "theron_v1_scene_stage_post.h"

typedef struct {
    TheronV1SceneRecordPayloadUS payload;
    uint32_t tag;
} TheronV1SceneStageSourceUS;

/* Logical arrays use the US addresses, one byte after the JP arrays.
 * Stage slot fields retain the common helper's logical layout. */
typedef struct {
    uint8_t enabled, busy, active_count, direction;
    uint16_t random_seed;
    TheronV1SceneStageSlot slots[4];
    uint8_t bounds[48];
    uint16_t words[4][2];
    TheronV1SceneStagePost post;
    uint32_t sum;
} TheronV1SceneStageOwnerUS;

/* Authenticate the regional code and retain its scene payload. */
bool theron_v1_scene_stage_source_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneStageSourceUS *out);

/* Bounded successful allocation projection. The world must come from the
 * same US media. Inputs are live caller-owned state, including $267C.
 * Failure leaves state and receipt unchanged. This does not draw a scene. */
bool theron_v1_scene_stage_prepare_us(TheronV1SceneStageOwnerUS *state,
    const TheronV1SceneStageSourceUS *source, const Theron_V1_World *world,
    int dungeon, int level, int x, int y, const uint8_t override_267c[7],
    bool decimal_mode, TheronV1SceneRecordPayload *receipt);

/* Bind the current native party square to the bounded US source lookup.
 * The caller still owns $3F and the other live source inputs. */
bool theron_v1_scene_stage_prepare_party_us(TheronV1SceneStageOwnerUS *state,
    const TheronV1SceneStageSourceUS *source, const Theron_V1_World *world,
    const char *authenticated_md5, const uint8_t override_267c[7],
    bool decimal_mode, TheronV1SceneRecordPayload *receipt);

#endif
