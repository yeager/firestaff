#ifndef NEXUS_V1_TITLE_SCENE_RENDER_H
#define NEXUS_V1_TITLE_SCENE_RENDER_H

#include "nexus_v1_title_scene_project.h"
#include "nexus_v1_scene_bank_candidates.h"
#include "nexus_v1_vdp2_scene_compositor.h"

typedef struct {
    const Nexus_V1_TitleSceneTransform *nodes;
    size_t node_count;
    const Nexus_V1_SceneWindow *window;
    const Nexus_V1_Level *level;
    const uint8_t *dgn;
    int dgn_size, source_hash_verified;
    uint16_t ground_selector_base;
    const uint16_t *grid_flags;
    const int32_t *direction;
    int32_t depth_min, depth_max, scale_x, scale_y, dividend_x, dividend_y;
    const Nexus_V1_SceneBankCandidateState *candidates;
    int backfaces_enabled;
    uint32_t depth_mode;
    int32_t near_depth, depth_shift;
    const Nexus_V1_SceneVdp1Bank *bank;
    const Nexus_V1_SceneVdp1PacketState *packet;
    const Nexus_V1_SceneShadeState *shading;
    const Nexus_V1_SceneVdp1RasterState *raster;
    const Nexus_V1_Vdp2SceneInput *display;
    int descending_buckets;
} Nexus_V1_TitleSceneRenderInput;

typedef struct {
    Nexus_V1_SceneNodeProjectionBuffers *projection;
    Nexus_V1_SceneFaceCandidate *candidates;
    size_t candidate_capacity;
    /* Set only when the caller's projection workspace starts each node clear. */
    int clear_projection_per_node;
    Nexus_V1_SceneDrawQueue *queue;
    Nexus_V1_SceneVdp1WordSurface *surface, *scratch;
    Nexus_V1_SceneVdp1RasterWorkspace *raster;
} Nexus_V1_TitleSceneRenderWorkspace;

typedef struct {
    size_t nodes, queued;
    Nexus_V1_SceneVdp1BatchReceipt draws;
    Nexus_V1_Vdp2SceneReceipt composition;
} Nexus_V1_TitleSceneRenderReceipt;

/* Render a supported source title graph with explicitly bound scene state.
 * The queue must be initialized and empty. Workspace may change on failure.
 * Frame and receipt change only on success. Live scene admission, ordering
 * and display ownership must be established by the caller. */
int nexus_v1_title_scene_render(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *input,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    Nexus_V1_TitleSceneRenderReceipt *receipt);

#endif
