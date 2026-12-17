#include "nexus_v1_scene_projected_candidates.h"
#include "nexus_v1_scene_face_gather.h"

int nexus_v1_scene_projected_candidates(
    const Nexus_V1_DgnStructure3MeshEntryReceipt *receipt,
    const Nexus_V1_SceneNodeProjectionBuffers *projection,
    const Nexus_V1_SceneCandidateState *state,
    Nexus_V1_SceneFaceCandidate *output, size_t capacity, size_t *count)
{
    size_t i, n, vertices;
    Nexus_V1_SceneSourceFaceInput face;
    Nexus_V1_SceneFaceCandidate candidate;
    unsigned pass;
    if (!receipt || !receipt->valid || !receipt->source_identity_valid ||
        receipt->face_count <= 0 || receipt->vertex_count <= 0 ||
        !projection || !state || !output || !count ||
        !projection->faces || !projection->screen || !projection->flags)
        return 0;
    n = (size_t)receipt->face_count;
    vertices = (size_t)receipt->vertex_count;
    if (projection->face_capacity < receipt->face_count ||
        projection->vertex_capacity < receipt->vertex_count ||
        projection->projected_face_capacity < n ||
        projection->projected_vertex_capacity < vertices || capacity < n)
        return 0;
    face.screen = (const uint16_t (*)[2])projection->screen;
    face.vertex_count = vertices;
    face.bounds = state->bounds;
    face.node_override = state->node_override;
    face.material_base = state->material_base;
    face.remap_bytes = state->remap_bytes;
    face.remap_size = state->remap_size;
    face.context_bytes = state->context_bytes;
    face.context_size = state->context_size;
    face.table_bytes = state->table_bytes;
    face.table_size = state->table_size;
    face.table_address = state->table_address;
    /* Preflight every face so a missing descriptor cannot leave a partial
     * candidate array. Inputs are immutable for both passes. */
    for (pass = 0; pass < 2; ++pass) {
        for (i = 0; i < n; ++i) {
            face.face = &projection->faces[i];
            {
                int visible = nexus_v1_scene_face_screen_visible(face.face, face.screen,
                                                                 vertices, face.bounds);
                if (visible < 0) return 0;
                if (!visible) {
                    if (pass) {
                        Nexus_V1_SceneFaceCandidate culled = {0};
                        culled.path = NEXUS_V1_FACE_CULLED;
                        output[i] = culled;
                    }
                    continue;
                }
            }
            if (!nexus_v1_scene_visible_source_face(&face, projection->flags[i], &candidate))
                return 0;
            if (pass) output[i] = candidate;
        }
    }
    *count = n;
    return 1;
}
