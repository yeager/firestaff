#include "nexus_v1_scene_face_candidate.h"

int nexus_v1_scene_face_candidate(const Nexus_V1_SceneFaceCandidateInput *in,
                                 Nexus_V1_SceneFaceCandidate *out)
{
    Nexus_V1_SceneFaceCandidate result = {0};
    Nexus_V1_SceneTextureFaceContextInput texture;
    if (!in || !out || !nexus_v1_scene_face_material(&in->material, &result.material)) return 0;
    if (!result.material.continue_candidate) {
        result.path = NEXUS_V1_FACE_SKIPPED;
    } else if (result.material.projection_mode != 1) {
        result.path = NEXUS_V1_FACE_OTHER_PATH;
    } else {
        texture.face = in->face;
        texture.screen = in->screen;
        texture.vertex_count = in->vertex_count;
        texture.bounds = in->bounds;
        texture.material_control = result.material.material_control;
        texture.state_pmod = result.material.state_pmod;
        texture.palette_mode = result.material.palette_mode;
        texture.context_bytes = in->context_bytes;
        texture.context_size = in->context_size;
        texture.table_bytes = in->table_bytes;
        texture.table_size = in->table_size;
        texture.table_address = in->table_address;
        if (!nexus_v1_scene_texture_face_context(&texture, &result.texture)) return 0;
        result.path = NEXUS_V1_FACE_TEXTURED;
    }
    *out = result;
    return 1;
}
