#include "theron_v1_scene_initial_bands.h"
#include "theron_v1_scene_live_stages.h"

#include <stdlib.h>
#include <string.h>

static bool draw_bands(Theron_V1_VdcDevice *device,
    const TheronV1SceneAssets *assets, uint8_t *previous_stage, uint8_t stage,
    uint16_t bounds, const uint8_t visibility[4], uint8_t flags[6])
{
    const uint8_t (*surfaces)[8] =
        (const uint8_t (*)[8])assets->surfaces.entries;
    const size_t count = sizeof assets->surfaces.entries / sizeof surfaces[0];
    if (!theron_v1_scene_initial_to_vdc(device, *previous_stage, stage,
            bounds, surfaces, count, &assets->initial))
        return false;
    /* $C807 commits X to $2E39 before calling $C710. */
    *previous_stage = stage;
    return theron_v1_scene_stage_bands_to_vdc(device, stage, surfaces, count,
               &assets->stage_bands) &&
           theron_v1_scene_neighbors_to_vdc(device, stage, visibility, flags,
               surfaces, count, &assets->neighbors);
}

bool theron_v1_scene_initial_bands_to_vdc(
    Theron_V1_VdcDevice *device, const TheronV1SceneAssets *assets,
    uint8_t *previous_stage, uint8_t stage, uint16_t bounds,
    const uint8_t visibility[4], uint8_t flags[6])
{
    if (!device || !assets || !assets->ready || !previous_stage ||
        !visibility || !flags)
        return false;

    /* Validate the entire sequence without touching the live device or
     * notifying its VWR observer. The real pass then retains write order. */
    Theron_V1_VdcDevice *trial = malloc(sizeof *trial);
    if (!trial) return false;
    *trial = *device;
    trial->vwr_observer = NULL;
    trial->vwr_observer_context = NULL;
    uint8_t trial_stage = *previous_stage, trial_flags[6];
    memcpy(trial_flags, flags, sizeof trial_flags);
    bool valid = draw_bands(trial, assets, &trial_stage, stage, bounds,
                            visibility, trial_flags);
    free(trial);
    if (!valid) return false;
    return draw_bands(device, assets, previous_stage, stage, bounds,
                      visibility, flags);
}

bool theron_v1_scene_live_initial_bands_to_vdc(
    Theron_V1_VdcDevice *device, const TheronV1SceneAssets *assets,
    const TheronV1SceneStageSlot slots[4], uint8_t active_count,
    uint8_t *previous_stage, uint8_t stage, uint8_t flags[6])
{
    uint8_t visibility[4];
    if (!slots || stage >= active_count || active_count > 4u ||
        !theron_v1_scene_stage_visibility(slots, active_count, visibility))
        return false;
    uint16_t bounds = (uint16_t)(slots[stage].bound_2977 |
                               ((uint16_t)slots[stage].bound_297b << 8));
    return theron_v1_scene_initial_bands_to_vdc(device, assets, previous_stage,
                                               stage, bounds, visibility, flags);
}
