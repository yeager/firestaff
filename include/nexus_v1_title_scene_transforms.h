#ifndef NEXUS_V1_TITLE_SCENE_TRANSFORMS_H
#define NEXUS_V1_TITLE_SCENE_TRANSFORMS_H

#include "nexus_v1_title_scene_graph.h"
#include "nexus_v1_scene_camera.h"

typedef struct {
    Nexus_V1_TitleSceneNode node;
    int32_t world[12], view[12];
} Nexus_V1_TitleSceneTransform;

/* Build the supported source graph and compose each node with the live camera.
 * Both parent matrices are supplied by the caller. World matrices retain the
 * source traversal's fixed-point rounding before camera composition. Output
 * is unchanged on failure. A NULL output queries the required count.
 * Successful transforms do not establish render admission.
 */
int nexus_v1_title_scene_transforms(const uint8_t *dgn, size_t dgn_size,
    int32_t center_x, int32_t center_z, uint32_t radius,
    const Nexus_V1_SceneCamera *camera, const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *output, size_t capacity, size_t *count);
#endif
