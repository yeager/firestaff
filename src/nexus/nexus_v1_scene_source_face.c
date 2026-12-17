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
