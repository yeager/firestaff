#ifndef THERON_V1_SCENE_VISIBILITY_H
#define THERON_V1_SCENE_VISIBILITY_H

#include "theron_v1_scene_stage_init.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t tag;
    uint8_t defaults_ae[4];
} TheronV1SceneVisibilitySource;

typedef struct {
    uint8_t ba, bb, b8, b9, b6, b7, aa, ad, ae[4];
} TheronV1SceneVisibilityStart;

/* Authenticate the regional $C761, $5B40/$5B42, $C7D4 and $C8CC paths. */
bool theron_v1_scene_visibility_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneVisibilitySource *out);

/* $C761 through $C79D, only when $36/$37 is $FFFF. X/Y are the
 * requested coordinates, view_x/view_y are live $45/$46 and count is $DA.
 * Slots supply the live direction and bounds. Stops before $C7D4. */
bool theron_v1_scene_visibility_start(
    const TheronV1SceneVisibilitySource *source, uint16_t handle,
    uint8_t x, uint8_t y, uint8_t view_x, uint8_t view_y,
    const TheronV1SceneStageSlot slots[4], uint8_t count,
    TheronV1SceneVisibilityStart *out);

typedef enum {
    THERON_VIS_INVALID = -1,
    THERON_VIS_SAMPLE_C852 = 0,
    THERON_VIS_ADJACENT_C7F4 = 1
} TheronV1SceneVisibilityRoute;

/* $C7D4 only. On the non-sentinel route $AC receives the byte magnitude
 * of BA-B6. This is a byte calculation, including wraparound. */
TheronV1SceneVisibilityRoute theron_v1_scene_visibility_neighbor(
    const TheronV1SceneVisibilitySource *source, uint8_t ba, uint8_t b8,
    uint8_t b6, uint8_t b7, uint8_t *ac);

typedef struct {
    uint8_t a9, bb, a8, b9, aa, ae[4];
} TheronV1SceneVisibilityResume;

/* $C8CC only. True writes the resumed scratch values for $C85A.
 * False leaves output unchanged, including on the A=0 return path.
 * A caller must first reach $C8CC through the live sampling path. */
bool theron_v1_scene_visibility_resume(
    const TheronV1SceneVisibilitySource *source, uint8_t aa,
    uint8_t b6, uint8_t b7, const uint8_t b2[4],
    TheronV1SceneVisibilityResume *out);
#endif
