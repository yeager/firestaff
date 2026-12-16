#include "theron_v1_scene_pose.h"
#include "theron_v1_scene_neighbor_probe.h"
#include "theron_v1_track02.h"
#include <string.h>

bool theron_v1_scene_pose_probe_jp(const Theron_V1_World *world,
    const char *md5, uint8_t stage, TheronV1ScenePoseProbe *out)
{
    if (!world || !md5 || !out || stage > 1u ||
        (strcmp(md5, THERON_TRACK02_MD5_JP_BIN) &&
         strcmp(md5, THERON_TRACK02_MD5_JP_ISO))) return false;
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
    result.direction = (uint8_t)direction;
    if (stage == 0u) {
        /* $CBC4 loads $40/$41 into X/Y before $5034. */
        result.x = (uint8_t)x;
        result.y = (uint8_t)y;
        if (!theron_v1_world_initial_ground_ref(world, dungeon, level,
                x, y, &result.ground_ref, &result.ground_ordinal)) return false;
    } else {
        /* $CC1D computes $B8, then $50AF offsets X/Y before $5034. */
        TheronV1SceneNeighborProbe neighbor;
        if (!theron_v1_scene_neighbor_probe_jp(world, dungeon, level,
                (uint8_t)x, (uint8_t)y, (uint8_t)direction, &neighbor)) return false;
        result.x = neighbor.x;
        result.y = neighbor.y;
        result.back_direction = neighbor.opposite_direction;
        result.has_back_direction = true;
        result.ground_ref = neighbor.ground_ref;
        result.ground_ordinal = neighbor.ground_ordinal;
    }
    *out = result;
    return true;
}
