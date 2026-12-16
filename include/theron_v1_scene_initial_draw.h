#ifndef THERON_V1_SCENE_INITIAL_DRAW_H
#define THERON_V1_SCENE_INITIAL_DRAW_H

#include "theron_v1_scene_initial_bands.h"
#include "theron_v1_compact_font.h"

/* Compose $C807/$C710 and the bounded $C81E/$C85D path. Direction and
 * row bytes must be the live values at the intervening call boundary.
 * Only the path with a zero first $2CFB entry is supported. The caller
 * owns the remaining scene state and frame publication. Invalid input
 * leaves device, previous_stage and flags unchanged. */
bool theron_v1_scene_initial_draw_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1SceneAssets *assets, const TheronV1CompactFont *font,
    const TheronV1SceneStageSlot slots[4], uint8_t active_count,
    uint8_t *previous_stage, uint8_t stage, uint8_t flags[6],
    uint8_t direction_2957, const uint8_t rows_2cfb[16]);

#endif
