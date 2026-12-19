#ifndef NEXUS_V1_TITLE_SCENE_BINDING_H
#define NEXUS_V1_TITLE_SCENE_BINDING_H

#include "nexus_v1_title_scene_state.h"
#include "nexus_v1_title_scene_render.h"

/* Owns the decoded state, remap, candidate descriptors and scene structure.
 * Other scene resources and work RAM are borrowed from the caller. Keep them
 * alive and unchanged while rendering. Copying this struct requires calling
 * apply on the final address before using its scene pointer fields. */
typedef struct {
    Nexus_V1_TitleSceneState state;
    Nexus_V1_SceneBankCandidateState candidates;
    Nexus_V1_TitleSceneRenderInput scene;
    uint8_t remap[0x8000];
    uint8_t descriptors[0x800 * 10];
} Nexus_V1_TitleSceneBinding;

/* Decode and validate the source light against the camera transform. The
 * template owns the texture bank, display, raster, packet and graph resources.
 * Its candidate bank must match the decoded material base, count and RAM descriptors. The
 * caller supplies the initial camera matrix used by the source scene.
 * Failure leaves output unchanged. Call apply after moving or copying output. */
int nexus_v1_title_scene_binding_prepare(Nexus_V1_TitleSceneBinding *output,
    const Nexus_V1_TitleSceneRenderInput *scene_template,
    const uint8_t *work_ram_high, size_t ram_size, int scene_verified,
    const uint8_t *dm, size_t dm_size, const int32_t camera_parent[12]);

/* Rebind internal pointers at the struct's current address. The returned scene
 * remains valid until the binding is moved or destroyed. */
const Nexus_V1_TitleSceneRenderInput *nexus_v1_title_scene_binding_apply(
    Nexus_V1_TitleSceneBinding *binding);

#endif
