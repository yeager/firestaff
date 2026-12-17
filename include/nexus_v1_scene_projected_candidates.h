#ifndef NEXUS_V1_SCENE_PROJECTED_CANDIDATES_H
#define NEXUS_V1_SCENE_PROJECTED_CANDIDATES_H

#include "nexus_v1_scene_project_node.h"
#include "nexus_v1_scene_source_face.h"

typedef struct {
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
} Nexus_V1_SceneCandidateState;

/* Assemble candidates from one successfully projected node, in source face
 * order. The caller binds the material base, override and renderer state to
 * that same node. The projection receipt and buffers must remain unchanged
 * throughout the call and must not overlap the output. On failure output and
 * count are unchanged. Candidates do not grant command submission. */
int nexus_v1_scene_projected_candidates(
    const Nexus_V1_DgnStructure3MeshEntryReceipt *receipt,
    const Nexus_V1_SceneNodeProjectionBuffers *projection,
    const Nexus_V1_SceneCandidateState *state,
    Nexus_V1_SceneFaceCandidate *output, size_t capacity, size_t *count);

#endif
