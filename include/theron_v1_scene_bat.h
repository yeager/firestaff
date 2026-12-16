#ifndef THERON_V1_SCENE_BAT_H
#define THERON_V1_SCENE_BAT_H

#include "theron_v1_scene_surfaces_source.h"
#include "theron_v1_vdc_device.h"

/* Execute the bounded $6D:D97A (JP) / $6D:D9B5 (US) BAT pair.
 * The caller owns the live A=index, X=palette and timing. Indices 3..9
 * use the retained surface table without requiring the preceding bytes
 * or the index-2 wrap. The second surface is displaced by 25 BAT rows.
 * The VDC must use one-word increments. Invalid inputs leave it unchanged.
 * This does not select a scene or establish display registers. */
bool theron_v1_scene_bat_pair_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1SceneSurfaces *surfaces, uint8_t index, uint8_t palette);

#endif
