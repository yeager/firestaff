#ifndef NEXUS_V1_FLAT_GRID_PROJECT_H
#define NEXUS_V1_FLAT_GRID_PROJECT_H
#include "nexus_v1_scene_project_node.h"

typedef struct { size_t vertex_count, face_count; } Nexus_V1_FlatGridProjection;

/* Generate and project a uniform-height flat grid from the DGN. The
 * caller supplies the scene matrix and the matching loaded texture state.
 * Scratch buffers may change on failure. The receipt changes only on success.
 * No VDP1 submission or palette ownership is implied. */
int nexus_v1_flat_grid_project(const uint8_t *dgn, size_t size,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height,
    uint16_t selector_base, const uint16_t render_flags[32],
    const int32_t matrix[12], const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y,
    Nexus_V1_SceneNodeProjectionBuffers *buffers, Nexus_V1_FlatGridProjection *receipt);
/* Project terrain including directional height steps. Unsupported arithmetic
 * ranges fail. Scratch buffers may change on failure. */
int nexus_v1_grid_project(const uint8_t *dgn, size_t size,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height,
    uint16_t selector_base, const uint16_t render_flags[32],
    const int32_t matrix[12], const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y,
    Nexus_V1_SceneNodeProjectionBuffers *buffers, Nexus_V1_FlatGridProjection *receipt);
/* Project marked ceiling cells using the ceiling node's matrix. The DGN
 * header supplies the texture for each cell's two-bit ceiling selector. */
int nexus_v1_grid_ceiling_project(const uint8_t *dgn, size_t size,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height,
    uint16_t selector_base, const uint16_t render_flags[32],
    const int32_t matrix[12], const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y,
    Nexus_V1_SceneNodeProjectionBuffers *buffers, Nexus_V1_FlatGridProjection *receipt);
/* Project the current work-RAM grid and its four ceiling texture IDs. */
int nexus_v1_grid_project_live(const uint8_t *grid, size_t grid_size,
    const uint8_t ceiling_ids[4], int ceiling,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height,
    uint16_t selector_base, const uint16_t render_flags[32],
    const int32_t matrix[12], const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y,
    Nexus_V1_SceneNodeProjectionBuffers *buffers, Nexus_V1_FlatGridProjection *receipt);
#endif
