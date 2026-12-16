#ifndef THERON_V1_SCENE_INITIAL_BANDS_H
#define THERON_V1_SCENE_INITIAL_BANDS_H

#include "theron_v1_scene_assets.h"

/* Execute the bounded initial canvas, stage commit and $C710 band draws.
 * The caller supplies source-owned bounds, visibility and mutable record
 * flags. Later $C81E/$C85D operations and display publication remain
 * caller-owned. Invalid input leaves all outputs unchanged. */
bool theron_v1_scene_initial_bands_to_vdc(
    Theron_V1_VdcDevice *device, const TheronV1SceneAssets *assets,
    uint8_t *previous_stage, uint8_t stage, uint16_t bounds,
    const uint8_t visibility[4], uint8_t flags[6]);

#endif
