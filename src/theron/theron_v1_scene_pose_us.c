#include "theron_v1_scene_pose_us.h"
#include "theron_v1_grid_step.h"
#include "theron_v1_track02.h"
#include <string.h>

bool theron_v1_scene_pose_probe_us(const Theron_V1_World *world,
    const char *md5, uint8_t stage, TheronV1ScenePoseProbe *out)
{
    if (!world || !md5 || !out || stage > 1u ||
        (strcmp(md5, THERON_TRACK02_MD5_US_BIN) &&
         strcmp(md5, THERON_TRACK02_MD5_US_ISO))) return false;
    int dungeon = world->current_dungeon, level = world->current_level;
    int x = world->party.leader_x, y = world->party.leader_y;
    int direction = world->party.leader_dir;
    if (dungeon < 1 || dungeon > THERON_DUNGEON_COUNT ||
        level < 0 || level >= THERON_MAX_LEVELS_PER_DUNGEON ||
        direction < 0 || direction > 3) return false;
    const Theron_V1_Level *map = &world->levels[dungeon - 1][level];
    if (x < 0 || y < 0 || x >= map->width || y >= map->height ||
        x > 255 || y > 255) return false;
    TheronV1ScenePoseProbe result = {0};
    result.stage = stage;
    result.x = (uint8_t)x;
    result.y = (uint8_t)y;
    result.direction = (uint8_t)direction;
    if (stage == 1u) {
        /* $CC30 computes $B8, then $50B4 adds the byte offsets at
         * $5089/$508D before $5039 resolves the ground reference. */
        TheronV1GridPosition position;
        if (!theron_v1_grid_step(result.x, result.y, result.direction,
                &position)) return false;
        result.x = position.x;
        result.y = position.y;
        result.back_direction = (uint8_t)((direction + 2) & 3);
        result.has_back_direction = true;
    }
    if (!theron_v1_world_initial_ground_ref(world, dungeon, level,
            result.x, result.y, &result.ground_ref, &result.ground_ordinal))
        return false;
    *out = result;
    return true;
}
