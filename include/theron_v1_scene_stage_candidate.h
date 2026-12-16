#ifndef THERON_V1_SCENE_STAGE_CANDIDATE_H
#define THERON_V1_SCENE_STAGE_CANDIDATE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t masks[12][2];
    uint32_t tag;
} TheronV1SceneStageSource;

/* Authenticate the JP source and retain the stage mask table. */
bool theron_v1_scene_stage_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneStageSource *out);

/* $6A:CCB7 tests descriptor bytes $B3/$B4 against stages 2 through 5
 * in order. This returns the first matching candidate, before the
 * $CB8A occupancy check. A false result leaves *stage unchanged and
 * does not model the stage-10 or $CD1B fallback paths. */
bool theron_v1_scene_stage_candidate(const TheronV1SceneStageSource *source,
    const uint8_t *descriptor, size_t length, uint8_t *stage);

#endif
