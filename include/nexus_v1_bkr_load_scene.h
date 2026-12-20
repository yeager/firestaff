#ifndef NEXUS_V1_BKR_LOAD_SCENE_H
#define NEXUS_V1_BKR_LOAD_SCENE_H

#include "nexus_v1_saturn_bkr.h"
#include "nexus_v1_vdp2_scene_compositor.h"

/* Rebuild the observed first-slot NBG0 plane and its palette, then compose
 * it with the caller's verified remaining VDP state. The caller supplies
 * same-frame sprite, NBG1/NBG2 and back-screen state. The supported NBG0
 * bitmap has zero scroll and palette base. Failure leaves output unchanged. */
int nexus_v1_bkr_compose_first_load_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *display,
    const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

#endif
