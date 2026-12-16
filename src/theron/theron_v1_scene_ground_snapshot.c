#include "theron_v1_scene_ground_snapshot.h"
#include <string.h>

bool theron_v1_scene_ground_snapshot_bounds_jp(const Theron_V1_World *world,
    const char *authenticated_md5, int dungeon_id, int level, int x, int y,
    const TheronV1SceneRecordSnapshot *snapshot, uint8_t stage_offset,
    uint8_t *table, size_t table_size, TheronV1SceneGroundReceipt *receipt)
{
    TheronV1SceneGroundReceipt result;
    if (!authenticated_md5 ||
        (strcmp(authenticated_md5, THERON_TRACK02_MD5_JP_BIN) &&
         strcmp(authenticated_md5, THERON_TRACK02_MD5_JP_ISO)) ||
        !snapshot || !table ||
        !receipt || !theron_v1_world_initial_ground_ref(world, dungeon_id,
            level, x, y, &result.initial_ref, &result.ground_ordinal) ||
        result.ground_ordinal == UINT16_MAX)
        return false;
    if (!theron_v1_scene_record_snapshot_bounds(snapshot, result.initial_ref,
            stage_offset, table, table_size, &result.scene))
        return false;
    *receipt = result;
    return true;
}


bool theron_v1_scene_ground_snapshot_bounds_us(const Theron_V1_World *world,
    const char *authenticated_md5, int dungeon_id, int level, int x, int y,
    const TheronV1SceneRecordSnapshotUS *snapshot, uint8_t stage_offset,
    uint8_t *table, size_t table_size, TheronV1SceneGroundReceipt *receipt)
{
    TheronV1SceneGroundReceipt result;
    if (!authenticated_md5 ||
        (strcmp(authenticated_md5, THERON_TRACK02_MD5_US_BIN) &&
         strcmp(authenticated_md5, THERON_TRACK02_MD5_US_ISO)) ||
        !snapshot || !table || !receipt ||
        !theron_v1_world_initial_ground_ref(world, dungeon_id,
            level, x, y, &result.initial_ref, &result.ground_ordinal) ||
        result.ground_ordinal == UINT16_MAX)
        return false;
    if (!theron_v1_scene_record_snapshot_bounds_us(snapshot, result.initial_ref,
            stage_offset, table, table_size, &result.scene))
        return false;
    *receipt = result;
    return true;
}
