#include "theron_v1_scene_neighbor_probe.h"

bool theron_v1_scene_neighbor_probe_jp(const Theron_V1_World *world,
    int dungeon_id, int level, uint8_t x, uint8_t y, uint8_t direction,
    TheronV1SceneNeighborProbe *out)
{
    /* JP $5084/$5088 are byte offsets, including $FF for north and west.
     * $50AF adds each offset with byte wrapping before $5034. */
    static const uint8_t dx[4] = {0, 1, 0, 0xff};
    static const uint8_t dy[4] = {0xff, 0, 1, 0};
    TheronV1SceneNeighborProbe result;
    if (!out || direction >= 4u) return false;
    result.x = (uint8_t)(x + dx[direction]);
    result.y = (uint8_t)(y + dy[direction]);
    result.opposite_direction = (uint8_t)((direction + 2u) & 3u);
    if (!theron_v1_world_initial_ground_ref(world, dungeon_id, level,
            result.x, result.y, &result.ground_ref, &result.ground_ordinal))
        return false;
    *out = result;
    return true;
}
