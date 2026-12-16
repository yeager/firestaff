#ifndef THERON_V1_SCENE_INITIAL_BANDS_H
#define THERON_V1_SCENE_INITIAL_BANDS_H

#include "theron_v1_scene_assets.h"
#include "theron_v1_scene_stage_init.h"

/* Execute the bounded initial canvas, stage commit and $C710 band draws.
 * The caller supplies source-owned bounds, visibility and mutable record
 * flags. Later $C81E/$C85D operations and display publication remain
 * caller-owned. Invalid input leaves all outputs unchanged. */
bool theron_v1_scene_initial_bands_to_vdc(
    Theron_V1_VdcDevice *device, const TheronV1SceneAssets *assets,
    uint8_t *previous_stage, uint8_t stage, uint16_t bounds,
    const uint8_t visibility[4], uint8_t flags[6]);

/* Derive the $C710 visibility snapshot and selected bounds from live stage
 * slots, then execute the bounded initial bands. The caller supplies $DA,
 * $2E39 and the separate neighbor flags at the $C807 boundary. */
bool theron_v1_scene_live_initial_bands_to_vdc(
    Theron_V1_VdcDevice *device, const TheronV1SceneAssets *assets,
    const TheronV1SceneStageSlot slots[4], uint8_t active_count,
    uint8_t *previous_stage, uint8_t stage, uint8_t flags[6]);

#endif
