#ifndef THERON_V1_SCENE_GROUND_SNAPSHOT_H
#define THERON_V1_SCENE_GROUND_SNAPSHOT_H

#include "theron_v1_world.h"
#include "theron_v1_scene_record_snapshot.h"
#include "theron_v1_scene_record_us.h"
#include "theron_v1_track02.h"

typedef struct {
    uint16_t initial_ref, ground_ordinal;
    TheronV1SceneRecordReceipt scene;
} TheronV1SceneGroundReceipt;

/* Join the initial $5034 ground word to the retained JP scene-record
 * bounds path. The caller supplies the source region, level, coordinate
 * and independent stage offset. The caller must authenticate the complete image and pass its exact MD5
 * associated with both the world and snapshot. Only JP BIN and JP CUE ISO
 * are supported. This does not resolve live object
 * chains, stage selection or a gameplay trigger. Outputs remain unchanged
 * on failure and must not overlap the input objects. */
bool theron_v1_scene_ground_snapshot_bounds_jp(const Theron_V1_World *world,
    const char *authenticated_md5, int dungeon_id, int level, int x, int y,
    const TheronV1SceneRecordSnapshot *snapshot, uint8_t stage_offset,
    uint8_t *table, size_t table_size, TheronV1SceneGroundReceipt *receipt);

/* The US BIN and full ISO use their own packed records and pointer scaling. The caller
 * associates the authenticated media identity with the world and snapshot. */
bool theron_v1_scene_ground_snapshot_bounds_us(const Theron_V1_World *world,
    const char *authenticated_md5, int dungeon_id, int level, int x, int y,
    const TheronV1SceneRecordSnapshotUS *snapshot, uint8_t stage_offset,
    uint8_t *table, size_t table_size, TheronV1SceneGroundReceipt *receipt);

#endif
