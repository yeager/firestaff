#ifndef THERON_V1_SCENE_RECORD_US_H
#define THERON_V1_SCENE_RECORD_US_H

#include "theron_v1_scene_record_chain.h"

/* Authenticated US BIN projection. The last table is bounded by the
 * mapped bank end. These spans are not asserted original object counts. */
typedef struct {
    uint16_t entries[391];
    uint16_t bounds[17][3];
    uint8_t valid_bounds[17];
    uint32_t tag;
} TheronV1SceneRecordSnapshotUS;

/* Authenticate the complete US raw BIN and verify the source instructions.
 * Failure leaves the destination unchanged. */
bool theron_v1_scene_record_snapshot_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneRecordSnapshotUS *snapshot);

/* Resolve the caller's initial $36/$37 handle. Stage offset and live
 * selection remain caller-owned. Failure leaves outputs unchanged. */
bool theron_v1_scene_record_snapshot_bounds_us(
    const TheronV1SceneRecordSnapshotUS *snapshot, uint16_t handle,
    uint8_t stage_offset, uint8_t *table, size_t table_size,
    TheronV1SceneRecordReceipt *receipt);

/* Media-backed reference path using the same bounded source contract. */
bool theron_v1_scene_record_bounds_from_handle_us(const uint8_t *track,
    size_t size, const char *md5, uint16_t handle, uint8_t stage_offset,
    uint8_t *table, size_t table_size, TheronV1SceneRecordReceipt *receipt);

#endif
