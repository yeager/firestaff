#ifndef THERON_V1_SCENE_RECORD_SNAPSHOT_H
#define THERON_V1_SCENE_RECORD_SNAPSHOT_H

#include "theron_v1_scene_record_chain.h"

/* Compact retained JP source projection. Initialize from authenticated
 * Track 02 before releasing media. Only the source table spans before
 * the next base (and the final mapped-bank remainder) are retained. */
typedef struct {
    uint16_t entries[385];
    uint16_t bounds[17][3];
    uint8_t valid_bounds[17];
    uint32_t tag;
} TheronV1SceneRecordSnapshot;

bool theron_v1_scene_record_snapshot_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneRecordSnapshot *snapshot);

/* No media access. Input is the $36/$37 handle after $5034. All output
 * remains unchanged if the handle or its record is outside the projection. */
bool theron_v1_scene_record_snapshot_bounds(const TheronV1SceneRecordSnapshot *snapshot,
    uint16_t handle, uint8_t stage_offset, uint8_t *table, size_t table_size,
    TheronV1SceneRecordReceipt *receipt);

#endif
