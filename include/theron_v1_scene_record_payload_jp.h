#ifndef THERON_V1_SCENE_RECORD_PAYLOAD_JP_H
#define THERON_V1_SCENE_RECORD_PAYLOAD_JP_H
#include "theron_v1_scene_record_snapshot.h"
#include "theron_v1_world.h"

/* Retained source records and the bytes consumed after their three bounds.
 * Only directly copied, complete JP text records are admitted. */
typedef struct {
    TheronV1SceneRecordSnapshot records;
    uint8_t tail[17][32];
    uint8_t valid_tail[17];
    uint32_t tag;
} TheronV1SceneRecordPayloadJP;

typedef struct {
    int dungeon, level, x, y; /* source $40/$41 for $CBC4 */
    uint8_t enabled, busy, active_count; /* $2DF7, $2DF9, $DA */
    uint8_t stage; /* caller's $BB */
} TheronV1SceneRecordRequestJP;

typedef struct {
    uint16_t ground_ref, ground_ordinal;
    TheronV1SceneRecordReceipt record;
    uint16_t bounds[3];
    uint8_t tail[32], stage;
} TheronV1SceneRecordPayload;

bool theron_v1_scene_record_payload_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneRecordPayloadJP *snapshot);

/* Model the bounded $CB9A initial-ground lookup and type-2 text selection.
 * The world and snapshot must derive from the same authenticated JP media.
 * Coordinates and gate bytes are live caller-owned source inputs. This
 * reads the initial ground directory, not arbitrary runtime chain mutations.
 * Failure leaves output unchanged. */
bool theron_v1_scene_record_payload_bind_jp(
    const TheronV1SceneRecordPayloadJP *snapshot, const Theron_V1_World *world,
    const TheronV1SceneRecordRequestJP *request,
    TheronV1SceneRecordPayload *out);
#endif
