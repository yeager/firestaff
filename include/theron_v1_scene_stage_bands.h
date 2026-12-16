#ifndef THERON_V1_SCENE_STAGE_BANDS_H
#define THERON_V1_SCENE_STAGE_BANDS_H

#include "theron_v1_vdc_device.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t x[5], width[5];
} TheronV1SceneStageBandsSource;

/* Read the $4958 A=0..4 table from caller-verified JP or US Track 02. */
bool theron_v1_scene_stage_bands_read(const uint8_t *track, size_t size,
    const char *md5_hex, TheronV1SceneStageBandsSource *source);

/* Execute the first two $4958 calls in $6B:C710 after $C807 commits
 * the stage. Later neighbor draws and scratch-state updates remain
 * caller-owned. Invalid input leaves the device unchanged. */
bool theron_v1_scene_stage_bands_to_vdc(Theron_V1_VdcDevice *device,
    uint8_t stage, const uint8_t (*surfaces)[8], size_t surface_count,
    const TheronV1SceneStageBandsSource *source);

#endif
