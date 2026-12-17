#ifndef NEXUS_V1_SCENE_STATIC_FACE_BINDING_H
#define NEXUS_V1_SCENE_STATIC_FACE_BINDING_H
#include <stdint.h>

typedef struct {
    uint16_t source_selector;
    uint16_t runtime_selector;
    uint16_t flags;
} Nexus_V1_SceneStaticFaceBinding;

/* Both 12-byte faces must already be bound to the same authenticated mesh.
 * material_base comes from the mesh's verified relocation. Resolve only
 * ordinary textured faces, excluding remap-table and animated selectors.
 * This establishes no VDP1 VRAM address or draw permission. */
int nexus_v1_scene_static_face_binding(const uint8_t source[12],
    const uint8_t runtime[12], uint16_t material_base,
    Nexus_V1_SceneStaticFaceBinding *output);
#endif
