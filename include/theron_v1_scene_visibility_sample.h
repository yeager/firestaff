#ifndef THERON_V1_SCENE_VISIBILITY_SAMPLE_H
#define THERON_V1_SCENE_VISIBILITY_SAMPLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { uint32_t tag; } TheronV1SceneVisibilitySampleSource;
typedef bool (*TheronV1SceneVisibilityLookup)(
    void *context, uint8_t x, uint8_t y, uint16_t *handle);

typedef enum {
    THERON_VIS_SAMPLE_INVALID = -1,
    THERON_VIS_SAMPLE_FINISH_C8CC = 0,
    THERON_VIS_SAMPLE_FOLLOW_C8C0 = 1,
    THERON_VIS_SAMPLE_DESCRIPTOR_C87B = 2
} TheronV1SceneSampleRoute;

typedef struct {
    uint8_t a9, a8;
    uint16_t handle_36, saved_a6;
    uint8_t type;
    bool saved_valid;
} TheronV1SceneVisibilitySample;

/* Authenticate the regional $C852/$C861/$C8C0 and $510C paths. */
bool theron_v1_scene_visibility_sample_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneVisibilitySampleSource *out);

/* $C852 writes $A9/$A8 from $BA/$B8, then calls $5034 (US $5039).
 * The caller owns the live map lookup. A failed lookup leaves out unchanged. */
TheronV1SceneSampleRoute theron_v1_scene_visibility_sample_begin(
    const TheronV1SceneVisibilitySampleSource *source, uint8_t ba, uint8_t b8,
    TheronV1SceneVisibilityLookup lookup, void *context,
    TheronV1SceneVisibilitySample *out);

/* $C861 also receives handles after $C8C0/$5179. $FFFE goes to $C8CC
 * without saving $A6/$A7. Other handles are saved before the type test.
 * $C87B and $C8C0 remain caller-owned continuations. */
TheronV1SceneSampleRoute theron_v1_scene_visibility_sample_handle(
    const TheronV1SceneVisibilitySampleSource *source, uint16_t handle,
    TheronV1SceneVisibilitySample *out);
#endif
