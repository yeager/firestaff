#ifndef THERON_V1_SCENE_STARTUP_TRANSITION_H
#define THERON_V1_SCENE_STARTUP_TRANSITION_H

#include "theron_v1_scene_stage_owner_jp.h"
#include "theron_v1_scene_stage_owner_us.h"

typedef struct {
    uint32_t tag;
    uint8_t region; /* 1 JP, 2 US */
} TheronV1SceneStartupSource;

/* Authenticate the regional startup, gate and first-stage instruction paths. */
bool theron_v1_scene_startup_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneStartupSource *out);

/* Bounded cold path: caller supplies the two timer samples, the live seed
 * at the gate and the gate's busy/direction and other stage memory. Only
 * the observed case with no intervening RNG advances is admitted.
 * The source resets $DA and writes the enable byte before the first
 * allocation. Failure leaves state and receipt unchanged. */
bool theron_v1_scene_startup_prepare_jp(const TheronV1SceneStartupSource *source,
    TheronV1SceneStageOwnerJP *state, const TheronV1SceneRecordPayloadJP *payload,
    const Theron_V1_World *world, int dungeon, int level, int x, int y,
    uint8_t first_sample, uint8_t second_sample, uint16_t gate_seed,
    const uint8_t override_267c[7], bool decimal_mode,
    TheronV1SceneRecordPayload *receipt);

bool theron_v1_scene_startup_prepare_us(const TheronV1SceneStartupSource *source,
    TheronV1SceneStageOwnerUS *state, const TheronV1SceneStageSourceUS *assets,
    const Theron_V1_World *world, int dungeon, int level, int x, int y,
    uint8_t first_sample, uint8_t second_sample, uint16_t gate_seed,
    const uint8_t override_267c[7], bool decimal_mode,
    TheronV1SceneRecordPayload *receipt);

#endif
