#include "theron_v1_scene_initial_draw.h"
#include "theron_v1_scene_intervening_draw.h"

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
