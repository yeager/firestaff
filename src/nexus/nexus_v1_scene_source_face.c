#include "nexus_v1_scene_source_face.h"

int nexus_v1_scene_source_face(const Nexus_V1_SceneSourceFaceInput *in,
                               Nexus_V1_SceneFaceCandidate *out)
{
    Nexus_V1_SceneFaceCandidateInput candidate;
    uint16_t flags;
    if (!in || !out || !in->face) return 0;
    flags = (uint16_t)(((uint16_t)in->face->flags << 8) | in->face->raw_byte_9);
    candidate.material.node_override = in->node_override;
    candidate.material.face_flags = flags;
    candidate.material.face_material = nexus_v1_scene_material_relocate(
        flags, in->face->fill_selector, in->material_base);
    candidate.material.remap_bytes = in->remap_bytes;
    candidate.material.remap_size = in->remap_size;
    candidate.face = in->face;
    candidate.screen = in->screen;
    candidate.vertex_count = in->vertex_count;
    candidate.bounds = in->bounds;
    candidate.context_bytes = in->context_bytes;
    candidate.context_size = in->context_size;
    candidate.table_bytes = in->table_bytes;
    candidate.table_size = in->table_size;
    candidate.table_address = in->table_address;
    return nexus_v1_scene_face_candidate(&candidate, out);
}

int nexus_v1_scene_visible_source_face(const Nexus_V1_SceneSourceFaceInput *in,
                                       uint32_t visibility_flags,
                                       Nexus_V1_SceneFaceCandidate *out)
{
    Nexus_V1_SceneFaceCandidate result = {0};
    uint32_t mode;
    const uint8_t *context;
    if (!in || !out || !in->face || !in->context_bytes || in->context_size < 52) return 0;
    context = in->context_bytes;
    mode = ((uint32_t)context[48] << 24) | ((uint32_t)context[49] << 16) |
           ((uint32_t)context[50] << 8) | context[51];
    /* SH-2 0x0608f098..0x0608f0b0 tests the signed flag word. */
    if ((visibility_flags & UINT32_C(0x80000000)) && !(mode & 0x1000u)) {
        result.path = NEXUS_V1_FACE_CULLED;
        *out = result;
        return 1;
    }
    return nexus_v1_scene_source_face(in, out);
}
