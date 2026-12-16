#ifndef THERON_V1_SCENE_POSE_CONTINUE_H
#define THERON_V1_SCENE_POSE_CONTINUE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { uint32_t tag; bool jp; } TheronV1ScenePoseContinueSource;

/* Authenticate the regional post-copy direction and chain continuation. */
bool theron_v1_scene_pose_continue_read(const uint8_t *,size_t,const char *,
    TheronV1ScenePoseContinueSource *);

typedef struct {
    uint8_t facing_3f, delta_8a, zero_a9;
    /* JP $2947/$2943, US $2948/$2944. */
    uint8_t current[4], previous[4];
} TheronV1ScenePoseDirections;

/* Enter after the successful $C2AF copy and any $C70C call. record_byte_3
 * is the live byte at ($3A),3 after those calls. active_count is live $DA.
 * Project $C2C4..$C2D5 and $6A:D8EC (US D8FF) through the call to
 * $DBFA (US $DC0D). The caller owns that call and the far return.
 * draw_target is the logical $6A:$DBFA/$DC0D call address.
 * $00 must be $68. Binary arithmetic and facing 0..3 are required. No draw is performed.
 * Unsupported inputs leave state and draw_target unchanged. */
bool theron_v1_scene_pose_continue_direction(
    const TheronV1ScenePoseContinueSource *,uint8_t record_byte_3,
    uint8_t active_count,uint8_t base_0000,bool decimal_mode,TheronV1ScenePoseDirections *state,
    uint16_t *draw_target);

typedef enum {
    THERON_POSE_CONTINUE_INVALID=-1,
    THERON_POSE_CONTINUE_EXIT,
    THERON_POSE_CONTINUE_SCAN
} TheronV1ScenePoseContinueRoute;

/* Resume at $C328 after the caller has completed the draw and far return.
 * repeat is live $A6. A nonzero value exits without changing the counter.
 * Otherwise $B8/$B9 decrements modulo 65536, and nonzero loops to $C23B.
 * This does not execute the next tile lookup or the $C446 exit path. */
TheronV1ScenePoseContinueRoute theron_v1_scene_pose_continue_resume(
    const TheronV1ScenePoseContinueSource *,uint8_t repeat,uint16_t *counter);
#endif
