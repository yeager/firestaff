#include "theron_v1_scene_initial_chain.h"

#define CHAIN_LIMIT 100u

static const Theron_V1_SourceObjectRecord *find_record(
    const Theron_V1_World *world, int dungeon_id, int level, int x, int y,
    uint16_t handle)
{
    const Theron_V1_SourceObjectRecord *found = NULL;
    for (unsigned i = 0; i < world->source_object_count; ++i) {
        const Theron_V1_SourceObjectRecord *r = &world->source_objects[i];
        if (r->dungeon_id != dungeon_id || r->level != level ||
            r->x != x || r->y != y || r->source_ref != handle)
            continue;
        if (found) return NULL;
        found = r;
    }
    if (!found || found->category != ((handle >> 10) & 15u) ||
        found->source_index != (handle & 0x03ffu) ||
        found->position != (handle >> 14) || found->raw_size < 2u ||
        found->raw_size > sizeof found->raw ||
        found->next_ref != ((uint16_t)found->raw[0] |
                           ((uint16_t)found->raw[1] << 8)))
        return NULL;
    return found;
}

bool theron_v1_scene_initial_type6(const Theron_V1_World *world,
    int dungeon_id, int level, int x, int y, unsigned drawable_index,
    TheronV1SceneInitialType6 *out)
{
    TheronV1SceneInitialType6 result = {0};
    uint16_t seen[CHAIN_LIMIT], handle;
    unsigned drawable = 0;
    bool started = false;
    if (!world || !out || drawable_index >= CHAIN_LIMIT ||
        world->source_object_count > THERON_MAX_SOURCE_OBJECT_RECORDS ||
        !theron_v1_world_initial_ground_ref(world, dungeon_id, level, x, y,
                                            &handle, &result.ground_ordinal) ||
        result.ground_ordinal == UINT16_MAX)
        return false;
    result.ground_ref = handle;
    for (unsigned depth = 0; depth < CHAIN_LIMIT; ++depth) {
        const Theron_V1_SourceObjectRecord *record;
        unsigned category;
        if (handle == 0xfffeu || handle == 0xffffu) return false;
        for (unsigned j = 0; j < depth; ++j)
            if (seen[j] == handle) return false;
        seen[depth] = handle;
        record = find_record(world, dungeon_id, level, x, y, handle);
        if (!record) return false;
        category = (handle >> 10) & 15u;
        if (category >= 4u) {
            if (started) ++drawable;
            started = true;
            if (drawable == drawable_index) {
                if (category != 6u || record->raw_size < 3u) return false;
                result.handle = handle;
                result.next_ref = record->next_ref;
                result.chain_depth = (uint8_t)depth;
                result.record_byte2 = record->raw[2];
                *out = result;
                return true;
            }
        } else if (started) {
            /* The later interleaving policy has not been established. */
            return false;
        }
        handle = record->next_ref;
    }
    return false;
}
