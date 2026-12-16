#ifndef THERON_V1_SCENE_INITIAL_H
#define THERON_V1_SCENE_INITIAL_H

#include "theron_v1_vdc_device.h"
#include "theron_v1_scene_initial_sprite.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t clear[5];
    uint8_t outline[21];
    TheronV1SceneInitialSprite sprite;
} TheronV1SceneInitialSource;

/* Read the initial canvas commands from a caller-verified JP or US raw
 * Track 02 image. The MD5 identifies the verified layout. */
bool theron_v1_scene_initial_read(const uint8_t *track, size_t size,
    const char *md5_hex, TheronV1SceneInitialSource *source);

/* Execute $68:4927 only for the $6B:C7DE initial-selection branch.
 * previous_stage is $2E39 and bounds is $2977,X | $297B,X.
 * The initial outline and bounded sprite precede the caller's $C807
 * stage commit and draw. */
bool theron_v1_scene_initial_to_vdc(Theron_V1_VdcDevice *device,
    uint8_t previous_stage, uint8_t stage, uint16_t bounds,
    const uint8_t (*surfaces)[8], size_t surface_count,
    const TheronV1SceneInitialSource *source);

#endif
