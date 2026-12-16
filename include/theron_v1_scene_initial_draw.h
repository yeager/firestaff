#ifndef THERON_V1_SCENE_INITIAL_DRAW_H
#define THERON_V1_SCENE_INITIAL_DRAW_H

#include "theron_v1_scene_initial_bands.h"
#include "theron_v1_compact_font.h"
#include "theron_v1_scene_stage_text_source.h"
#include "theron_v1_scene_stage_text_ram_jp.h"
#include "theron_v1_scene_stage_text_ram_us.h"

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

/* Include $C75C stage text between the stage bands and neighbor bands.
 * The caller resolves the selected text pointer against live RAM. */
bool theron_v1_scene_initial_draw_with_text_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1SceneAssets *assets, const TheronV1CompactFont *font,
    const TheronV1SceneStageTextSource *text_source,
    const uint8_t *text, size_t capacity,
    const TheronV1SceneStageSlot slots[4], uint8_t active_count,
    uint8_t *previous_stage, uint8_t stage, uint8_t flags[6],
    uint8_t direction_2957, const uint8_t rows_2cfb[16]);

/* Resolve the JP live name slot and compose the same source-ordered draw. */
bool theron_v1_scene_initial_draw_with_ram_jp(Theron_V1_VdcDevice *device,
    const TheronV1SceneAssets *assets, const TheronV1CompactFont *font,
    const TheronV1SceneStageTextSource *text_source,
    const TheronV1SceneStageTextRamJP *ram,
    const TheronV1SceneStageSlot slots[4], uint8_t active_count,
    uint8_t *previous_stage, uint8_t stage, uint8_t flags[6],
    uint8_t direction_2957, const uint8_t rows_2cfb[16]);

/* Resolve the US live name slot and compose the source-ordered draw. */
bool theron_v1_scene_initial_draw_with_ram_us(Theron_V1_VdcDevice *device,
    const TheronV1SceneAssets *assets, const TheronV1CompactFont *font,
    const TheronV1SceneStageTextSource *text_source,
    const TheronV1SceneStageTextRamUS *ram,
    const TheronV1SceneStageSlot slots[4], uint8_t active_count,
    uint8_t *previous_stage, uint8_t stage, uint8_t flags[6],
    uint8_t direction, const uint8_t rows[16]);

#endif
