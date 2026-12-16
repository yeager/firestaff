#ifndef THERON_V1_SCENE_RECORD_POSE_H
#define THERON_V1_SCENE_RECORD_POSE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t tag;
    bool jp;
} TheronV1SceneRecordPoseSource;

typedef struct {
    uint8_t x_00b4, y_00b5, value_00b0, repeat_00a6;
} TheronV1SceneRecordPoseState;

typedef struct {
    uint8_t x_00b4, y_00b5, gate_00ba, gate_00bb;
} TheronV1SceneRecordPoseAfterCalls;

typedef struct { uint8_t x, y; } TheronV1SceneRecordPoseXY;

typedef enum {
    THERON_RECORD_POSE_INVALID = 0,
    THERON_RECORD_POSE_SKIPPED,
    THERON_RECORD_POSE_COPIED
} TheronV1SceneRecordPoseCopy;

/* Authenticate the regional $C27A–$C2B5 decode and copy path. */
bool theron_v1_scene_record_pose_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneRecordPoseSource *out);

/* Decode the live record pointed to by $3A on entry to $C27A.
 * $C72F and the following record read are caller-owned continuations. */
bool theron_v1_scene_record_pose_decode(const TheronV1SceneRecordPoseSource *source,
    const uint8_t *record, size_t size, const TheronV1SceneRecordPoseState *before,
    TheronV1SceneRecordPoseState *after);

/* Project $C2A3–$C2B5 using live values after the external calls.
 * A non-$FFFF gate leaves the destination unchanged. */
TheronV1SceneRecordPoseCopy theron_v1_scene_record_pose_copy(
    const TheronV1SceneRecordPoseSource *source,
    const TheronV1SceneRecordPoseAfterCalls *live, TheronV1SceneRecordPoseXY *pose);
#endif
