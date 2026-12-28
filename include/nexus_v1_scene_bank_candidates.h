#ifndef NEXUS_V1_SCENE_BANK_CANDIDATES_H
#define NEXUS_V1_SCENE_BANK_CANDIDATES_H

#include "nexus_v1_scene_projected_candidates.h"
#include "nexus_v1_flat_grid_project.h"

typedef struct {
    const uint8_t *descriptors; /* Packed 10-byte big-endian records. */
    size_t count;
    uint16_t first;
    uint32_t context_pmod, colour_base, context_mode;
} Nexus_V1_SceneBankView;

typedef struct {
    Nexus_V1_SceneClipBounds bounds;
    uint32_t node_override;
    uint16_t material_base;
    const uint8_t *remap;
    size_t remap_size;
    Nexus_V1_SceneBankView bank;
    /* Opt in to the source-bound mode-0 flat polygon path. */
    int flat_enabled;
    /* Preserve commands whose four corners are the clip sentinel. */
    int retain_clipped;
    /* Verified global descriptor table, including slots before this scene bank. */
    const uint8_t *global_descriptors;
    size_t global_descriptor_count;
} Nexus_V1_SceneBankCandidateState;

/* Resolve projected faces against a source-loaded descriptor bank. The caller
 * binds the bank, material base and context to the same scene instance.
 * Output and count remain unchanged on failure. No draw order is implied. */
int nexus_v1_scene_bank_candidates(
    const Nexus_V1_DgnStructure3MeshEntryReceipt *receipt,
    const Nexus_V1_SceneNodeProjectionBuffers *projection,
    const Nexus_V1_SceneBankCandidateState *state,
    Nexus_V1_SceneFaceCandidate *output, size_t capacity, size_t *count);
/* Resolve a generated ground projection. Its selectors already include the
 * grid selector base, so the retail mesh material offset is not applied.
 * The caller binds the remaining state to the same scene instance. */
int nexus_v1_scene_ground_bank_candidates(const Nexus_V1_FlatGridProjection *receipt,
    const Nexus_V1_SceneNodeProjectionBuffers *projection,
    const Nexus_V1_SceneBankCandidateState *state,
    Nexus_V1_SceneFaceCandidate *output, size_t capacity, size_t *count);
/* Resolve a plain ground selector to its DGN Structure2 source index for
 * texture decoding. The candidate must refer to the same loaded bank.
 * Animated and special selectors are unsupported. */
int nexus_v1_scene_ground_texture_face(const Nexus_V1_DgnStructure3Face *face,
    const Nexus_V1_SceneFaceCandidate *candidate, uint16_t selector_base,
    Nexus_V1_DgnStructure3Face *source_face);
#endif
