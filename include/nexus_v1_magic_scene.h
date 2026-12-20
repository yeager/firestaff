#ifndef NEXUS_V1_MAGIC_SCENE_H
#define NEXUS_V1_MAGIC_SCENE_H

#include "nexus_v1_magic_surface.h"
#include "nexus_v1_vdp2_scene_compositor.h"

/* Compose the retail spell ring over a source-bound VDP1 scene, then apply
 * the supplied gameplay VDP2 state. The caller establishes the frame's
 * ownership and submission order. Both scratch surfaces must be distinct
 * from each other and from input->display. Scratch may change on failure.
 * Output and receipt are published only on success. */
int nexus_v1_magic_ring_compose_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    Nexus_V1_SceneVdp1WordSurface *ring_surface, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *menu, size_t menu_size, unsigned selection,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

#endif
