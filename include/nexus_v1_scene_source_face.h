#ifndef NEXUS_V1_SCENE_SOURCE_FACE_H
#define NEXUS_V1_SCENE_SOURCE_FACE_H
#include "nexus_v1_scene_face_candidate.h"
#include "nexus_v1_scene_material_binding.h"

typedef struct {
    const Nexus_V1_DgnStructure3Face *face;
    const uint16_t (*screen)[2];
    size_t vertex_count;
    Nexus_V1_SceneClipBounds bounds;
    uint32_t node_override;
    uint16_t material_base;
    const uint8_t *remap_bytes;
    size_t remap_size;
    const uint8_t *context_bytes;
    size_t context_size;
    const uint8_t *table_bytes;
    size_t table_size;
    uint32_t table_address;
} Nexus_V1_SceneSourceFaceInput;

/* Convert a bound retail face to the loader's material representation and
 * assemble its candidate. The caller must establish the mesh, material base,
 * renderer context and projection state from the same scene. */
int nexus_v1_scene_source_face(const Nexus_V1_SceneSourceFaceInput *input,
                               Nexus_V1_SceneFaceCandidate *output);
/* Apply the SH-2 face visibility gate before resolving material. The
 * visibility word must come from this face and scene instance. The context
 * supplies the two-sided mode at offset 48. Culled faces have no write-back. */
int nexus_v1_scene_visible_source_face(const Nexus_V1_SceneSourceFaceInput *input,
                                       uint32_t visibility_flags,
                                       Nexus_V1_SceneFaceCandidate *output);
#endif
