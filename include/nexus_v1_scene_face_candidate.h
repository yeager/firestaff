#ifndef NEXUS_V1_SCENE_FACE_CANDIDATE_H
#define NEXUS_V1_SCENE_FACE_CANDIDATE_H
#include "nexus_v1_scene_face_material.h"
#include "nexus_v1_scene_texture_context.h"

typedef struct {
    Nexus_V1_SceneFaceMaterialInput material;
    const Nexus_V1_DgnStructure3Face *face;
    const uint16_t (*screen)[2];
    size_t vertex_count;
    Nexus_V1_SceneClipBounds bounds;
    const uint8_t *context_bytes;
    size_t context_size;
    const uint8_t *table_bytes;
    size_t table_size;
    uint32_t table_address;
} Nexus_V1_SceneFaceCandidateInput;

typedef enum {
    NEXUS_V1_FACE_SKIPPED = 0,
    NEXUS_V1_FACE_OTHER_PATH,
    NEXUS_V1_FACE_TEXTURED,
    NEXUS_V1_FACE_CULLED,
    NEXUS_V1_FACE_FLAT
} Nexus_V1_SceneFacePath;

typedef struct {
    Nexus_V1_SceneFaceMaterial material;
    Nexus_V1_SceneFacePath path;
    Nexus_V1_SceneTextureFace texture;
    int clipped_submission;
} Nexus_V1_SceneFaceCandidate;

/* Resolve material and assemble the textured branch when selected.
 * Other paths retain material side effects for the caller to handle.
 * A textured result remains a candidate for submission. On failure
 * output is unchanged. */
int nexus_v1_scene_face_candidate(const Nexus_V1_SceneFaceCandidateInput *input,
                                 Nexus_V1_SceneFaceCandidate *output);
#endif
