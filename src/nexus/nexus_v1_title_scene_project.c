#include "nexus_v1_title_scene_project.h"
#include <limits.h>
#include "nexus_v1_flat_grid_geometry.h"

int nexus_v1_title_scene_project_node(const Nexus_V1_TitleSceneNode *node,
    const int32_t parent[12], const uint8_t *dm_bin, size_t dm_size,
    const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size,
    const int32_t direction[3], int32_t zmin, int32_t zmax,
    int32_t sx, int32_t sy, int32_t dx, int32_t dy,
    Nexus_V1_SceneNodeProjectionBuffers *buffers,
    Nexus_V1_DgnStructure3MeshEntryReceipt *receipt)
{
    int32_t matrix[12];
    if (!node || node->mesh_source != NEXUS_V1_SCENE_RETAIL_MESH ||
        node->mesh_index != node->placement.mesh_index || node->mesh_index > INT_MAX ||
        !nexus_v1_scene_placement_transform(&node->placement, dm_bin, dm_size,
                                            parent, matrix)) return 0;
    return nexus_v1_scene_project_entry((int)node->mesh_index, matrix, level,
        dgn, dgn_size, direction, zmin, zmax, sx, sy, dx, dy, buffers, receipt);
}

int nexus_v1_title_scene_project_transformed(const Nexus_V1_TitleSceneTransform *node,
    const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size,
    const int32_t direction[3], int32_t zmin, int32_t zmax,
    int32_t sx, int32_t sy, int32_t dx, int32_t dy,
    Nexus_V1_SceneNodeProjectionBuffers *buffers,
    Nexus_V1_DgnStructure3MeshEntryReceipt *receipt)
{
    if (!node || node->node.mesh_source != NEXUS_V1_SCENE_RETAIL_MESH ||
        node->node.mesh_index != node->node.placement.mesh_index ||
        node->node.mesh_index > INT_MAX) return 0;
    return nexus_v1_scene_project_entry((int)node->node.mesh_index, node->view,
        level, dgn, dgn_size, direction, zmin, zmax, sx, sy, dx, dy, buffers, receipt);
}

int nexus_v1_title_scene_project_ground(const Nexus_V1_TitleSceneTransform *node,
    const uint8_t *dgn, size_t size, const Nexus_V1_SceneWindow *window,
    uint16_t selector_base, const uint16_t render_flags[32],
    const int32_t direction[3], int32_t zmin, int32_t zmax,
    int32_t sx, int32_t sy, int32_t dx, int32_t dy,
    Nexus_V1_SceneNodeProjectionBuffers *buffers, Nexus_V1_FlatGridProjection *receipt)
{
    if (!node || !window || node->node.mesh_source != NEXUS_V1_SCENE_BUILTIN_MESH ||
        node->node.mesh_index != 1U) return 0;
    return nexus_v1_flat_grid_project(dgn, size, window->x, window->z,
        window->width, window->height, selector_base, render_flags, node->view,
        direction, zmin, zmax, sx, sy, dx, dy, buffers, receipt);
}

int nexus_v1_title_scene_empty_ceiling(const Nexus_V1_TitleSceneTransform *node,
    const uint8_t *dgn, size_t size, const Nexus_V1_SceneWindow *window)
{
    if (!node || !window || node->node.mesh_source != NEXUS_V1_SCENE_BUILTIN_MESH ||
        node->node.mesh_index != 2U) return 0;
    return nexus_v1_flat_grid_empty_ceiling(dgn, size, window->x, window->z,
                                          window->width, window->height);
}
