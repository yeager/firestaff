#include "nexus_v1_magic_scene.h"

int nexus_v1_magic_ring_compose_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    Nexus_V1_SceneVdp1WordSurface *ring_surface, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *menu, size_t menu_size, unsigned selection,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    Nexus_V1_Vdp2SceneInput composed;
    Nexus_V1_Vdp2SceneGameplayReceipt result;
    if (!output || !input || !input->display || !input->display_state_verified ||
        !ring_surface || !scratch || !receipt || !menu ||
        ring_surface == scratch || input->display == ring_surface ||
        input->display == scratch || selection >= 6U)
        return 0;
    *ring_surface = *input->display;
    if (!nexus_v1_magic_ring_compose(ring_surface, scratch, menu, menu_size, selection))
        return 0;
    composed = *input;
    composed.display = ring_surface;
    if (!nexus_v1_vdp2_scene_compose_gameplay(output, &composed, &result)) return 0;
    *receipt = result;
    return 1;
}
