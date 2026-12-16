#include "theron_v1_scene_stage_owner_jp.h"
#include "theron_v1_scene_bounds.h"
#include "theron_v1_scene_stage_words.h"
#include "theron_v1_scene_pose.h"
#include <string.h>

static void sync_bounds(TheronV1SceneStageOwnerJP *s)
{
    for (unsigned i = 0; i < 4; ++i) {
        s->slots[i].bound_2977 = s->bounds[i];
        s->slots[i].bound_297b = s->bounds[4u+i];
    }
}

static void clear_stage(TheronV1SceneStageOwnerJP *s, unsigned stage)
{
    /* $D3D7..D3F5 clears every fourth byte from $293F+Y.
     * Each modeled destination below has the same four-byte stride. */
    memset(&s->slots[stage], 0, sizeof s->slots[stage]);
    memset(s->words[stage], 0, sizeof s->words[stage]);
    for (unsigned i = stage; i < sizeof s->bounds; i += 4u) s->bounds[i] = 0;
    for (unsigned i = stage; i < 28u; i += 4u) {
        s->post.timers[i] = 0;
        s->post.values_a[i] = 0;
        s->post.values_b[i] = 0;
    }
    for (unsigned p = 0; p < 4; ++p)
        for (unsigned i = stage; i < 80u; i += 4u) s->post.planes[p][i] = 0;
}

bool theron_v1_scene_stage_prepare_jp(TheronV1SceneStageOwnerJP *state,
    const TheronV1SceneRecordPayloadJP *snapshot, const Theron_V1_World *world,
    int dungeon, int level, int x, int y, const uint8_t override_267c[7],
    bool decimal_mode, TheronV1SceneRecordPayload *receipt)
{
    if (!state || !snapshot || !world || !override_267c || !receipt ||
        decimal_mode || !state->enabled || state->busy || state->active_count >= 4u)
        return false;
    unsigned stage = state->active_count;
    TheronV1SceneRecordRequestJP request = {
        dungeon, level, x, y, state->enabled, state->busy,
        state->active_count, (uint8_t)stage
    };
    TheronV1SceneRecordPayload payload;
    if (!theron_v1_scene_record_payload_bind_jp(snapshot, world, &request, &payload))
        return false;

    /* Work on a copy so a rejected projection never publishes partial state. */
    TheronV1SceneStageOwnerJP next = *state;
    clear_stage(&next, stage);
    sync_bounds(&next);
    if (!theron_v1_scene_stage_init_direction(next.slots, 4,
            next.active_count, (uint8_t)stage, next.direction) ||
        !theron_v1_scene_stage_words(&next.random_seed, false, next.words[stage]) ||
        !theron_v1_scene_bounds_store(next.bounds, sizeof next.bounds,
            (uint8_t)stage, payload.bounds) ||
        !theron_v1_scene_stage_post(&next.post, (uint8_t)stage, payload.tail,
            false, &next.sum))
        return false;

    /* $CBF7 calls $4245 before $CBFA..$CC00. The override always
     * writes the first stage's three bounds, regardless of current X. */
    if (override_267c[0] && (override_267c[0] & 0x7fu) < 7u) {
        uint16_t words[3];
        for (unsigned i = 0; i < 3; ++i)
            words[i] = (uint16_t)(override_267c[1u+2u*i] |
                (uint16_t)override_267c[2u+2u*i] << 8u);
        if (!theron_v1_scene_bounds_store(next.bounds, sizeof next.bounds, 0, words))
            return false;
    }
    sync_bounds(&next);
    next.busy = (uint8_t)(stage + 1u);
    next.active_count = (uint8_t)(stage + 1u);
    *state = next;
    *receipt = payload;
    return true;
}

bool theron_v1_scene_stage_prepare_party_jp(TheronV1SceneStageOwnerJP *state,
    const TheronV1SceneRecordPayloadJP *snapshot, const Theron_V1_World *world,
    const char *authenticated_md5, const uint8_t override_267c[7],
    bool decimal_mode, TheronV1SceneRecordPayload *receipt)
{
    TheronV1ScenePoseProbe pose;
    /* $CBC4 uses the current square, before the separate $CC1D neighbor
     * lookup. The live $3F value remains in state->direction. */
    if (!theron_v1_scene_pose_probe_jp(world, authenticated_md5, 0, &pose))
        return false;
    return theron_v1_scene_stage_prepare_jp(state, snapshot, world,
        world->current_dungeon, world->current_level, pose.x, pose.y,
        override_267c, decimal_mode, receipt);
}
