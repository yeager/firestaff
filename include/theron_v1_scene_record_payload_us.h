#ifndef THERON_V1_SCENE_RECORD_PAYLOAD_US_H
#define THERON_V1_SCENE_RECORD_PAYLOAD_US_H

#include "theron_v1_scene_record_payload_jp.h"
#include "theron_v1_scene_record_us.h"

/* Same bounded payload layout and request fields as the JP consumer.
 * US records are decoded from the regional five-bit stream. */
typedef struct {
    TheronV1SceneRecordSnapshotUS records;
    uint8_t tail[17][32];
    uint8_t valid_tail[17];
    uint32_t tag;
} TheronV1SceneRecordPayloadUS;

typedef struct {
    int dungeon, level, x, y;
    uint8_t enabled, busy, active_count, stage;
} TheronV1SceneRecordRequestUS;

/* Authenticate US BIN or ISO before retaining bounded text tails. */
bool theron_v1_scene_record_payload_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneRecordPayloadUS *snapshot);

/* Resolve an initial ground reference, using caller-owned live gate inputs.
 * The world must come from the same authenticated US media. No live chain
 * mutations or graphics dispatch are inferred. Failure leaves out unchanged. */
bool theron_v1_scene_record_payload_bind_us(
    const TheronV1SceneRecordPayloadUS *snapshot, const Theron_V1_World *world,
    const TheronV1SceneRecordRequestUS *request, TheronV1SceneRecordPayload *out);

#endif
