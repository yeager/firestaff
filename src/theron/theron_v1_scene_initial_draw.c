#include "theron_v1_scene_initial_draw.h"
#include "theron_v1_scene_intervening_draw.h"
#include "theron_v1_scene_live_stages.h"

#include <stdlib.h>
#include <string.h>

static bool draw(Theron_V1_VdcDevice *device, const TheronV1SceneAssets *assets,
    const TheronV1CompactFont *font, const TheronV1SceneStageSlot slots[4],
    uint8_t active_count, uint8_t *previous_stage, uint8_t stage,
    uint8_t flags[6], uint8_t direction, const uint8_t rows[16])
{
    return theron_v1_scene_live_initial_bands_to_vdc(device, assets, slots,
               active_count, previous_stage, stage, flags) &&
           theron_v1_scene_intervening_draw_to_vdc(device, assets, font,
               stage, direction, rows);
}

bool theron_v1_scene_initial_draw_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1SceneAssets *assets, const TheronV1CompactFont *font,
    const TheronV1SceneStageSlot slots[4], uint8_t active_count,
    uint8_t *previous_stage, uint8_t stage, uint8_t flags[6],
    uint8_t direction, const uint8_t rows[16])
{
    if (!device || !assets || !font || !slots || !previous_stage ||
        !flags || !rows || !active_count || active_count > 4u ||
        stage >= active_count || direction >= 4u || rows[stage])
        return false;

    /* Validate the complete sequence before exposing any live VWR writes. */
    Theron_V1_VdcDevice *trial = malloc(sizeof *trial);
    if (!trial) return false;
    *trial = *device;
    trial->vwr_observer = NULL;
    trial->vwr_observer_context = NULL;
    uint8_t trial_stage = *previous_stage, trial_flags[6];
    memcpy(trial_flags, flags, sizeof trial_flags);
    bool valid = draw(trial, assets, font, slots, active_count, &trial_stage,
                      stage, trial_flags, direction, rows);
    free(trial);
    if (!valid) return false;
    return draw(device, assets, font, slots, active_count, previous_stage,
                stage, flags, direction, rows);
}

static bool draw_with_text(Theron_V1_VdcDevice *device,
    const TheronV1SceneAssets *assets, const TheronV1CompactFont *font,
    const TheronV1SceneStageTextSource *text_source, const uint8_t *text,
    size_t capacity, const TheronV1SceneStageSlot slots[4], uint8_t active_count,
    uint8_t *previous_stage, uint8_t stage, uint8_t flags[6],
    uint8_t direction, const uint8_t rows[16])
{
    uint8_t visibility[4];
    const uint8_t (*surfaces)[8] = (const uint8_t (*)[8])assets->surfaces.entries;
    size_t surface_count = sizeof assets->surfaces.entries / sizeof surfaces[0];
    uint16_t bounds = (uint16_t)(slots[stage].bound_2977 |
                                 ((uint16_t)slots[stage].bound_297b << 8));
    if (!theron_v1_scene_stage_visibility(slots, active_count, visibility) ||
        !theron_v1_scene_initial_to_vdc(device, *previous_stage, stage, bounds,
                                        surfaces, surface_count, &assets->initial))
        return false;
    *previous_stage = stage; /* $C807 commits before $C710. */
    /* $C743/$C74D draw stage bands, $C75C draws text, then $C772
     * dispatches neighbors. $C81E/$C85D follow the return from $C710. */
    return theron_v1_scene_stage_bands_to_vdc(device, stage, surfaces,
               surface_count, &assets->stage_bands) &&
           theron_v1_scene_stage_text_draw(device, text_source,
               &assets->surfaces, font, stage, text, capacity) &&
           theron_v1_scene_neighbors_to_vdc(device, stage, visibility, flags,
               surfaces, surface_count, &assets->neighbors) &&
           theron_v1_scene_intervening_draw_to_vdc(device, assets, font,
               stage, direction, rows);
}

bool theron_v1_scene_initial_draw_with_text_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1SceneAssets *assets, const TheronV1CompactFont *font,
    const TheronV1SceneStageTextSource *text_source,
    const uint8_t *text, size_t capacity,
    const TheronV1SceneStageSlot slots[4], uint8_t active_count,
    uint8_t *previous_stage, uint8_t stage, uint8_t flags[6],
    uint8_t direction, const uint8_t rows[16])
{
    if (!device || !assets || !assets->ready || !font || !text_source ||
        !text || !capacity || !slots || !previous_stage || !flags || !rows ||
        !active_count || active_count > 4u || stage >= active_count ||
        direction >= 4u || rows[stage]) return false;
    Theron_V1_VdcDevice *trial = malloc(sizeof *trial);
    if (!trial) return false;
    *trial = *device;
    trial->vwr_observer = NULL;
    trial->vwr_observer_context = NULL;
    uint8_t trial_stage = *previous_stage, trial_flags[6];
    memcpy(trial_flags, flags, sizeof trial_flags);
    bool valid = draw_with_text(trial, assets, font, text_source, text, capacity,
        slots, active_count, &trial_stage, stage, trial_flags, direction, rows);
    free(trial);
    if (!valid) return false;
    return draw_with_text(device, assets, font, text_source, text, capacity,
        slots, active_count, previous_stage, stage, flags, direction, rows);
}

bool theron_v1_scene_initial_draw_with_ram_jp(Theron_V1_VdcDevice *device,
    const TheronV1SceneAssets *assets, const TheronV1CompactFont *font,
    const TheronV1SceneStageTextSource *text_source,
    const TheronV1SceneStageTextRamJP *ram,
    const TheronV1SceneStageSlot slots[4], uint8_t active_count,
    uint8_t *previous_stage, uint8_t stage, uint8_t flags[6],
    uint8_t direction, const uint8_t rows[16])
{
    TheronV1SceneStageTextMeasure measure;
    if (!theron_v1_scene_stage_text_measure_jp(text_source, ram, stage, &measure))
        return false;
    return theron_v1_scene_initial_draw_with_text_to_vdc(device, assets, font,
        text_source, ram->bytes + 8u * stage, 8u, slots, active_count,
        previous_stage, stage, flags, direction, rows);
}

bool theron_v1_scene_initial_draw_with_ram_us(Theron_V1_VdcDevice *device,
    const TheronV1SceneAssets *assets, const TheronV1CompactFont *font,
    const TheronV1SceneStageTextSource *text_source,
    const TheronV1SceneStageTextRamUS *ram,
    const TheronV1SceneStageSlot slots[4], uint8_t active_count,
    uint8_t *previous_stage, uint8_t stage, uint8_t flags[6],
    uint8_t direction, const uint8_t rows[16])
{
    TheronV1SceneStageTextMeasureUS measure;
    if (!theron_v1_scene_stage_text_measure_us(text_source, ram, stage, &measure))
        return false;
    return theron_v1_scene_initial_draw_with_text_to_vdc(device, assets, font,
        text_source, ram->bytes + 8u * stage, 8u, slots, active_count,
        previous_stage, stage, flags, direction, rows);
}
